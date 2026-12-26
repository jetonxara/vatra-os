//! Programs from the Ubuntu archive. The list is signed by Ubuntu, every file is compared with the list,
//! and what a program needs beyond Vatra OS itself goes into one single package together with it.
use crate::*;
use std::collections::{BTreeMap, BTreeSet, HashMap};
use std::process::{Command, Stdio};

pub const LIST: &str = "/run/orbit/data/orbit/archive/list";
const KEYS: &str = "/usr/share/keyrings/ubuntu-archive-keyring.gpg";
/// These belong to another way of running a system, or Vatra OS does their work itself.
/// What Ubuntu only recommends, and what does not really work without it
const BETTER_WITH: &[(&str, &str)] = &[("libreoffice-core", "libreoffice-gtk3"), ("libreoffice-core-nogui", "libreoffice-gtk3"), ("gcc", "libc6-dev"), ("gcc-13", "libc6-dev")];
const NEVER: &[&str] = &["dpkg", "apt", "debconf", "debconf-2.0", "base-files", "base-passwd", "init-system-helpers", "systemd", "systemd-sysv", "systemd-dev", "libpam-systemd", "sysvinit-utils", "login", "passwd", "adduser", "ucf", "install-info", "man-db", "libpam-modules", "libpam-modules-bin", "libpam-runtime", "udev", "dbus-user-session", "dbus-system-bus-common", "dbus-session-bus", "default-dbus-session-bus", "dbus", "lsb-base", "libc6", "libgcc-s1", "gcc-14-base", "snapd", "ubuntu-pro-client", "initramfs-tools", "libc-bin", "polkitd", "pkexec", "policykit-1", "logsave", "cdebconf", "ca-certificates", "openssl", "sensible-utils", "mesa-libgallium", "libgl1-mesa-dri", "libglx-mesa0", "libegl-mesa0", "mesa-vulkan-drivers", "tzdata", "xdg-desktop-portal-backend", "xdg-desktop-portal", "xdg-desktop-portal-gtk"];

#[derive(Clone, Debug, Default)]
pub struct Deb { pub name: String, pub left_out: Vec<String>, pub version: String, pub size: u64, pub hash: String, pub file: String, pub depends: String, pub provides: String, pub about: String }

/// Debian's way to compare versions: runs of text, then runs of digits, and ~ comes before everything, even the end.
pub fn older(a: &str, b: &str) -> bool { compare(a, b) == std::cmp::Ordering::Less }
fn compare(a: &str, b: &str) -> std::cmp::Ordering {
    let split = |s: &str| { let (e, r) = s.split_once(':').map(|(e, r)| (e.parse::<u64>().unwrap_or(0), r.to_string())).unwrap_or((0, s.to_string())); let (u, d) = r.rsplit_once('-').map(|(u, d)| (u.to_string(), d.to_string())).unwrap_or((r.clone(), "0".into())); (e, u, d) };
    let part = |x: &str, y: &str| {
        let (x, y) = (x.as_bytes(), y.as_bytes()); let (mut i, mut j) = (0, 0);
        let rank = |c: Option<&u8>| match c { None => 0i32, Some(c) if c.is_ascii_digit() => 0, Some(b'~') => -1, Some(c) if c.is_ascii_alphabetic() => *c as i32, Some(c) => *c as i32 + 256 };
        while i < x.len() || j < y.len() {
            while (i < x.len() && !x[i].is_ascii_digit()) || (j < y.len() && !y[j].is_ascii_digit()) {
                let (p, q) = (rank(x.get(i)), rank(y.get(j))); if p != q { return p.cmp(&q) }
                if i < x.len() { i += 1 } if j < y.len() { j += 1 }
            }
            let run = |s: &[u8], k: &mut usize| { let b = *k; while *k < s.len() && s[*k].is_ascii_digit() { *k += 1 } let t = std::str::from_utf8(&s[b..*k]).unwrap_or("").trim_start_matches('0').to_string(); (t.len(), t) };
            let (p, q) = (run(x, &mut i), run(y, &mut j)); if p != q { return p.cmp(&q) }
        }
        std::cmp::Ordering::Equal
    };
    let (p, q) = (split(a), split(b));
    p.0.cmp(&q.0).then_with(|| part(&p.1, &q.1)).then_with(|| part(&p.2, &q.2))
}

