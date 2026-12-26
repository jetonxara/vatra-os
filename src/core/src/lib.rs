//! What the init and the `orb` command share: where things are, what a generation is, and how a package is checked.
//!
//! A package is one compressed, read-only file. Its name carries the start of its SHA-256.
//! A generation is a small text file that lists exactly which packages make up the system.
//! The running system is those packages stacked on top of each other. Nothing is ever changed in place,
//! so going back means choosing an older list.

pub mod archive;
pub mod update;

use sha2::{Digest, Sha256};
use std::fs::{self, File};
use std::io::{self, Read, Write};
use std::path::{Path, PathBuf};

pub const MEDIA: &str = "/run/orbit/media";
pub const DATA: &str = "/run/orbit/data";
pub const SOCKET: &str = "/run/orbit/control";

pub type Result<T> = std::result::Result<T, String>;

#[derive(Clone, Debug, PartialEq)]
pub struct Package {
    pub name: String,
    pub version: String,
    pub hash: String,
    pub size: u64,
}

impl Package {
    pub fn file(&self) -> String {
        format!("{}-{}-{}.orb", self.name, self.version, &self.hash[..12])
    }
    /// The store on the disk comes first, then the one on the installation medium.
    pub fn locate(&self) -> Option<PathBuf> {
        [DATA, MEDIA].iter().map(|r| Path::new(r).join("orbit/store").join(self.file())).find(|p| p.is_file())
    }
    pub fn check(&self) -> Result<PathBuf> {
        let path = self.locate().ok_or(format!("{} is missing", self.file()))?;
        let size = fs::metadata(&path).map_err(|e| e.to_string())?.len();
        if size != self.size {
            return Err(format!("{} has the wrong size", self.file()));
        }
        if hash_file(&path).map_err(|e| e.to_string())? != self.hash {
            return Err(format!("{} was changed or damaged", self.file()));
        }
        Ok(path)
    }
}

#[derive(Clone, Debug, Default)]
pub struct Generation {
    pub number: u32,
    pub created: u64,
    pub reason: String,
    pub packages: Vec<Package>,
}

impl Generation {
    pub fn parse(text: &str) -> Result<Self> {
        let mut g = Generation::default();
        for (i, line) in text.lines().enumerate() {
            let bad = || format!("line {} of the generation cannot be read", i + 1);
            let (key, rest) = line.split_once(' ').unwrap_or((line, ""));
            match key {
                "" | "#" => {}
                "generation" => g.number = rest.trim().parse().map_err(|_| bad())?,
                "created" => g.created = rest.trim().parse().map_err(|_| bad())?,
                "reason" => g.reason = rest.to_string(),
                "package" => {
                    let f: Vec<&str> = rest.split_whitespace().collect();
                    let clean = |s: &str| !s.is_empty() && s.chars().all(|c| c.is_ascii_alphanumeric() || "+._~".contains(c) || c == '-') && !s.starts_with('.');
                    if f.len() != 4 || !clean(f[0]) || !clean(f[1]) || f[2].len() != 64 || !f[2].bytes().all(|b| b.is_ascii_hexdigit()) {
                        return Err(bad());
                    }
                    g.packages.push(Package { name: f[0].into(), version: f[1].into(), hash: f[2].to_lowercase(), size: f[3].parse().map_err(|_| bad())? });
                }
                _ => return Err(bad()),
            }
        }
        if g.number == 0 || g.packages.is_empty() {
            return Err("the generation is empty".into());
        }
        Ok(g)
    }
    pub fn text(&self) -> String {
        let mut s = format!("generation {}\ncreated {}\nreason {}\n", self.number, self.created, self.reason.replace('\n', " "));
        for p in &self.packages {
            s += &format!("package {} {} {} {}\n", p.name, p.version, p.hash, p.size);
        }
        s
    }
    pub fn load(number: u32) -> Result<Self> {
        for root in [DATA, MEDIA] {
            if let Ok(t) = fs::read_to_string(Path::new(root).join("orbit/generations").join(number.to_string())) {
                let g = Self::parse(&t)?;
                return if g.number == number { Ok(g) } else { Err(format!("generation {number} has the wrong number inside")) };
            }
        }
        Err(format!("there is no generation {number}"))
    }
    pub fn save(&self) -> Result<()> {
        let dir = Path::new(DATA).join("orbit/generations");
        fs::create_dir_all(&dir).map_err(|e| e.to_string())?;
        write_safely(&dir.join(self.number.to_string()), self.text().as_bytes()).map_err(|e| e.to_string())
    }
    /// Checks all packages at the same time. Returns where they are, in the order of the list.
    pub fn check(&self) -> Result<Vec<PathBuf>> {
        std::thread::scope(|s| {
            let jobs: Vec<_> = self.packages.iter().map(|p| s.spawn(move || p.check())).collect();
            jobs.into_iter().map(|j| j.join().unwrap_or(Err("the check stopped".into()))).collect()
        })
    }
}

