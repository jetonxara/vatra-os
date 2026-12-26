//! Updates of Vatra OS itself. A signed list names the newest packages by fingerprint; what is missing is fetched, compared and put beside the old.
//! The running system is not touched: the new state is a generation like any other, begins with the next restart and can be left again.
use crate::*;
use std::process::{Command, Stdio};

const KEY: &str = "/usr/share/keyrings/vatra.gpg";
const CONF: &str = "/etc/orbit/updates";

pub struct Update { pub number: u32, pub notes: Vec<String>, pub boot: (String, u64), pub shelf: Generation, pub first: Vec<Package>, pub from: String }

/// Vatra OS 0.7 is "0.7", its third update "0.7.3"
pub fn number_of(packages: &[Package]) -> u32 { packages.iter().find(|p| p.name == "core").and_then(|p| p.version.splitn(3, '.').nth(2).map(|n| n.parse().unwrap_or(0))).unwrap_or(0) }

/// Reads the list. Everything in it was signed, still nothing in it may leave its place
pub fn parse(t: &str, from: &str) -> Result<Update> {
    let mut u = Update { number: 0, notes: Vec::new(), boot: (String::new(), 0), shelf: Generation::default(), first: Vec::new(), from: from.into() };
    let (mut first, mut index) = (Vec::new(), String::new());
    for l in t.lines() {
        let (k, v) = l.split_once(' ').unwrap_or((l, ""));
        match k { "vatra-update" => u.number = v.parse().map_err(|_| "the list of the update is damaged")?, "note" => u.notes.push(v.into()), "first" => first.push(v.to_string()), "boot" => { let (h, s) = v.split_once(' ').ok_or("the list of the update is damaged")?; u.boot = (h.into(), s.parse().unwrap_or(0)) } "package" => index += &format!("{l}\n"), _ => {} }
    }
    u.shelf = Generation::parse(&format!("generation 1\ncreated 0\nreason update\n{index}"))?;
    let hex = |h: &str| h.len() == 64 && h.bytes().all(|b| b.is_ascii_hexdigit());
    let word = |w: &str| !w.is_empty() && !w.starts_with('.') && w.bytes().all(|b| b.is_ascii_alphanumeric() || b"+._-".contains(&b));
    if u.number == 0 || !hex(&u.boot.0) || u.shelf.packages.is_empty() || !u.shelf.packages.iter().all(|p| hex(&p.hash) && word(&p.name) && word(&p.version)) { return Err("the list of the update is damaged".into()) }
    u.first = first.iter().map(|n| u.shelf.packages.iter().find(|p| p.name == *n).cloned().ok_or(format!("the update lacks {n}"))).collect::<Result<_>>()?;
    if number_of(&u.shelf.packages) != u.number { return Err("the list of the update does not fit together".into()) }
    Ok(u)
}

pub fn get(from: &str, name: &str, to: &Path, seen: impl FnMut(u64)) -> Result<()> {
    if from.starts_with('/') { return fs::copy(Path::new(from).join(name), to).map(|_| ()).map_err(|_| format!("{name} is not in {from}")) }
    if !from.starts_with("https://") { return Err("updates come over https only".into()) }
    archive::fetch(&format!("{from}/{name}"), to, seen)
}

/// The newest list, with its signature checked. None: nothing has been published at the address
pub fn look(from: Option<&str>) -> Result<Option<Update>> {
    let conf = fs::read_to_string(CONF).unwrap_or_default();
    let from = from.map(String::from).or_else(|| conf.lines().map(str::trim).find(|l| !l.is_empty() && !l.starts_with('#')).map(String::from)).ok_or("no address for updates is known")?;
    let from = from.trim_end_matches('/').to_string();
    let dir = tempdir()?;
    let r = (|| {
        let (signed, opened) = (dir.join("signed"), dir.join("plain"));
        if from.starts_with('/') { get(&from, "vatra-update", &signed, |_| ())? } else {
            need_net()?;
            if !from.starts_with("https://") { return Err("updates come over https only".into()) }
            let o = Command::new("curl").args(["-sSL", "--proto", "=https", "--proto-redir", "=https", "--max-filesize", "1000000", "--retry", "2", "--connect-timeout", "20", "-w", "%{http_code}", "-o"]).arg(&signed).arg(format!("{from}/vatra-update")).stderr(Stdio::null()).output().map_err(|e| e.to_string())?;
            match String::from_utf8_lossy(&o.stdout).trim() { "200" => {} "404" => return Ok(None), _ => return Err("the place of the updates could not be reached. Is the machine online?".into()) }
        }
        if !Command::new("gpgv").args(["-q", "--keyring", KEY, "--output"]).arg(&opened).arg(&signed).stderr(Stdio::null()).status().map_err(|e| e.to_string())?.success() { return Err("this update does not carry the signature of Vatra. Nothing was changed".into()) }
        parse(&fs::read_to_string(&opened).map_err(|e| e.to_string())?, &from).map(Some)
    })();
    let _ = fs::remove_dir_all(&dir);
    r
}
fn tempdir() -> Result<PathBuf> {
    use std::os::unix::fs::DirBuilderExt;
    let d = std::env::temp_dir().join(format!("vatra-update-{}-{:x}", std::process::id(), std::time::SystemTime::now().duration_since(std::time::UNIX_EPOCH).map_or(0, |d| d.as_nanos())));
    fs::DirBuilder::new().mode(0o700).create(&d).map_err(|e| e.to_string())?; Ok(d)
}

#[cfg(test)]
mod tests {
    use super::*;
    fn list(name: &str, version: &str) -> String { let h = "ab".repeat(32); format!("vatra-update 2\nnote Better\nboot {h} 5\nfirst core\npackage {name} {version} {h} 10\npackage gtk 3.24 {h} 10\n") }
    #[test] fn reads_a_list() { let u = parse(&list("core", "0.7.2"), "/x").unwrap(); assert_eq!((u.number, u.first.len(), u.shelf.packages.len()), (2, 1, 2)); }
    #[test] fn refuses_odd_names() { for (n, v) in [("../core", "0.7.2"), ("core", "0.7.2/.."), ("core", "0.7.3")] { assert!(parse(&list(n, v), "/x").is_err()) } }
    #[test] fn added_programs_stay() {
        let p = |n: &str, v: &str| Package { name: n.into(), version: v.into(), hash: "cd".repeat(32), size: 1 };
        let r = follow(&[p("core", "0.7"), p("htop", "3")], &[p("core", "0.7.1"), p("gtk", "4"), p("new", "1")], &[p("core", "0.7.1"), p("new", "1")]);
        assert_eq!(r.iter().map(|p| format!("{} {}", p.name, p.version)).collect::<Vec<_>>(), ["core 0.7.1", "new 1", "htop 3"]);
        assert_eq!((number_of(&r), number_of(&[p("core", "0.7")])), (1, 0));
    }
}