/// Another program shows our progress: one plain line for each step instead of a moving one
pub static PLAIN: std::sync::atomic::AtomicBool = std::sync::atomic::AtomicBool::new(false);
pub fn plain() -> bool { PLAIN.load(std::sync::atomic::Ordering::Relaxed) }
/// Fetches one file and says now and then how much of it is there
pub fn fetch(url: &str, to: &Path, mut seen: impl FnMut(u64)) -> Result<()> {
    let mut p = Command::new("curl").args(["-fL", "-sS", "--retry", "3", "--connect-timeout", "20", "-o"]).arg(to).arg(url).spawn().map_err(|e| e.to_string())?;
    loop { match p.try_wait().map_err(|e| e.to_string())? { Some(s) if s.success() => return Ok(()), Some(_) => return Err("the archive could not be reached. Is the machine online?".into()), None => { std::thread::sleep(std::time::Duration::from_millis(120)); if let Ok(m) = fs::metadata(to) { seen(m.len()) } } } }
}
fn curl(url: &str, to: &Path, show: bool) -> Result<()> {
    let ok = Command::new("curl").args(["-fL", "--retry", "3", "--connect-timeout", "20", if show { "--progress-bar" } else { "-sS" }, "-o"]).arg(to).arg(url).status().map_err(|e| e.to_string())?.success();
    if ok { Ok(()) } else { Err("the archive could not be reached. Is the machine online?".into()) }
}