pub fn generations() -> Vec<u32> {
    let mut all: Vec<u32> = [MEDIA, DATA].iter()
        .filter_map(|r| fs::read_dir(Path::new(r).join("orbit/generations")).ok())
        .flat_map(|d| d.flatten().filter_map(|e| e.file_name().to_str()?.parse().ok()))
        .collect();
    all.sort_unstable();
    all.dedup();
    all
}

/// `current` is the one to start, `good` the last one that reached the desktop, `tries` how often `current` was started without getting there.
#[derive(Clone, Debug, Default, PartialEq)]
pub struct Choice {
    pub current: u32,
    pub good: u32,
    pub tries: u32,
}

impl Choice {
    pub fn load() -> Self {
        let mut c = Choice::default();
        if let Ok(t) = fs::read_to_string(Path::new(DATA).join("orbit/choice")) {
            for (k, v) in t.lines().filter_map(|l| l.split_once(' ')) {
                let v = v.trim().parse().unwrap_or(0);
                match k { "current" => c.current = v, "good" => c.good = v, "tries" => c.tries = v, _ => {} }
            }
        }
        let first = generations().first().copied().unwrap_or(1);
        if c.current == 0 { c.current = first }
        if c.good == 0 { c.good = first }
        c
    }
    pub fn save(&self) -> io::Result<()> {
        fs::create_dir_all(Path::new(DATA).join("orbit"))?;
        write_safely(&Path::new(DATA).join("orbit/choice"), format!("current {}\ngood {}\ntries {}\n", self.current, self.good, self.tries).as_bytes())
    }
    /// The order in which the init tries generations: the wanted one, unless it failed twice, then the last good one, then all others from new to old.
    pub fn order(&self, asked: Option<u32>, all: &[u32]) -> Vec<u32> {
        let mut out = Vec::new();
        let mut add = |n: u32| if all.contains(&n) && !out.contains(&n) { out.push(n) };
        if let Some(n) = asked { add(n) }
        if self.tries < 2 { add(self.current) }
        add(self.good);
        all.iter().rev().for_each(|&n| add(n));
        out
    }
}

/// Whoever only looked at a newer medium did not bring the installed Vatra OS up to date: that generation has no packages on the disk and is taken away again.
pub fn forget_visits() {
    let dir = Path::new(DATA).join("orbit/generations");
    let mut gone = false;
    for n in generations() {
        let Ok(g) = Generation::load(n) else { continue };
        if g.reason == "newer Vatra OS from the medium" && g.packages.iter().any(|p| p.locate().is_none()) { gone |= fs::remove_file(dir.join(n.to_string())).is_ok() }
    }
    if !gone { return }
    let (mut c, all) = (Choice::load(), generations());
    let last = all.last().copied().unwrap_or(1);
    if !all.contains(&c.good) { c.good = last }
    if !all.contains(&c.current) { c.current = c.good; c.tries = 0 }
    let _ = c.save();
    let _ = fs::remove_file(Path::new(DATA).join("orbit/medium"));
}