/// Fetches the signed list and keeps the few columns we need.
pub fn update() -> Result<usize> {
    need_net()?;
    let conf = fs::read_to_string("/etc/orbit/archive").map_err(|_| "/etc/orbit/archive is missing")?;
    let dir = Path::new(LIST).parent().unwrap().to_path_buf();
    fs::create_dir_all(&dir).map_err(|e| e.to_string())?;
    let mut all: BTreeMap<String, Deb> = BTreeMap::new();
    for l in conf.lines().filter(|l| !l.trim().is_empty() && !l.starts_with('#')) {
        let mut w = l.split_whitespace();
        let (base, suite) = (w.next().unwrap_or(""), w.next().ok_or("/etc/orbit/archive: address, release and sections are expected")?);
        let (signed, opened) = (dir.join("signed"), dir.join("plain"));
        let _ = fs::remove_file(&opened);
        curl(&format!("{base}/dists/{suite}/InRelease"), &signed, false)?;
        // Only what stands inside the signature is read from here on
        if !Command::new("gpgv").args(["-q", "--keyring", KEYS, "--output"]).arg(&opened).arg(&signed).stderr(Stdio::null()).status().map_err(|e| e.to_string())?.success() { return Err(format!("the signature of {suite} is not Ubuntu's. Nothing was changed")) }
        let sums = fs::read_to_string(&opened).map_err(|e| e.to_string())?;
        for part in w {
            let name = format!("{part}/binary-amd64/Packages.xz");
            let want = sums.lines().skip_while(|l| *l != "SHA256:").find_map(|l| { let f: Vec<&str> = l.split_whitespace().collect(); (f.len() == 3 && f[2] == name).then(|| f[0].to_string()) }).ok_or(format!("{suite} has no {part}"))?;
            if plain() { println!("say {suite}, {part}") } else { eprintln!("  {suite} {part}") }
            let got = dir.join("part.xz");
            if plain() { curl(&format!("{base}/dists/{suite}/{name}"), &got, false)? } else { curl(&format!("{base}/dists/{suite}/{name}"), &got, true)? }
            if hash_file(&got).map_err(|e| e.to_string())? != want { return Err(format!("{suite} {part} does not match its fingerprint. Try again in a few minutes")) }
            let mut p = Command::new("xz").arg("-dc").arg(&got).stdout(Stdio::piped()).spawn().map_err(|e| e.to_string())?;
            let mut d = Deb::default();
            use std::io::BufRead;
            let mut keep = |d: Deb| if !d.name.is_empty() && !d.hash.is_empty() && all.get(&d.name).map_or(true, |o| older(&o.version, &d.version)) { let mut d = d; d.file = format!("{base}/{}", d.file); all.insert(d.name.clone(), d); };
            for l in io::BufReader::new(p.stdout.take().unwrap()).lines().map_while(|l| l.ok()) {
                if l.is_empty() { keep(std::mem::take(&mut d)); continue }
                if l.starts_with(' ') { continue }
                let Some((k, v)) = l.split_once(": ") else { continue };
                match k { "Package" => d.name = v.into(), "Version" => d.version = v.into(), "Size" => d.size = v.parse().unwrap_or(0), "SHA256" => d.hash = v.into(), "Filename" => d.file = v.into(), "Depends" | "Pre-Depends" => { if !d.depends.is_empty() { d.depends += ", " } d.depends += v } "Provides" => d.provides = v.into(), "Description" => d.about = v.into(), _ => {} }
            }
            keep(d);
            if !p.wait().map_or(false, |s| s.success()) { return Err("the list could not be unpacked".into()) }
            let _ = fs::remove_file(&got);
        }
        let _ = fs::remove_file(&opened); let _ = fs::remove_file(&signed);
    }
    let mut t = String::new();
    for d in all.values() { t += &format!("{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\n", d.name, d.version, d.about.replace('\t', " "), d.size, d.hash, d.file, d.depends, d.provides) }
    // A short one for the launcher, so that it can look through all of it at every key
    let names: String = all.values().map(|d| format!("{}\t{}\n", d.name, d.about.replace('\t', " "))).collect();
    write_safely(&dir.join("names"), names.as_bytes()).map_err(|e| e.to_string())?;
    write_safely(Path::new(LIST), t.as_bytes()).map_err(|e| e.to_string())?;
    Ok(all.len())
}
pub fn age() -> Option<u64> { fs::metadata(Path::new(LIST).with_file_name("names")).ok()?; fs::metadata(LIST).ok()?.modified().ok()?.elapsed().ok().map(|d| d.as_secs()).or(Some(0)) }

pub struct Archive { pub debs: HashMap<String, Deb>, by: HashMap<String, Vec<String>> }
impl Archive {
    pub fn load() -> Result<Self> {
        let t = fs::read_to_string(LIST).map_err(|_| "there is no list of programs yet. Get it with: sudo orb update")?;
        let mut a = Archive { debs: HashMap::new(), by: HashMap::new() };
        for l in t.lines() {
            let f: Vec<&str> = l.split('\t').collect(); if f.len() != 8 { continue }
            for p in f[7].split(',').filter_map(|p| p.split_whitespace().next()) { a.by.entry(p.into()).or_default().push(f[0].into()) }
            a.debs.insert(f[0].into(), Deb { name: f[0].into(), version: f[1].into(), about: f[2].into(), size: f[3].parse().unwrap_or(0), hash: f[4].into(), file: f[5].into(), depends: f[6].into(), provides: f[7].into(), left_out: Vec::new() });
        }
        Ok(a)
    }
    /// All that `name` needs and that is neither here nor in `shelf` (a deb name and the Vatra package that has it).
    pub fn needs(&self, name: &str, have: &BTreeSet<String>, shelf: &HashMap<String, String>) -> Result<(Vec<Deb>, BTreeSet<String>)> {
        let mut gone: BTreeSet<String> = BTreeSet::new();
        let (mut out, mut from, mut seen, mut todo) = (Vec::new(), BTreeSet::new(), BTreeSet::new(), vec![(name.to_string(), String::new())]);
        while let Some((n, why)) = todo.pop() {
            if !seen.insert(n.clone()) { continue }
            let d = self.debs.get(&n).ok_or(if why.is_empty() { format!("the archive has no {n}. Look with: orb find {n}") } else { format!("{why} needs {n}, which the archive does not have") })?;
            if d.depends.split([',', '|']).any(|x| x.split_whitespace().next() == Some("snapd")) { return Err(format!("Ubuntu publishes {n} only as a snap, which Vatra OS does not use")) }
            for group in d.depends.split(',').map(str::trim).filter(|g| !g.is_empty()) {
                let any: Vec<&str> = group.split('|').filter_map(|x| x.split_whitespace().next()).map(|x| x.split(':').next().unwrap_or(x)).collect();
                // Who speaks X11 itself needs its server. The archive takes that for granted, here it is a package
                if any.contains(&"libx11-6") { if let Some(o) = shelf.get("xwayland") { from.insert(o.clone()); } }
                let there = |x: &str| have.contains(x) || NEVER.contains(&x) || seen.contains(x) || self.by.get(x).map_or(false, |p| p.iter().any(|q| have.contains(q) || NEVER.contains(&q.as_str()) || seen.contains(q)));
                if any.iter().any(|x| there(x)) { if let Some(x) = any.iter().find(|x| ["systemd", "systemd-sysv", "libpam-systemd", "dbus-system-bus-common", "udev", "polkitd", "pkexec", "mesa-libgallium", "libgl1-mesa-dri", "libglx-mesa0", "libegl-mesa0", "mesa-vulkan-drivers", "xdg-desktop-portal", "adduser"].contains(*x)) { gone.insert(x.to_string()); } continue }
                if let Some(o) = any.iter().find_map(|x| shelf.get(*x)) { from.insert(o.clone()); continue }
                let pick = any.iter().find(|x| self.debs.contains_key(**x)).map(|x| x.to_string()).or_else(|| any.iter().find_map(|x| self.by.get(*x).and_then(|p| p.first().cloned()))).ok_or(format!("{n} needs {}, which the archive does not have", any.join(" or ")))?;
                todo.push((pick, n.clone()));
            }
            if let Some((_, w)) = BETTER_WITH.iter().find(|(a, _)| *a == n) { if self.debs.contains_key(*w) && !have.contains(*w) { todo.push((w.to_string(), n.clone())) } }
            out.push(d.clone());
        }
        if let Some(d) = out.iter_mut().find(|d: &&mut Deb| d.name == name) { d.left_out = gone.into_iter().collect() }
        Ok((out, from))
    }
}