/// Says in plain words why nothing can be fetched, before something tries
pub fn need_net() -> Result<()> {
    let cards: Vec<PathBuf> = fs::read_dir("/sys/class/net").map(|d| d.flatten().map(|e| e.path()).filter(|p| p.join("device").exists()).collect()).unwrap_or_default();
    if cards.is_empty() { return Err("this computer has no network card, so nothing can be fetched. In VirtualBox: turn this machine off, open Settings, Network, and tick Enable Network Adapter".into()) }
    if !cards.iter().any(|c| fs::read_to_string(c.join("carrier")).map_or(false, |t| t.trim() == "1")) { return Err("the network cable is not plugged in. In VirtualBox: Devices, Network, Connect Network Adapter".into()) }
    if !fs::read_to_string("/proc/net/route").unwrap_or_default().lines().skip(1).any(|l| l.split_whitespace().nth(1) == Some("00000000")) { return Err("there is a network, but it gave this computer no address. Wait a moment and try again".into()) }
    Ok(())
}
/// The packages of a newer Vatra OS take the place of the old ones, what the person added stays
pub fn follow(old: &[Package], shelf: &[Package], first: &[Package]) -> Vec<Package> {
    let mut v: Vec<Package> = old.iter().map(|p| shelf.iter().find(|q| q.name == p.name).unwrap_or(p).clone()).collect();
    for (i, q) in first.iter().enumerate() { if !v.iter().any(|p| p.name == q.name) { v.insert(i.min(v.len()), q.clone()) } }
    v
}

/// A newer medium brings newer packages of Vatra OS itself. What the person added stays, everything else is taken from the medium.
/// This makes a new generation, so the old state is one step back.
pub fn follow_medium() -> Result<Option<u32>> {
    let index = Path::new(MEDIA).join("orbit/index");
    let id = match hash_file(&index) { Ok(h) => h, Err(_) => return Ok(None) };
    let mark = Path::new(DATA).join("orbit/medium");
    if fs::read_to_string(&mark).map_or(false, |t| t.trim() == id) { return Ok(None) }
    let mut made = None;
    if Path::new(DATA).join("orbit/choice").exists() || Path::new(DATA).join("orbit/installed").exists() { // also on a disk that was never started since its installation
        let c = Choice::load();
        let (new, first) = (Generation::parse(&fs::read_to_string(&index).map_err(|e| e.to_string())?)?, Generation::parse(&fs::read_to_string(Path::new(MEDIA).join("orbit/generations/1")).map_err(|e| e.to_string())?)?);
        let mut g = Generation::load(c.current)?;
        let old = g.packages.clone();
        g.packages = follow(&old, &new.packages, &first.packages);
        if g.packages != old {
            g.number = generations().last().copied().unwrap_or(0) + 1; g.created = now(); g.reason = "newer Vatra OS from the medium".into(); g.save()?;
            Choice { current: g.number, good: c.good, tries: 0 }.save().map_err(|e| e.to_string())?;
            made = Some(g.number);
        }
    }
    fs::create_dir_all(Path::new(DATA).join("orbit")).map_err(|e| e.to_string())?;
    write_safely(&mark, (id + "\n").as_bytes()).map_err(|e| e.to_string())?;
    Ok(made)
}

/// Written beside the old file, forced to the disk, then swapped. A power cut leaves either the old or the new one.
pub fn write_safely(path: &Path, bytes: &[u8]) -> io::Result<()> {
    let new = path.with_extension("new");
    let mut f = File::create(&new)?;
    f.write_all(bytes)?;
    f.sync_all()?;
    fs::rename(&new, path)?;
    if let Some(d) = path.parent() { File::open(d)?.sync_all()? }
    Ok(())
}

pub fn hash_file(path: &Path) -> io::Result<String> {
    let (mut f, mut h, mut buf) = (File::open(path)?, Sha256::new(), vec![0u8; 1 << 20]);
    loop {
        let n = f.read(&mut buf)?;
        if n == 0 { break }
        h.update(&buf[..n]);
    }
    Ok(h.finalize().iter().map(|b| format!("{b:02x}")).collect())
}