/// Takes the data and the control part out of a .deb, which is an old and simple `ar` file.
fn open_deb(deb: &Path, into: &Path, notes: &Path) -> Result<()> {
    let bad = || format!("{} cannot be read", deb.display());
    let mut f = File::open(deb).map_err(|_| bad())?;
    let mut m = [0u8; 8]; f.read_exact(&mut m).map_err(|_| bad())?; if &m != b"!<arch>\n" { return Err(bad()) }
    let mut h = [0u8; 60];
    while f.read_exact(&mut h).is_ok() {
        let name = String::from_utf8_lossy(&h[..16]).trim().trim_end_matches('/').to_string();
        let n: u64 = String::from_utf8_lossy(&h[48..58]).trim().parse().map_err(|_| bad())?;
        let (dir, tar) = (if name.starts_with("control.tar") { notes } else { into }, name.contains(".tar"));
        let how = match name.rsplit('.').next() { Some("zst") => "--zstd", Some("xz") => "-J", Some("gz") => "-z", _ => "--no-ignore-command-error" };
        if tar {
            let mut c = Command::new("tar");
            c.args(["-x", how, "--no-same-owner", "--keep-directory-symlink", "-C"]).arg(dir);
            if dir == into { c.args(["--exclude=./usr/share/doc/*", "--exclude=./usr/share/man/*", "--exclude=./usr/share/lintian/*", "--exclude=./usr/share/bug/*", "--exclude=./usr/share/info/*", "--exclude=./usr/share/locale/*", "--exclude=./var/lib/dpkg/*", "--exclude=./etc/systemd/*", "--exclude=./usr/lib/systemd/*", "--exclude=./etc/init.d/*", "--exclude=./etc/cron*", "--exclude=./run/*", "--exclude=./etc/passwd", "--exclude=./etc/group", "--exclude=./etc/profile"]); }
            let mut p = c.stdin(Stdio::piped()).spawn().map_err(|e| e.to_string())?;
            io::copy(&mut (&mut f).take(n), p.stdin.as_mut().unwrap()).map_err(|_| bad())?; drop(p.stdin.take());
            if !p.wait().map_or(false, |s| s.success()) { return Err(bad()) }
        } else { io::copy(&mut (&mut f).take(n), &mut io::sink()).map_err(|_| bad())?; }
        if n % 2 == 1 { let mut b = [0u8; 1]; let _ = f.read_exact(&mut b); }
    }
    Ok(())
}
/// A package may offer its program under a common name, vim for vim.basic. Debian does that while installing; we read it and do the same.
fn alternatives(script: &str, root: &Path) {
    for l in script.replace("\\\n", " ").lines().filter(|l| l.contains("update-alternatives") && !l.contains('$')) {
        let w: Vec<&str> = l.split_whitespace().collect();
        for (i, k) in w.iter().enumerate() {
            let at = match *k { "--install" => i + 1, "--slave" => i + 1, _ => continue };
            let (Some(link), Some(to)) = (w.get(at), w.get(at + 2)) else { continue };
            let (l, t) = (root.join(link.trim_start_matches('/')), root.join(to.trim_start_matches('/')));
            if link.starts_with('/') && !link.contains("/man/") && t.exists() && l.symlink_metadata().is_err() { if let Some(d) = l.parent() { let _ = fs::create_dir_all(d); } let _ = std::os::unix::fs::symlink(to, l); }
        }
    }
}

/// Many packages carry their settings beside and put them in place with `ucf FROM TO`. The script is only read: a file of the package is copied to a place in the same package, nothing else.
fn settings_files(script: &str, root: &Path) {
    let Ok(top) = root.canonicalize() else { return };
    for l in script.replace("\\\n", " ").lines().map(str::trim).filter(|l| l.starts_with("ucf ") && !l.contains('$') && !l.contains("..")) {
        let w: Vec<&str> = l.split_whitespace().skip(1).filter(|w| !w.starts_with("--")).map(|w| w.trim_matches(|c| c == '"' || c == '\'' || c == ';')).collect();
        let [from, to] = w[..] else { continue };
        if !from.starts_with('/') || !to.starts_with("/etc/") { continue }
        let (f, t) = (root.join(from.trim_start_matches('/')), root.join(to.trim_start_matches('/')));
        if t.symlink_metadata().is_ok() || !f.symlink_metadata().map_or(false, |m| m.is_file()) { continue }
        let Some(d) = t.parent() else { continue };
        if fs::create_dir_all(d).is_ok() && d.canonicalize().map_or(false, |d| d.starts_with(&top)) { let _ = fs::copy(&f, &t); }
    }
}