pub fn now() -> u64 {
    std::time::SystemTime::now().duration_since(std::time::UNIX_EPOCH).map(|d| d.as_secs()).unwrap_or(0)
}

#[derive(Clone, Debug, Default, PartialEq)]
pub struct Service {
    pub name: String,
    pub run: Vec<String>,
    pub after: Vec<String>,
    pub user: String,
    pub once: bool,
    pub tty: Option<String>,
    pub env: Vec<(String, String)>,
    /// A path that exists as soon as the service is of use to others
    pub ready: Option<String>,
    /// Reaching this service means that the generation works
    pub proof: bool,
}

impl Service {
    pub fn parse(name: &str, text: &str) -> Result<Self> {
        let mut s = Service { name: name.into(), user: "root".into(), ..Default::default() };
        for line in text.lines().map(str::trim).filter(|l| !l.is_empty() && !l.starts_with('#')) {
            let (k, v) = line.split_once(' ').map(|(k, v)| (k, v.trim())).unwrap_or((line, ""));
            match k {
                "run" => s.run = v.split_whitespace().map(String::from).collect(),
                "after" => s.after.extend(v.split_whitespace().map(String::from)),
                "user" => s.user = v.into(),
                "once" => s.once = true,
                "proof" => s.proof = true,
                "tty" => s.tty = Some(v.into()),
                "ready" => s.ready = Some(v.into()),
                "env" => if let Some((a, b)) = v.split_once('=') { s.env.push((a.into(), b.into())) },
                _ => return Err(format!("{name}: \"{k}\" is not known")),
            }
        }
        if s.run.is_empty() { Err(format!("{name}: nothing to run")) } else { Ok(s) }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn choice(current: u32, good: u32, tries: u32) -> Choice { Choice { current, good, tries } }

    #[test]
    fn generation_survives_a_round_trip() {
        let g = Generation { number: 4, created: 9, reason: "install btop".into(), packages: vec![Package { name: "base".into(), version: "0.1".into(), hash: "ab".repeat(32), size: 7 }] };
        let h = Generation::parse(&g.text()).unwrap();
        assert_eq!((h.number, h.reason.as_str(), &h.packages), (4, "install btop", &g.packages));
        assert_eq!(g.packages[0].file(), "base-0.1-abababababab.orb");
    }
    #[test]
    fn generation_refuses_tricks() {
        let line = |n: &str| format!("generation 1\npackage {n} 1 {} 5\n", "a".repeat(64));
        assert!(Generation::parse(&line("ok")).is_ok());
        for bad in ["../etc", ".hidden", "a/b", ""] { assert!(Generation::parse(&line(bad)).is_err(), "{bad}") }
        assert!(Generation::parse("generation 1\n").is_err());
        assert!(Generation::parse("hello\n").is_err());
    }
    #[test]
    fn a_failing_generation_loses_its_place() {
        let all = [1, 2, 3];
        assert_eq!(choice(3, 2, 0).order(None, &all), [3, 2, 1]);
        assert_eq!(choice(3, 2, 1).order(None, &all), [3, 2, 1]);
        assert_eq!(choice(3, 2, 2).order(None, &all), [2, 3, 1]);
        assert_eq!(choice(3, 2, 0).order(Some(1), &all), [1, 3, 2]);
        assert_eq!(choice(9, 9, 0).order(None, &all), [3, 2, 1]);
    }
    #[test]
    fn services_are_read() {
        let s = Service::parse("desk", "# x\nrun /bin/a --b\nafter one two\nuser orbit\nready /run/x\nenv A=b=c\nproof\n").unwrap();
        assert_eq!((s.run.len(), s.after.len(), s.proof, s.env[0].1.as_str()), (2, 2, true, "b=c"));
        assert!(Service::parse("x", "after y").is_err() && Service::parse("x", "run a\nfly").is_err());
    }
}