/// Downloads, compares, unpacks and leaves one folder that looks like a small system.
pub fn build(debs: &[Deb], work: &Path) -> Result<PathBuf> {
    need_net()?;
    let (root, notes) = (work.join("p"), work.join("n"));
    for d in ["usr/bin", "usr/sbin", "usr/lib"] { fs::create_dir_all(root.join(d)).map_err(|e| e.to_string())? }
    for d in ["bin", "sbin", "lib"] { std::os::unix::fs::symlink(format!("usr/{d}"), root.join(d)).map_err(|e| e.to_string())? }
    fs::create_dir_all(root.join("usr/lib64")).map_err(|e| e.to_string())?; let _ = std::os::unix::fs::symlink("usr/lib64", root.join("lib64"));
    let (total, mut done) = (debs.iter().map(|d| d.size).sum::<u64>(), 0);
    for (i, d) in debs.iter().enumerate() {
        let f = work.join("deb");
        let mut last = 101;
        let mut show = |n: u64| { let p = (done + n.min(d.size)) * 100 / total.max(1); if plain() { if p != last { println!("progress {p} {} {} {}", i + 1, debs.len(), d.name); last = p } } else { eprint!("\r\x1b[K  {p:>3}%  {} of {}  {}", i + 1, debs.len(), d.name) } };
        show(0);
        fetch(&d.file, &f, &mut show)?;
        done += d.size;
        if hash_file(&f).map_err(|e| e.to_string())? != d.hash { eprintln!(); return Err(format!("{} does not match its fingerprint. Nothing was changed", d.name)) }
        let _ = fs::remove_dir_all(&notes); fs::create_dir_all(&notes).map_err(|e| e.to_string())?;
        open_deb(&f, &root, &notes)?;
        let _ = fs::remove_file(&f);
        if let Ok(s) = fs::read_to_string(notes.join("postinst")) { alternatives(&s, &root); settings_files(&s, &root) }
    }
    if !plain() { eprintln!("\r\x1b[K  {} parts, all as Ubuntu published them", debs.len()) }
    let _ = fs::remove_dir_all(&notes);
    for d in ["bin", "sbin", "lib", "lib64"] { let _ = fs::remove_file(root.join(d)); }
    for d in ["usr/share/doc", "usr/share/man", "usr/share/lintian", "usr/share/bug", "usr/share/info", "usr/share/locale", "usr/lib/systemd", "var/lib/dpkg", "etc/init.d", "run", "var/run"] { let _ = fs::remove_dir_all(root.join(d)); }
    // Nothing from outside may run with more rights than the person who starts it
    let _ = Command::new("find").arg(&root).args(["-type", "f", "-perm", "/6000", "-exec", "chmod", "ug-s", "{}", "+"]).status();
    Ok(root)
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn settings_come_from_the_package_only() {
        let r = std::env::temp_dir().join(format!("orb-ucf-{}", std::process::id())); let _ = fs::remove_dir_all(&r);
        fs::create_dir_all(r.join("usr/share/a")).unwrap(); fs::write(r.join("usr/share/a/x"), "1").unwrap();
        settings_files("\tucf --three-way \"/usr/share/a/x\" \"/etc/a/x\"\nucf /etc/passwd /etc/stolen\nucf /usr/share/a/x /usr/bin/x\nucf /usr/share/a/x /etc/../../y\n", &r);
        assert_eq!(fs::read_to_string(r.join("etc/a/x")).unwrap(), "1");
        assert!(!r.join("etc/stolen").exists() && !r.join("usr/bin/x").exists());
        let _ = fs::remove_dir_all(&r);
    }
    #[test]
    fn versions_compare_like_debian() {
        for (a, b) in [("1.0", "1.1"), ("1.9", "1.10"), ("1.0~rc1", "1.0"), ("9", "1:1"), ("1.0-1", "1.0-1ubuntu2"), ("2.39-0ubuntu8", "2.39-0ubuntu8.13"), ("1.0a", "1.0+b"), ("1.0-2build1", "1.0-2ubuntu1")] { assert!(older(a, b), "{a} {b}"); assert!(!older(b, a), "{b} {a}") }
        assert!(!older("1.02", "1.2") && !older("1.2", "1.02"));
    }
}
