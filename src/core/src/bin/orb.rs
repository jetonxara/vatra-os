//! orb: packages, generations and services.
use orbit_core::*;
use orbit_core::archive::{self, Archive};
use orbit_core::archive::plain;
use orbit_core::update;
use std::collections::{BTreeSet, HashMap};
use std::sync::atomic::{AtomicBool, Ordering};
static YES: AtomicBool = AtomicBool::new(false);
/// From here on a wish to stop comes too late
static FIRM: AtomicBool = AtomicBool::new(false);
use std::fs;
use std::io::{IsTerminal, Read, Write};
use std::os::unix::net::UnixStream;
use std::path::Path;
use std::process::{exit, Command};

const HELP: &str = "\
orb, the package system of Vatra OS

  orb list                 what is installed
  orb info NAME            what a program needs, before you get it
  orb find WORD            look for a program in the archive
  orb add NAME or FILE     add programs, each as a new generation
  orb remove NAME          leave a package out, as a new generation
  orb update               fetch the newest list of the archive
  orb updates              what is newer than what you have
  orb upgrade              bring everything you added up to date
  orb available            what this medium brings besides

  orb history              all generations
  orb diff A B             what changed between two generations
  orb back                 go to the generation before this one
  orb use N                go to generation N
  orb check                compare every package with its fingerprint
  orb clean                delete generations and packages that nobody needs
  orb pack DIR NAME VER    make a package from a folder

  orb disks                disks that can be used
  orb install DISK         put Vatra OS on an EMPTY disk, so that it starts from there
  orb system               is there an update of Vatra OS itself?
  orb system get [FOLDER]  get it, over the network or from a folder. It begins with the next restart
  orb renew                bring an installed Vatra OS to the version of this medium
  orb keep DISK            prepare an EMPTY disk for your files and packages

  orb set time CITY        the time zone, for example Rome
  orb set name NAME        what this machine is called
  orb set clock WHEN       net, or a time like 2027-01-31 18:30
  orb set network auto     or ADDRESS/BITS ROUTER NAMESERVER[,NAMESERVER], or names NAMESERVER[,...]
  orb set updates ADDRESS  where updates of Vatra come from. - is the usual place
  orb put FILE /etc/PLACE  change a file under /etc so that it stays after a restart
  orb unput /etc/PLACE     let the file be again as Vatra brings it, after a restart

  orb services             what is running
  orb start|stop|restart NAME
  orb disable|enable NAME  not at the next start, or again
  orb log [NAME]           what a service said
  orb off | restart-machine

  --yes answers the questions beforehand, --plain is for programs that read this output.

A program you add can be used at once. Other changes start with the next restart, or at once with --now.";

fn paint(code: &str, s: &str) -> String { if std::io::stdout().is_terminal() { format!("\x1b[{code}m{s}\x1b[0m") } else { s.into() } }
fn size(n: u64) -> String { if n >= 1 << 20 { format!("{:.1} MB", n as f64 / 1048576.0) } else { format!("{} KB", n.div_ceil(1024)) } }
fn running() -> u32 { fs::read_to_string("/run/orbit/generation").ok().and_then(|t| t.trim().parse().ok()).unwrap_or(0) }
fn ask(what: &str) -> Result<String> {
    let mut s = UnixStream::connect(SOCKET).map_err(|_| "the init does not answer".to_string())?;
    s.write_all(what.as_bytes()).map_err(|e| e.to_string())?;
    let mut t = String::new();
    s.read_to_string(&mut t).map_err(|e| e.to_string())?;
    match t.strip_prefix("error ") { Some(e) => Err(e.trim().into()), None => Ok(t) }
}
/// Someone who shows our progress can also stop us: a line "cancel", or the end of our input
fn listen() { std::thread::spawn(|| { let mut l = String::new(); loop { l.clear(); let n = std::io::stdin().read_line(&mut l).unwrap_or(0); if n == 0 || l.trim() == "cancel" { if !FIRM.load(Ordering::SeqCst) { let _ = fs::remove_dir_all(Path::new(DATA).join("orbit/work")); println!("say stopped, nothing was changed"); let _ = std::io::stdout().flush(); exit(130) } if n == 0 { return } } } }); }
fn room(need: u64) -> Result<()> { let mut v: libc::statvfs = unsafe { std::mem::zeroed() }; let p = std::ffi::CString::new(DATA).unwrap(); if unsafe { libc::statvfs(p.as_ptr(), &mut v) } == 0 { let free = v.f_bavail as u64 * v.f_frsize as u64; if free < need { return Err(format!("there is not enough room: about {} are needed, {} are free. See: sudo orb clean", size(need), size(free))) } } Ok(()) }
fn agree() -> Result<String> { if YES.load(Ordering::SeqCst) { println!("yes"); return Ok("yes".into()) } let _ = std::io::stdout().flush(); let mut a = String::new(); std::io::stdin().read_line(&mut a).map_err(|e| e.to_string())?; Ok(a.trim().into()) }
fn root() -> Result<()> { if unsafe { libc::geteuid() } == 0 { Ok(()) } else { Err("this changes the system. Try: sudo orb …".into()) } }

/// Changes a file under /etc now and for every later start
fn put_etc(rel: &str, what: &[u8]) -> Result<()> { for base in [Path::new(DATA).join("etc"), "/etc".into()] { let p = base.join(rel); if let Some(d) = p.parent() { fs::create_dir_all(d).map_err(|e| e.to_string())? } if p.is_symlink() { let _ = fs::remove_file(&p); } let mode = fs::metadata(Path::new("/etc").join(rel)).ok().map(|m| m.permissions()); fs::write(&p, what).map_err(|e| format!("{}: {e}", p.display()))?; if let Some(m) = mode { let _ = fs::set_permissions(&p, m); } } Ok(()) }
fn read_package(path: &Path) -> Result<Package> {
    let name = path.file_name().and_then(|n| n.to_str()).and_then(|n| n.strip_suffix(".orb")).ok_or("a package file ends in .orb")?;
    let mut parts = name.rsplitn(3, '-');
    let (short, version, title) = (parts.next().unwrap_or(""), parts.next().unwrap_or(""), parts.next().unwrap_or(""));
    if title.is_empty() || version.is_empty() { return Err("the file name must look like name-version-fingerprint.orb".into()) }
    let hash = hash_file(path).map_err(|e| e.to_string())?;
    if short.len() != 12 || !hash.starts_with(short) { return Err("the content does not match the fingerprint in its name".into()) }
    Ok(Package { name: title.into(), version: version.into(), hash, size: fs::metadata(path).map_err(|e| e.to_string())?.len() })
}
const RECIPES: &str = "/usr/lib/orbit/recipes";
/// Puts a package file into the store. It gets its real name only when all of it is there.
fn shelve(from: &Path) -> Result<Package> {
    let p = read_package(from)?;
    if p.check().is_err() {
        let dir = Path::new(DATA).join("orbit/store");
        fs::create_dir_all(&dir).map_err(|e| e.to_string())?;
        let part = dir.join(format!(".{}", p.file()));
        if !from.starts_with(Path::new(DATA).join("orbit/work")) || fs::rename(from, &part).is_err() { fs::copy(from, &part).map_err(|e| e.to_string())?; }
        // On the disk for certain before anything refers to it, even if the power goes a second later
        fs::File::open(&part).and_then(|f| f.sync_all()).map_err(|e| e.to_string())?;
        fs::rename(part, dir.join(p.file())).map_err(|e| e.to_string())?;
        fs::File::open(&dir).and_then(|f| f.sync_all()).map_err(|e| e.to_string())?;
    }
    Ok(p)
}
fn shelf() -> Vec<Package> {
    let mut v: Vec<Package> = Vec::new();
    for r in [DATA, MEDIA] { if let Ok(t) = fs::read_to_string(Path::new(r).join("orbit/index")) { if let Ok(g) = Generation::parse(&t) { v.extend(g.packages) } } }
    v
}
/// What a package is made of: lines "deb NAME VERSION", "needs PACKAGE" and "from archive"
fn parts(name: &str) -> String { [DATA, MEDIA].iter().find_map(|r| fs::read_to_string(Path::new(r).join("orbit/parts").join(name)).ok()).unwrap_or_default() }
fn field(t: &str, key: &str) -> Vec<String> { t.lines().filter_map(|l| l.strip_prefix(key)?.strip_prefix(' ').map(String::from)).collect() }
fn needs_of(name: &str) -> Vec<String> { let mut v = field(&parts(name), "needs"); v.extend(fs::read_to_string(Path::new(RECIPES).join(format!("{name}.needs"))).unwrap_or_default().split_whitespace().map(String::from)); v }
fn bring(g: &mut Generation, need: &str, who: &str) -> Result<()> {
    if !g.packages.iter().any(|p| p.name == need) { g.packages.push(shelf().into_iter().find(|p| p.name == need).ok_or(format!("{who} needs {need}, which is not here"))?) }
    Ok(())
}
fn workshop() -> Result<std::path::PathBuf> { let w = Path::new(DATA).join("orbit/work"); let _ = fs::remove_dir_all(&w); fs::create_dir_all(&w).map_err(|e| e.to_string())?; Ok(w) }
fn fresh_list() -> Result<Archive> {
    if archive::age().map_or(true, |a| a > 3 * 86400) { println!("{}Fetching the list of programs", if plain() { "say " } else { "" }); match archive::update() { Ok(n) => println!("  {n} packages, signed by Ubuntu"), Err(e) => if archive::age().is_some() { println!("  {e} Using the list from before.") } else { return Err(e) } } }
    Archive::load()
}
/// What of the archive is already here, in Vatra's own packages, and what the shelf could bring
fn standing(g: &Generation) -> (BTreeSet<String>, HashMap<String, String>) {
    let debs = |n: &str| { let t = parts(n); if t.lines().any(|l| l == "from archive") { Vec::new() } else { field(&t, "deb").into_iter().filter_map(|l| l.split(' ').next().map(String::from)).collect() } };
    let have: BTreeSet<String> = g.packages.iter().flat_map(|p| debs(&p.name)).collect();
    let shelf = shelf().iter().filter(|p| !g.packages.iter().any(|q| q.name == p.name)).flat_map(|p| debs(&p.name).into_iter().map(|d| (d, p.name.clone()))).filter(|(d, _)| !have.contains(d)).collect();
    (have, shelf)
}
/// The whole need of a program, after the shelf packages it stands on have joined the generation
fn plan(a: &Archive, g: &mut Generation, what: &str) -> Result<(Vec<archive::Deb>, Vec<String>)> {
    let mut on = Vec::new();
    loop {
        let (have, shelf) = standing(g);
        if have.contains(what) && !on.contains(&what.to_string()) { return Err(format!("{what} is already part of Vatra OS")) }
        let (debs, more) = a.needs(what, &have, &shelf)?;
        if more.is_empty() { return Ok((debs, on)) }
        for m in more { bring(g, &m, what)?; on.push(m) }
    }
}
fn stamp(debs: &[archive::Deb], on: &[String]) -> String {
    let mut l: Vec<String> = debs.iter().map(|d| format!("deb {} {}", d.name, d.version)).collect(); l.sort();
    "from archive\n".to_string() + &l.join("\n") + "\n" + &on.iter().map(|n| format!("needs {n}\n")).collect::<String>()
}
fn from_archive(a: &Archive, g: &mut Generation, what: &str) -> Result<Package> {
    let (debs, on) = plan(a, g, what)?;
    let main = debs.iter().find(|d| d.name == what).ok_or("nothing to do")?;
    let version: String = main.version.rsplit(':').next().unwrap_or("").split('-').next().unwrap_or("0").chars().filter(|c| c.is_ascii_alphanumeric() || "+._~".contains(*c)).collect();
    let get: u64 = debs.iter().map(|d| d.size).sum(); room(get * 5 + (64 << 20))?;
    if !plain() { println!("{what} {version}: {} parts, {} to fetch{}", debs.len(), size(debs.iter().map(|d| d.size).sum()), if on.is_empty() { String::new() } else { format!(", stands on {}", on.join(", ")) }); }
    let work = workshop()?;
    let made = archive::build(&debs, &work).and_then(|root| {
        println!("{}", if plain() { "say Packing" } else { "  packing" });
        let ok = Command::new("/usr/bin/orb").args(["pack", &root.to_string_lossy(), what, &version]).current_dir(&work).env("ORB_LEVEL", "6").stdout(std::process::Stdio::null()).status().map_err(|e| e.to_string())?.success();
        let f = fs::read_dir(&work).map_err(|e| e.to_string())?.flatten().map(|e| e.path()).find(|p| p.extension().map_or(false, |x| x == "orb"));
        match (ok, f) { (true, Some(f)) => shelve(&f), _ => Err("the package could not be made. Is the disk full?".into()) }
    });
    let _ = fs::remove_dir_all(&work);
    let p = made?;
    FIRM.store(true, Ordering::SeqCst);
    let dir = Path::new(DATA).join("orbit/parts"); fs::create_dir_all(&dir).map_err(|e| e.to_string())?;
    let _ = fs::remove_file(dir.join(what));
    // Its needs stay known for as long as it is installed
    let mut on = on; for (d, o) in archive_shelf(a, &debs) { let _ = d; if !on.contains(&o) { on.push(o) } }
    write_safely(&dir.join(what), stamp(&debs, &on).as_bytes()).map_err(|e| e.to_string())?;
    Ok(p)
}
/// Which optional packages of Vatra OS the parts lean on, also when those were installed before
fn archive_shelf(_a: &Archive, debs: &[archive::Deb]) -> Vec<(String, String)> {
    let must = Generation::load(1).map(|g| g.packages.into_iter().map(|p| p.name).collect::<Vec<_>>()).unwrap_or_default();
    let mut owner = HashMap::new();
    for p in shelf().iter().filter(|p| !must.contains(&p.name)) { for d in field(&parts(&p.name), "deb") { if let Some(n) = d.split(' ').next() { owner.insert(n.to_string(), p.name.clone()); } } }
    for p in &must { for d in field(&parts(p), "deb") { if let Some(n) = d.split(' ').next() { owner.remove(n); } } }
    debs.iter().flat_map(|d| d.depends.split([',', '|']).filter_map(|x| x.split_whitespace().next()).map(|x| x.split(':').next().unwrap_or(x).to_string()).collect::<Vec<_>>()).filter(|n| !debs.iter().any(|d| d.name == *n)).filter_map(|n| owner.get(&n).map(|o| (n.clone(), o.clone()))).collect()
}
fn from_recipe(g: &mut Generation, what: &str) -> Result<Package> {
    // Some packages are made here, from what their authors publish. What they need comes first
    for need in fs::read_to_string(Path::new(RECIPES).join(format!("{what}.needs"))).unwrap_or_default().split_whitespace() { bring(g, need, what)? }
    need_net()?;
    let work = workshop()?;
    room(600 << 20)?;
    let ok = Command::new(Path::new(RECIPES).join(what)).current_dir(&work).env("ORB_PLAIN", if plain() { "1" } else { "" }).stdin(std::process::Stdio::null()).status().map_err(|e| e.to_string())?.success();
    let made = fs::read_dir(&work).map_err(|e| e.to_string())?.flatten().map(|e| e.path()).find(|p| p.extension().map_or(false, |x| x == "orb"));
    let result = match (ok, made) { (true, Some(f)) => shelve(&f), _ => Err(match fs::read_to_string(work.join("why")).unwrap_or_default().trim() { "" => format!("{what} could not be made. Nothing was changed"), w => format!("{w}. Nothing was changed") }) };
    let _ = fs::remove_dir_all(&work);
    FIRM.store(true, Ordering::SeqCst);
    result
}
fn is_recipe(n: &str) -> bool { !n.contains(['/', '.']) && Path::new(RECIPES).join(n).is_file() }

/// Shows a new package in the running system, without a restart: it is mounted beside the system and linked into it.
fn show(p: &Package) -> Result<()> {
    let at = format!("/run/orbit/live/{}", p.name);
    if Path::new(&at).exists() { return Err("was here before".into()) }
    fs::create_dir_all(&at).map_err(|e| e.to_string())?;
    let ok = Command::new("mount").args(["-t", "squashfs", "-o", "ro,loop,nodev"]).arg(p.check()?).arg(&at).status().map_err(|e| e.to_string())?.success();
    if !ok { let _ = fs::remove_dir(&at); return Err("could not be mounted".into()) }
    farm(Path::new(&at), Path::new("/")).map_err(|e| e.to_string())
}
/// Folders become real folders and files become links, so that several packages fit into one folder and lists can be written there.
fn farm(from: &Path, to: &Path) -> std::io::Result<()> {
    for e in fs::read_dir(from)?.flatten() {
        let (a, b) = (e.path(), to.join(e.file_name()));
        if e.file_type()?.is_dir() { if fs::symlink_metadata(&b).is_err() { fs::create_dir(&b)?; fs::set_permissions(&b, e.metadata()?.permissions())? } if b.is_dir() { farm(&a, &b)? } }
        else if fs::symlink_metadata(&b).is_err() { std::os::unix::fs::symlink(&a, &b)? }
    }
    Ok(())
}
/// Takes a program that was added since the start out of the running system again. What runs keeps running until it is closed
fn hide(name: &str) -> bool {
    let at = Path::new("/run/orbit/live").join(name); if !at.exists() { return false }
    fn away(from: &Path, to: &Path) { if let Ok(d) = fs::read_dir(from) { for e in d.flatten() { let (a, b) = (e.path(), to.join(e.file_name())); if e.file_type().map_or(false, |t| t.is_dir()) { away(&a, &b); } else if fs::read_link(&b).map_or(false, |l| l == a) { let _ = fs::remove_file(&b); } } } }
    away(&at, Path::new("/"));
    let _ = Command::new("umount").arg("-l").arg(&at).status(); let _ = fs::remove_dir(&at); true
}
fn refresh() { let _ = Command::new("/usr/lib/orbit/refresh").arg("again").status(); }

fn wanted() -> Result<Generation> { Generation::load(Choice::load().current) }
fn next(mut g: Generation, reason: String, now: bool) -> Result<()> {
    root()?;
    g.check()?;
    // If nothing was replaced or taken away and no other change is waiting, the new things can be used right away
    let old = wanted().ok().filter(|o| o.number == running() && o.packages.iter().all(|p| g.packages.contains(p)));
    let fresh: Vec<Package> = match &old { Some(o) => g.packages.iter().filter(|p| !o.packages.contains(p)).cloned().collect(), None => Vec::new() };
    g.number = generations().last().copied().unwrap_or(0) + 1;
    g.created = now_secs();
    g.reason = reason;
    g.save()?;
    if !now && !fresh.is_empty() && fresh.iter().all(|p| show(p).is_ok()) {
        refresh();
        let c = Choice::load(); Choice { current: g.number, good: c.good, tries: 0 }.save().map_err(|e| e.to_string())?;
        let _ = fs::write("/run/orbit/generation", g.number.to_string());
        println!("{} ready to use. Undo with: sudo orb back", match fresh.last() { Some(p) => format!("{} {} is", p.name, p.version), None => "It is".into() });
        return Ok(())
    }
    // Only things from this session were taken away: that works without a restart as well
    if let (false, Ok(o)) = (now, Generation::load(running())) { if o.number != g.number && g.packages.iter().all(|p| o.packages.contains(p)) {
        let gone: Vec<&Package> = o.packages.iter().filter(|p| !g.packages.contains(p)).collect();
        if gone.iter().all(|p| Path::new("/run/orbit/live").join(&p.name).exists()) { for p in &gone { hide(&p.name); } refresh(); let c = Choice::load(); Choice { current: g.number, good: c.good, tries: 0 }.save().map_err(|e| e.to_string())?; let _ = fs::write("/run/orbit/generation", g.number.to_string()); println!("{} is gone.", gone.iter().map(|p| p.name.clone()).collect::<Vec<_>>().join(", ")); return Ok(()) }
    } }
    go(g.number, now)
}
fn now_secs() -> u64 { now() }
fn go(n: u32, now: bool) -> Result<()> {
    root()?;
    Generation::load(n)?.check()?;
    let old = Choice::load();
    Choice { current: n, good: old.good, tries: 0 }.save().map_err(|e| e.to_string())?;
    if now { println!("Changing to generation {n}."); ask("soft")?; } else { println!("Generation {n} is ready. It starts with the next restart, or now with: sudo orb use {n} --now") }
    Ok(())
}
/// A disk counts as empty only if nothing mounts it, it has no partitions, and its first and last megabytes hold nothing.
fn empty(name: &str) -> Result<u64> {
    use std::io::{Seek, SeekFrom};
    let sys = Path::new("/sys/class/block").join(name);
    if name.contains('/') || !sys.join("device").exists() { return Err("this is not a whole disk".into()) }
    if fs::read_to_string(sys.join("ro")).map_or(true, |t| t.trim() != "0") || name.starts_with("sr") { return Err("read-only".into()) }
    if fs::read_dir(&sys).map(|d| d.flatten().any(|e| e.path().join("partition").exists())).unwrap_or(true) { return Err("has partitions".into()) }
    if fs::read_to_string("/proc/mounts").unwrap_or_default().lines().any(|l| l.starts_with(&format!("/dev/{name} "))) { return Err("in use".into()) }
    let size: u64 = fs::read_to_string(sys.join("size")).ok().and_then(|t| t.trim().parse::<u64>().ok()).unwrap_or(0) * 512;
    if size < 256 << 20 { return Err("smaller than 256 MB".into()) }
    let mut f = fs::File::open(format!("/dev/{name}")).map_err(|e| if e.kind() == std::io::ErrorKind::PermissionDenied { "ask with sudo".to_string() } else { e.to_string() })?;
    let mut b = vec![0u8; 1 << 20];
    for at in [0, size - (1 << 20)] { f.seek(SeekFrom::Start(at)).and_then(|_| f.read_exact(&mut b)).map_err(|e| e.to_string())?; if b.iter().any(|&x| x != 0) { return Err("not empty".into()) } }
    Ok(size)
}

fn done(c: &mut Command) -> Result<()> { let n = c.get_program().to_string_lossy().to_string(); if c.status().map_err(|e| format!("{n}: {e}"))?.success() { Ok(()) } else { Err(format!("{n} did not work")) } }
fn boot_files() -> Result<std::path::PathBuf> { [MEDIA, DATA].iter().map(|r| Path::new(r).join("boot")).find(|p| p.join("orbit").is_file() && p.join("disk/core.img").is_file()).ok_or("the files that start Vatra OS are not here".into()) }
fn part(disk: &str, n: u32) -> String { if disk.ends_with(|c: char| c.is_ascii_digit()) { format!("/dev/{disk}p{n}") } else { format!("/dev/{disk}{n}") } }
/// Puts the first steps of the start on the disk: for old firmware into the first sector and a small partition, for new firmware as a file.
fn starter(disk: &str, from: &Path) -> Result<()> {
    use std::io::{Seek, SeekFrom};
    let e = |e: std::io::Error| e.to_string();
    let (mut first, mut core) = (fs::read(from.join("disk/boot.img")).map_err(e)?, fs::read(from.join("disk/core.img")).map_err(e)?);
    let start: u64 = fs::read_to_string(format!("/sys/class/block/{}/start", part(disk, 1).trim_start_matches("/dev/"))).map_err(e)?.trim().parse().map_err(|_| "the new partition is not there")?;
    if first.len() != 512 || core.len() > 1 << 20 { return Err("the start files are damaged".into()) }
    core.resize(core.len().div_ceil(512) * 512, 0);
    let mut d = fs::OpenOptions::new().read(true).write(true).open(format!("/dev/{disk}")).map_err(e)?;
    let mut old = [0u8; 512]; d.read_exact(&mut old).map_err(e)?;
    first[0x5c..0x64].copy_from_slice(&start.to_le_bytes());      // where the rest lies
    first[0x66..0x68].copy_from_slice(&[0x90, 0x90]);             // do not trust the drive number of old firmware
    first[440..512].copy_from_slice(&old[440..512]);              // the partition table stays as it is
    core[0x1f4..0x1fc].copy_from_slice(&(start + 1).to_le_bytes());
    let rest = (core.len() / 512 - 1) as u16; core[0x1fc..0x1fe].copy_from_slice(&rest.to_le_bytes());
    d.seek(SeekFrom::Start(start * 512)).map_err(e)?; d.write_all(&core).map_err(e)?;
    d.seek(SeekFrom::Start(0)).map_err(e)?; d.write_all(&first).map_err(e)?; d.sync_all().map_err(e)?;
    let efi = "/run/orbit/efi"; fs::create_dir_all(efi).map_err(e)?;
    done(Command::new("mount").args(["-t", "vfat", &part(disk, 2), efi]))?;
    let r = fs::create_dir_all(format!("{efi}/EFI/BOOT")).and_then(|_| fs::copy(from.join("disk/BOOTX64.EFI"), format!("{efi}/EFI/BOOT/BOOTX64.EFI"))).map(|_| ()).map_err(e);
    done(Command::new("umount").arg(efi))?; r
}
fn furnish(root: &Path, from: &Path, packages: &[Package]) -> Result<()> {
    let e = |e: std::io::Error| e.to_string();
    for d in ["boot/grub/vatra", "boot/disk", "orbit/store", "orbit/parts", "orbit/generations"] { fs::create_dir_all(root.join(d)).map_err(e)? }
    if root.join("boot/orbit").exists() { fs::rename(root.join("boot/orbit"), root.join("boot/orbit.old")).map_err(e)?; fs::rename(root.join("boot/first"), root.join("boot/first.old")).map_err(e)?; }
    for f in ["orbit", "first", "disk/boot.img", "disk/core.img", "disk/BOOTX64.EFI", "disk/grub.cfg", "grub/orbit.pf2", "grub/vatra/theme.txt", "grub/vatra/back.png", "grub/vatra/pick_c.png", "grub/vatra/pick_w.png", "grub/vatra/text.pf2"] { fs::copy(from.join(f), root.join("boot").join(f)).map_err(|e| format!("{f}: {e}"))?; }
    write_safely(&root.join("boot/grub/grub.cfg"), &fs::read(from.join("disk/grub.cfg")).map_err(e)?).map_err(e)?;
    for p in packages { let to = root.join("orbit/store").join(p.file()); if !to.exists() { let t = to.with_extension("part"); fs::copy(p.check()?, &t).map_err(e)?; fs::rename(t, to).map_err(e)?; } }
    for r in [MEDIA, DATA] { if let Ok(d) = fs::read_dir(Path::new(r).join("orbit/parts")) { for f in d.flatten() { let to = root.join("orbit/parts").join(f.file_name()); if r == MEDIA || !to.exists() { let _ = fs::copy(f.path(), to); } } } }
    if let Some(i) = [MEDIA, DATA].iter().map(|r| Path::new(r).join("orbit/index")).find(|p| p.is_file()) { if i != root.join("orbit/index") { fs::copy(i, root.join("orbit/index")).map_err(e)?; } }
    write_safely(&root.join("orbit/installed"), b"yes\n").map_err(e)
}
fn install(n: &str, erase: bool) -> Result<()> {
    let from = boot_files()?;
    let s = match empty(n) {
        Ok(s) => s,
        Err(e) if erase && ["not empty", "has partitions"].contains(&e.as_str()) => {
            if fs::read_to_string("/proc/mounts").unwrap_or_default().lines().chain(fs::read_to_string("/proc/swaps").unwrap_or_default().lines()).any(|l| l.starts_with(&format!("/dev/{n}"))) { return Err(format!("{n} is in use. Start with the entry \"without using any disk\" and try again")) }
            let s = fs::read_to_string(format!("/sys/class/block/{n}/size")).ok().and_then(|t| t.trim().parse::<u64>().ok()).unwrap_or(0) * 512;
            let _ = Command::new("lsblk").args(["-o", "NAME,SIZE,FSTYPE,LABEL"]).arg(format!("/dev/{n}")).status();
            if !plain() { print!("EVERYTHING on {n} ({}) will be gone for good, also other systems on it.\nType  erase {n}  to go on: ", size(s)) }
            let _ = std::io::stdout().flush();
            // --yes is not enough here. The name of the disk has to be said, by a person or by the installer that asked one
            let mut a = String::new(); std::io::stdin().read_line(&mut a).map_err(|e| e.to_string())?;
            if a.trim() != format!("erase {n}") { return Err("nothing was changed".into()) }
            s
        }
        Err(e) => return Err(format!("{n}: {e}. Vatra OS installs on an empty disk. To erase this one first: sudo orb install {n} --erase")),
    };
    if s < 2 << 30 { return Err(format!("{n} is too small. Two gigabytes are needed, twenty are comfortable")) }
    print!("Vatra OS will use all of {n} ({}). Your files and programs of this session move over.\nType yes: ", size(s));
    if agree()? != "yes" { return Err("nothing was changed".into()) }
    println!("{}Dividing the disk", if plain() { "\nprogress 5 0 0 x\nsay " } else { "  " });
    let mut c = Command::new("sfdisk").args(["-q", "--wipe", "always", &format!("/dev/{n}")]).stdin(std::process::Stdio::piped()).spawn().map_err(|e| e.to_string())?;
    c.stdin.take().unwrap().write_all(b"label: gpt\nsize=1MiB, type=21686148-6449-6E6F-744E-656564454649\nsize=64MiB, type=U\ntype=L\n").map_err(|e| e.to_string())?;
    if !c.wait().map_or(false, |s| s.success()) { return Err("the disk could not be divided".into()) }
    for _ in 0..100 { if Path::new(&part(n, 3)).exists() { break } std::thread::sleep(std::time::Duration::from_millis(50)) }
    done(Command::new("mkfs.vfat").args(["-F", "32", "-n", "ORBIT-EFI", &part(n, 2)]).stdout(std::process::Stdio::null()).stderr(std::process::Stdio::null()))?;
    done(Command::new("mkfs.ext4").args(["-q", "-F", "-O", "^metadata_csum_seed,^orphan_file", "-L", "ORBIT-DATA", &part(n, 3)]))?;
    let new = "/run/orbit/new"; fs::create_dir_all(new).map_err(|e| e.to_string())?;
    done(Command::new("mount").args([&part(n, 3), new]))?;
    let g = wanted()?;
    let r = (|| {
        println!("{}Copying", if plain() { "progress 20 0 0 x\nsay " } else { "  " });
        let mut all = g.packages.clone(); for p in shelf() { if p.locate().is_some() && !all.contains(&p) { all.push(p) } }
        furnish(Path::new(new), &from, &all)?;
        let me = Generation { number: 1, created: now(), reason: "as installed".into(), packages: g.packages.clone() };
        fs::write(format!("{new}/orbit/generations/1"), me.text()).map_err(|e| e.to_string())?;
        if plain() { println!("progress 70 0 0 x\nsay Your files and settings") }
        for f in ["orbit/password", "orbit/archive", "home", "machine-id", "etc"] { let p = Path::new(DATA).join(f); if p.exists() { done(Command::new("cp").args(["-a"]).arg(&p).arg(Path::new(new).join(f)))? } }
        println!("{}Making it start", if plain() { "progress 85 0 0 x\nsay " } else { "  " });
        starter(n, &from)
    })();
    unsafe { libc::sync(); }
    done(Command::new("umount").arg(new))?;
    r?;
    println!("Vatra OS is on {n}. Turn the machine off, take the ISO out and start again.");
    Ok(())
}
fn renew() -> Result<()> {
    if !Path::new(DATA).join("orbit/installed").exists() { return Err("no installed Vatra OS was found on the disks".into()) }
    if !Path::new(MEDIA).join("boot/orbit").exists() { return Err("start from the ISO of the newer version first".into()) }
    let dev = fs::read_to_string("/proc/mounts").unwrap_or_default().lines().find_map(|l| { let mut f = l.split(' '); let d = f.next()?.to_string(); (f.next()? == DATA).then_some(d) }).ok_or("the disk is not there")?;
    let disk = dev.trim_start_matches("/dev/").trim_end_matches('3').trim_end_matches(|c| c == 'p').to_string();
    let disk = if disk.starts_with("nvme") || disk.starts_with("mmcblk") { disk } else { dev.trim_start_matches("/dev/").trim_end_matches('3').to_string() };
    let from = Path::new(MEDIA).join("boot");
    let mut all = wanted()?.packages; for p in shelf() { if p.locate().is_some() && !all.contains(&p) { all.push(p) } }
    furnish(Path::new(DATA), &from, &all)?;
    starter(&disk, &from)?;
    unsafe { libc::sync(); }
    println!("The Vatra OS on {disk} is now the version of this medium. Take the ISO out and restart.");
    Ok(())
}
/// Brings an installed Vatra OS to its newest update, without a medium
fn system(from: Option<&str>) -> Result<()> {
    root()?;
    if !Path::new(DATA).join("orbit/installed").exists() { return Err("Vatra OS runs from its ISO here. Put it on the disk with Install Vatra first, then it can renew itself".into()) }
    if Path::new(MEDIA).join("boot/orbit").exists() { return Err("take the ISO out and start from the disk first".into()) }
    println!("{}Looking for an update", if plain() { "say " } else { "" });
    let have = wanted()?;
    let u = update::look(from)?.ok_or("no update has been published yet")?;
    if u.number <= update::number_of(&have.packages) { println!("{}Vatra OS is up to date.", if plain() { "say " } else { "" }); return Ok(()) }
    let missing: Vec<&Package> = u.shelf.packages.iter().filter(|p| p.locate().is_none()).collect();
    let boot = Path::new(DATA).join("orbit/boot-id"); let same = fs::read_to_string(&boot).map_or(false, |t| t.trim() == u.boot.0);
    let total = missing.iter().map(|p| p.size).sum::<u64>() + if same { 0 } else { u.boot.1 };
    room(total * 2 + (64 << 20))?;
    let work = workshop()?; let count = missing.len() + !same as usize; let mut done = 0;
    let r = (|| {
        let mut one = |i: usize, name: &str, what: &str, len: u64, hash: &str| -> Result<std::path::PathBuf> {
            let to = work.join(name); let mut last = 101;
            let mut show = |n: u64| { let p = (done + n.min(len)) * 95 / total.max(1); if p != last { last = p; if plain() { println!("progress {p} {} {count} {what}", i + 1) } else { eprint!("\r\x1b[K  {p:>3}%  {} of {count}  {what}", i + 1) } } };
            show(0); update::get(&u.from, name, &to, &mut show)?; done += len;
            if hash_file(&to).map_err(|e| e.to_string())? != hash { return Err(format!("{what} does not match its fingerprint. Nothing was changed")) }
            Ok(to)
        };
        let mut got = Vec::new();
        for (i, p) in missing.iter().enumerate() { let f = one(i, &p.file(), &p.name, p.size, &p.hash)?; let q = shelve(&f)?; if q != **p { return Err(format!("{} is not what the list says", p.name)) } got.push(q) }
        let tar = if same { None } else { Some(one(missing.len(), "boot.tar.xz", "start", u.boot.1, &u.boot.0)?) };
        if !plain() { eprintln!("\r\x1b[K  {count} parts, all as signed") }
        println!("{}Putting it in place", if plain() { "say " } else { "  " });
        if let Some(t) = tar {
            let new = work.join("start"); fs::create_dir_all(&new).map_err(|e| e.to_string())?;
            done_(Command::new("tar").args(["-xJf"]).arg(&t).arg("-C").arg(&new).args(["--no-same-owner"]))?;
            if let Ok(d) = fs::read_dir(new.join("parts")) { let to = Path::new(DATA).join("orbit/parts"); fs::create_dir_all(&to).map_err(|e| e.to_string())?; for f in d.flatten() { fs::copy(f.path(), to.join(f.file_name())).map_err(|e| e.to_string())?; } }
            furnish(Path::new(DATA), &new.join("boot"), &[])?;
            write_safely(&boot, (u.boot.0.clone() + "\n").as_bytes()).map_err(|e| e.to_string())?;
        }
        write_safely(&Path::new(DATA).join("orbit/index"), u.shelf.text().as_bytes()).map_err(|e| e.to_string())?;
        unsafe { libc::sync(); }
        let mut g = have.clone(); g.packages = follow(&have.packages, &u.shelf.packages, &u.first);
        FIRM.store(true, Ordering::SeqCst);
        g.check()?; g.number = generations().last().copied().unwrap_or(0) + 1; g.created = now_secs(); g.reason = format!("Vatra OS, update {}", u.number); g.save()?;
        let c = Choice::load(); Choice { current: g.number, good: c.good, tries: 0 }.save().map_err(|e| e.to_string())?;
        unsafe { libc::sync(); }
        println!("{}Update {} is in place. It begins with the next restart.", if plain() { "progress 100 1 1 x\nsay " } else { "" }, u.number);
        Ok(())
    })();
    let _ = fs::remove_dir_all(&work);
    r
}
fn done_(c: &mut Command) -> Result<()> { done(c) }
fn when(t: u64) -> String { // in the time zone of this computer
    let t = unsafe { let q = t as libc::time_t; let mut m: libc::tm = std::mem::zeroed(); if libc::localtime_r(&q, &mut m).is_null() { t } else { (t as i64 + m.tm_gmtoff) as u64 } };
    let (days, s) = ((t / 86400) as i64, t % 86400);
    let z = days + 719468; let era = z.div_euclid(146097); let doe = z.rem_euclid(146097); let yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365; let doy = doe - (365 * yoe + yoe / 4 - yoe / 100); let mp = (5 * doy + 2) / 153;
    let (d, m) = (doy - (153 * mp + 2) / 5 + 1, if mp < 10 { mp + 3 } else { mp - 9 });
    format!("{:04}-{m:02}-{d:02} {:02}:{:02}", yoe + era * 400 + (m <= 2) as i64, s / 3600, s / 60 % 60)
}

fn run(a: &[&str], now: bool) -> Result<()> {
    match a {
        [] | ["help"] | ["--help"] | ["-h"] => println!("{HELP}"),
        ["list"] => {
            let g = Generation::load(running())?;
            for p in &g.packages { println!("{:<16}{:<14}{:>9}   {}", p.name, p.version, size(p.size), paint("2", &p.hash[..12])) }
            println!("\n{} packages, {} in all. Generation {}.", g.packages.len(), size(g.packages.iter().map(|p| p.size).sum()), g.number);
        }
        ["available"] => {
            let have = wanted()?.packages;
            for p in shelf() { println!("{:<16}{:<14}{:>9}   {}", p.name, p.version, size(p.size), if have.iter().any(|q| q.hash == p.hash) { "installed" } else { "" }) }
            if let Ok(d) = fs::read_dir(RECIPES) { for n in d.flatten().filter_map(|e| e.file_name().into_string().ok()).filter(|n| !n.contains('.')) { println!("{n:<16}{:<14}{:>9}   {}", "newest", "internet", match have.iter().find(|q| q.name == n) { Some(q) => format!("installed: {}", q.version), None => String::new() }) } }
        }
        ["add", many @ ..] if many.len() > 1 => for one in many { run(&["add", one], now)? },
        ["add", what] => {
            root()?;
            let mut g = wanted()?;
            let p = if what.ends_with(".orb") { shelve(Path::new(what))? }
                else if is_recipe(what) { from_recipe(&mut g, what)? }
                else if let Some(p) = shelf().into_iter().find(|p| p.name == *what) { p }
                else {
                    let a = fresh_list()?;
                    let mut h = g.clone(); h.packages.retain(|q| q.name != *what);
                    if h.packages.len() < g.packages.len() { let (debs, _) = plan(&a, &mut h, what)?; let mut l: Vec<String> = debs.iter().map(|d| format!("{} {}", d.name, d.version)).collect(); l.sort(); if l == field(&parts(what), "deb") { return Err(format!("{what} is already installed, in its newest version")) } }
                    from_archive(&a, &mut g, what)?
                };
            if g.packages.contains(&p) { return Err(format!("{} {} is already installed", p.name, p.version)) }
            let why = match g.packages.iter_mut().find(|q| q.name == p.name) { Some(q) => { let r = format!("{} {} to {}", p.name, q.version, p.version); *q = p; r } None => { let r = format!("add {} {}", p.name, p.version); g.packages.push(p); r } };
            next(g, why, now)?
        }
        ["remove", name] => {
            let mut g = wanted()?;
            if ["base", "core"].contains(name) { return Err(format!("the system does not start without {name}")) }
            if let Some(q) = g.packages.iter().find(|q| needs_of(&q.name).iter().any(|n| n == name)) { return Err(format!("{} stands on {name}. Remove {} first", q.name, q.name)) }
            let n = g.packages.len();
            g.packages.retain(|p| p.name != *name);
            if g.packages.len() == n { return Err(format!("{name} is not installed")) }
            next(g, format!("remove {name}"), now)?
        }
        ["update"] => { root()?; println!("{} packages, signed by Ubuntu.", archive::update()?) }
        ["find", word] => {
            let a = Archive::load()?; let w = word.to_lowercase();
            let mut hits: Vec<(u32, &archive::Deb)> = a.debs.values().filter_map(|d| { let n = &d.name; let r = if *n == w { 0 } else if n.starts_with(&w) { 1 } else if n.contains(&w) { 2 } else if d.about.to_lowercase().contains(&w) { 3 } else { return None }; let dull = n.starts_with("lib") || ["-dev", "-doc", "-dbg", "-data", "-common", "-dbgsym"].iter().any(|e| n.ends_with(e)); Some((r * 2 + dull as u32, d)) }).collect();
            hits.sort_by(|x, y| x.0.cmp(&y.0).then(x.1.name.len().cmp(&y.1.name.len())).then(x.1.name.cmp(&y.1.name)));
            if hits.is_empty() { println!("Nothing is called or described like that.") }
            for (_, d) in hits.iter().take(25) { println!("{:<28}{}", paint("1", &d.name), d.about) }
            if hits.len() > 25 { println!("and {} more. A longer word finds fewer.", hits.len() - 25) }
        }
        ["info", name] => {
            let have = wanted()?; let mine = have.packages.iter().find(|p| p.name == *name);
            if plain() {
                if let Some(p) = mine { println!("installed\t{}\t{}", p.version, p.size); for l in field(&parts(name), "deb") { println!("part\t{l}") } for n in needs_of(name) { println!("stands\t{n}") } }
                if is_recipe(name) { println!("recipe\tstraight from its makers"); return Ok(()) }
                if let Some(p) = shelf().into_iter().find(|p| p.name == *name) { println!("shelf\t{}\t{}", p.version, p.size); return Ok(()) }
                let a = Archive::load()?; let mut g = have.clone(); g.packages.retain(|p| p.name != *name); let (debs, on) = plan(&a, &mut g, name)?; let d = debs.iter().find(|d| d.name == *name).ok_or("nothing is known about it")?;
                println!("archive\t{}\t{}\t{}", d.version, debs.iter().map(|d| d.size).sum::<u64>(), debs.len()); for x in &debs { println!("needs\t{} {}\t{}", x.name, x.version, x.size) } for n in on { println!("stands\t{n}") } for n in &d.left_out { println!("without\t{n}") }
                return Ok(())
            }
            let a = Archive::load()?; let mut g = have.clone(); g.packages.retain(|p| p.name != *name); let (debs, on) = plan(&a, &mut g, name)?; if let Some(p) = mine { println!("Installed: {}\n", p.version) }
            let d = &a.debs[*name];
            println!("{} {}\n{}\n\n{} parts, {} to fetch{}", d.name, d.version, d.about, debs.len(), size(debs.iter().map(|d| d.size).sum()), if on.is_empty() { String::new() } else { format!(", stands on {}", on.join(", ")) });
        }
        ["system"] => {
            let have = update::number_of(&wanted()?.packages); let now = update::number_of(&Generation::load(running())?.packages);
            let on = Path::new(DATA).join("orbit/installed").exists();
            if plain() { println!("system\t{now}\t{have}\t{}", if on { "disk" } else { "medium" }) } else { println!("Vatra OS 0.7{}{}", if now > 0 { format!(", update {now}") } else { String::new() }, if have != now { format!(". Update {have} begins with the next restart") } else { String::new() }) }
            match update::look(None) {
                Ok(Some(u)) if u.number > have => { if plain() { println!("newer\t{}\t{}", u.number, u.shelf.packages.iter().filter(|p| p.locate().is_none()).map(|p| p.size).sum::<u64>() + if fs::read_to_string(Path::new(DATA).join("orbit/boot-id")).map_or(false, |t| t.trim() == u.boot.0) { 0 } else { u.boot.1 }); for n in &u.notes { println!("note\t{n}") } } else { println!("Update {} is there:", u.number); for n in &u.notes { println!("  {n}") } println!("Get it with: sudo orb system get") } }
                Ok(_) => println!("{}", if plain() { "uptodate\t1" } else { "It is up to date." }),
                Err(e) => if plain() { println!("trouble\t{e}") } else { return Err(e) }
            }
        }
        ["system", "get"] => system(None)?,
        ["system", "get", from] => system(Some(&fs::canonicalize(from).map(|p| p.to_string_lossy().into_owned()).unwrap_or(from.to_string())))?,
        ["updates"] => {
            let mut g = wanted()?; let a = Archive::load(); let mut n = 0;
            for p in g.packages.clone() {
                let old = parts(&p.name);
                let new = if is_recipe(&p.name) { Command::new(Path::new(RECIPES).join(&p.name)).arg("version").output().ok().map(|o| String::from_utf8_lossy(&o.stdout).trim().to_string()).filter(|v| !v.is_empty() && *v != p.version) }
                    else if let (true, Ok(a)) = (old.lines().any(|l| l == "from archive"), &a) { let mut h = g.clone(); h.packages.retain(|q| q.name != p.name); let (debs, _) = plan(a, &mut h, &p.name)?; let mut l: Vec<String> = debs.iter().map(|d| format!("{} {}", d.name, d.version)).collect(); l.sort(); let o = field(&old, "deb"); let k = l.iter().filter(|x| !o.contains(x)).count(); (l != o).then(|| format!("{} of {} parts", k.max(1), l.len())) } else { None };
                if let Some(v) = new { n += 1; if plain() { println!("update\t{}\t{}\t{v}", p.name, p.version) } else { println!("{:<20}{} -> {v}", p.name, p.version) } }
            }
            g.packages.clear(); if n == 0 && !plain() { println!("Everything you added is up to date, as far as the list of {} knows.", match archive::age() { Some(s) if s < 86400 => "today".to_string(), Some(s) => format!("{} days ago", s / 86400), None => "never".into() }) }
        }
        ["upgrade"] => {
            root()?;
            let mut g = wanted()?; let mut done = Vec::new();
            println!("{}Fetching the list of programs", if plain() { "say " } else { "" }); archive::update()?;
            let a = Archive::load()?;
            for p in g.packages.clone() {
                let old = parts(&p.name);
                FIRM.store(false, Ordering::SeqCst);
                let q = if is_recipe(&p.name) {
                    let v = Command::new(Path::new(RECIPES).join(&p.name)).arg("version").output().map(|o| String::from_utf8_lossy(&o.stdout).trim().to_string()).unwrap_or_default();
                    if v.is_empty() || v == p.version { continue }
                    from_recipe(&mut g, &p.name)
                } else if old.lines().any(|l| l == "from archive") {
                    let mut h = g.clone(); h.packages.retain(|q| q.name != p.name);
                    let (debs, _) = plan(&a, &mut h, &p.name)?;
                    let mut new: Vec<String> = debs.iter().map(|d| format!("{} {}", d.name, d.version)).collect(); new.sort();
                    if new == field(&old, "deb") { continue }
                    from_archive(&a, &mut g, &p.name)
                } else { continue };
                match q { Ok(q) => { done.push(format!("{} {}", q.name, q.version)); if let Some(x) = g.packages.iter_mut().find(|x| x.name == q.name) { *x = q } } Err(e) => println!("{}: {e}", p.name) }
            }
            if done.is_empty() { println!("Everything you added is up to date.") } else { next(g, format!("upgrade {}", done.join(", ")), now)? }
        }
        ["set", "clock", rest @ ..] if !rest.is_empty() => {
            root()?; let v = rest.join(" ");
            if v == "net" { // the time that large servers write under every answer. Good to a second, and enough to make secure pages work again
                need_net()?; let said = ["http://archive.ubuntu.com/ubuntu/", "http://detectportal.firefox.com/success.txt", "http://www.google.com/"].iter().find_map(|u| { let o = Command::new("curl").args(["-sI", "-m", "8", u]).output().ok()?; String::from_utf8_lossy(&o.stdout).lines().find_map(|l| l.to_ascii_lowercase().starts_with("date:").then(|| l[5..].trim().to_string())) }).ok_or("no server on the network told the time")?;
                if !Command::new("date").args(["-s", &said]).stdout(std::process::Stdio::null()).stderr(std::process::Stdio::null()).status().map_or(false, |s| s.success()) { return Err("the time that came cannot be read".into()) } }
            else { let ok = v.len() >= 16 && v.chars().all(|c| c.is_ascii_digit() || "-: ".contains(c)); if !ok || !Command::new("date").args(["-s", &v]).stdout(std::process::Stdio::null()).stderr(std::process::Stdio::null()).status().map_or(false, |s| s.success()) { return Err("write it like 2027-01-31 18:30".into()) } }
            let _ = Command::new("busybox").args(["hwclock", "-w", "-u"]).status(); println!("The clock is set.");
        }
        ["set", "updates", v] => {
            root()?; if *v == "-" { let _ = fs::remove_file(Path::new(DATA).join("etc/orbit/updates")); println!("The usual place, after the next start."); return Ok(()) }
            if !v.starts_with("https://") || v.len() > 300 || v.contains(char::is_whitespace) { return Err("the address has to begin with https://".into()) }
            put_etc("orbit/updates", format!("{v}\n").as_bytes())?; println!("Updates come from there now.");
        }
        ["set", "network", rest @ ..] if !rest.is_empty() => {
            root()?; let ip = |s: &str| s.parse::<std::net::Ipv4Addr>().is_ok(); let names = |s: &str| !s.is_empty() && s.split(',').all(ip);
            let t = match rest {
                ["auto"] => String::new(),
                ["names", n] if names(n) => format!("names {}\n", n.replace(',', " ")),
                [a, r, n] if names(n) && ip(r) && a.split_once('/').map_or(false, |(a, b)| ip(a) && b.parse::<u8>().map_or(false, |b| (1..=32).contains(&b))) => format!("address {a}\nrouter {r}\nnames {}\n", n.replace(',', " ")),
                _ => return Err("write it like 192.168.1.20/24 192.168.1.1 1.1.1.1".into()),
            };
            put_etc("vatra/network", t.as_bytes())?; let _ = ask("restart network"); println!("{}", if t.is_empty() { "The network gives the address." } else { "The network is set." });
        }
        ["put", from, to] => {
            root()?; let rel = to.strip_prefix("/etc/").filter(|r| !r.is_empty() && !r.split('/').any(|p| p.is_empty() || p == "." || p == "..")).ok_or("only files under /etc can be kept")?;
            put_etc(rel, &fs::read(from).map_err(|e| format!("{from}: {e}"))?)?; println!("{to} is changed and stays that way.");
        }
        ["unput", to] => {
            root()?; let rel = to.strip_prefix("/etc/").filter(|r| !r.split('/').any(|p| p.is_empty() || p == "." || p == "..")).ok_or("only files under /etc")?;
            fs::remove_file(Path::new(DATA).join("etc").join(rel)).map_err(|_| format!("{to} was never changed"))?; println!("After the next start it is as Vatra brings it.");
        }
        [v @ ("enable" | "disable"), name] => {
            root()?; if ["desktop", "seat", "udev", "hardware", "bus"].contains(name) { return Err(format!("without {name} there would be no screen")) }
            if !ask("status")?.lines().any(|l| l.split('\t').next() == Some(name)) { return Err(format!("there is no service called {name}")) }
            let mut l: BTreeSet<String> = fs::read_to_string("/etc/vatra/off").unwrap_or_default().lines().map(|l| l.trim().to_string()).filter(|l| !l.is_empty()).collect();
            if *v == "disable" { l.insert(name.to_string()); } else { l.remove(*name); }
            put_etc("vatra/off", l.iter().map(|l| format!("{l}\n")).collect::<String>().as_bytes())?; ask(&format!("{} {name}", if *v == "disable" { "stop" } else { "start" }))?;
        }
        ["set", what, rest @ ..] => {
            root()?;
            let mut v = rest.join("_");
            if v.is_empty() { print!("{}", if *what == "time" { "A city near you, for example Rome: " } else { "The new name: " }); let _ = std::io::stdout().flush(); std::io::stdin().read_line(&mut v).map_err(|e| e.to_string())?; v = v.trim().replace(' ', "_"); }
            let dir = Path::new(DATA).join("etc"); fs::create_dir_all(&dir).map_err(|e| e.to_string())?;
            match *what {
                "time" => {
                    fn look(d: &Path, w: &str, out: &mut Vec<std::path::PathBuf>) { if let Ok(r) = fs::read_dir(d) { for e in r.flatten() { let p = e.path(); if p.is_dir() { look(&p, w, out) } else if e.file_name().to_string_lossy().eq_ignore_ascii_case(w) { out.push(p) } } } }
                    let base = Path::new("/usr/share/zoneinfo"); let mut hits = Vec::new();
                    if v.contains('/') && !v.contains("..") && base.join(&v).is_file() { hits.push(base.join(&v)) } else if !v.is_empty() { look(base, &v, &mut hits) }
                    let z = hits.first().ok_or("no city of this name is known. Try the capital, or for example America/New_York")?;
                    for t in [dir.join("localtime"), "/etc/localtime".into()] { let _ = fs::remove_file(&t); std::os::unix::fs::symlink(z, &t).map_err(|e| e.to_string())? }
                    println!("The time zone is {}.", z.strip_prefix(base).unwrap_or(z).display());
                }
                "name" => {
                    if v.is_empty() || v.len() > 40 || !v.chars().all(|c| c.is_ascii_alphanumeric() || c == '-') { return Err("letters, numbers and - only".into()) }
                    for t in [dir.join("hostname"), "/etc/hostname".into()] { fs::write(&t, format!("{v}\n")).map_err(|e| e.to_string())? }
                    unsafe { libc::sethostname(v.as_ptr().cast(), v.len()); }
                }
                _ => return Err("time, name, clock, network or updates can be set".into()),
            }
        }
        ["install", disk] => { root()?; install(disk.trim_start_matches("/dev/"), false)? }
        ["install", disk, "--erase"] => { root()?; install(disk.trim_start_matches("/dev/"), true)? }
        ["renew"] => { root()?; renew()? }
        ["history"] => {
            let (c, r) = (Choice::load(), running());
            if plain() { let mut before: Option<Generation> = None; for n in generations() { if let Ok(g) = Generation::load(n) {
                println!("generation\t{n}\t{}\t{}\t{}{}{}", g.created, g.reason, if n == r { "running " } else { "" }, if n == c.current && n != r { "next " } else { "" }, if n == c.good { "good" } else { "" });
                if let Some(b) = &before { for p in &g.packages { match b.packages.iter().find(|q| q.name == p.name) { None => println!("plus\t{} {}", p.name, p.version), Some(q) if q.hash != p.hash => println!("change\t{} {} to {}", p.name, q.version, p.version), _ => {} } } for q in b.packages.iter().filter(|q| !g.packages.iter().any(|p| p.name == q.name)) { println!("minus\t{} {}", q.name, q.version) } }
                before = Some(g);
            } } return Ok(()) }
            for n in generations() { match Generation::load(n) {
                Ok(g) => println!("{:>4}  {}  {:<34}{}", n, when(g.created), g.reason, [(n == r, "running"), (n == c.current && n != r, "next"), (n == c.good && n != r, "last good")].iter().filter(|x| x.0).map(|x| paint("1", x.1)).collect::<Vec<_>>().join(", ")),
                Err(e) => println!("{n:>4}  {e}"),
            } }
        }
        ["diff", x, y] => {
            let f = |s: &str| s.parse().map_err(|_| "give two generation numbers".to_string()).and_then(Generation::load);
            let (a, b) = (f(x)?, f(y)?);
            let mut same = true;
            for p in &b.packages { match a.packages.iter().find(|q| q.name == p.name) { None => { same = false; println!("{} {} {}", paint("32", "+"), p.name, p.version) } Some(q) if q.hash != p.hash => { same = false; println!("{} {} {} to {}", paint("33", "~"), p.name, q.version, p.version) } _ => {} } }
            for q in a.packages.iter().filter(|q| !b.packages.iter().any(|p| p.name == q.name)) { same = false; println!("{} {} {}", paint("31", "-"), q.name, q.version) }
            if same { println!("The same packages.") }
        }
        ["back"] => { let r = running(); let n = generations().into_iter().rev().find(|&n| n < r).ok_or("this is the first generation")?; go(n, now)? }
        ["use", n] => go(n.parse().map_err(|_| "give the number of a generation. See: orb history")?, now)?,
        ["check"] => {
            let g = Generation::load(running())?;
            let mut bad = 0;
            for p in &g.packages { match p.check() { Ok(_) => println!("{}  {}", paint("32", "ok"), p.name), Err(e) => { bad += 1; println!("{}  {e}", paint("31", "!!")) } } }
            if bad > 0 { return Err(format!("{bad} packages are damaged. Go to an older generation, or add them again")) }
        }
        ["clean"] => {
            root()?;
            let (c, r) = (Choice::load(), running());
            let mut keep = Vec::new();
            let mut gone = 0;
            for n in generations() { if [c.current, c.good, r].contains(&n) { if let Ok(g) = Generation::load(n) { keep.extend(g.packages.iter().map(|p| p.file())) } } else if fs::remove_file(Path::new(DATA).join("orbit/generations").join(n.to_string())).is_ok() { gone += 1 } }
            let mut freed = 0;
            if let Ok(d) = fs::read_dir(Path::new(DATA).join("orbit/store")) { for e in d.flatten() { if !keep.contains(&e.file_name().to_string_lossy().to_string()) { let n = e.metadata().map(|m| m.len()).unwrap_or(0); if fs::remove_file(e.path()).is_ok() { freed += n } } } }
            println!("{gone} generations deleted, {} freed.", size(freed));
        }
        ["pack", dir, name, version] => {
            if !Path::new(dir).is_dir() { return Err(format!("{dir} is not a folder")) }
            let temp = format!(".{name}.orb.part");
            let _ = fs::remove_file(&temp);
            // Fixed times and owners: the same content always gives the same fingerprint
            let ok = Command::new("mksquashfs").args([*dir, &temp, "-noappend", "-all-root", "-no-progress", "-quiet", "-no-exports", "-comp", "zstd", "-Xcompression-level", &std::env::var("ORB_LEVEL").unwrap_or("19".into()), "-b", "256K", "-mkfs-time", "0"]).args(if std::env::var_os("ORB_DATES").is_some() { &[][..] } else { &["-all-time", "0"][..] }).status().map_err(|e| format!("mksquashfs: {e}"))?.success();
            if !ok { return Err("the package could not be made".into()) }
            let p = Package { name: name.to_string(), version: version.to_string(), hash: hash_file(Path::new(&temp)).map_err(|e| e.to_string())?, size: fs::metadata(&temp).map_err(|e| e.to_string())?.len() };
            fs::rename(&temp, p.file()).map_err(|e| e.to_string())?;
            println!("package {} {} {} {}", p.name, p.version, p.hash, p.size);
        }
        ["disks"] => {
            let mut names: Vec<String> = fs::read_dir("/sys/class/block").map_err(|e| e.to_string())?.flatten().filter_map(|e| e.file_name().into_string().ok()).filter(|n| !["loop", "ram", "zram", "dm-", "fd", "nbd", "sr"].iter().any(|p| n.starts_with(p)) && Path::new("/sys/class/block").join(n).join("device").exists()).collect();
            names.sort();
            if plain() { for n in &names { let sys = |f: &str| fs::read_to_string(format!("/sys/class/block/{n}/{f}")).unwrap_or_default().trim().to_string(); let bytes = sys("size").parse::<u64>().unwrap_or(0) * 512; let busy = fs::read_to_string("/proc/mounts").unwrap_or_default().lines().any(|l| l.starts_with(&format!("/dev/{n}"))); println!("disk\t{n}\t{bytes}\t{}\t{} {}", if busy { "in use".into() } else { match empty(n) { Ok(_) => "empty".to_string(), Err(e) => e } }, sys("device/vendor"), sys("device/model")) } return Ok(()) }
            if names.is_empty() { println!("No disk is connected. In a virtual machine, add an empty virtual disk and start again.") }
            for n in &names { match empty(n) { Ok(s) => println!("{n:<10}{:>10}   {}", size(s), paint("32", &format!("empty. Install Vatra OS there with: sudo orb install {n}"))), Err(e) => println!("{n:<10}{:>10}   {e}", "") } }
        }
        ["keep", disk] => {
            root()?;
            let n = disk.trim_start_matches("/dev/");
            let s = empty(n).map_err(|e| format!("{n}: {e}. Only an empty disk is ever touched"))?;
            print!("Prepare {n} ({}) for Vatra OS? Type yes: ", size(s));
            let _ = std::io::stdout().flush();
            let mut a = String::new();
            std::io::stdin().read_line(&mut a).map_err(|e| e.to_string())?;
            if a.trim() != "yes" { return Err("nothing was changed".into()) }
            if !Command::new("mkfs.ext4").args(["-q", "-L", "ORBIT-DATA", &format!("/dev/{n}")]).status().map_err(|e| e.to_string())?.success() { return Err("the disk could not be prepared".into()) }
            println!("Ready. From the next start on, your files and packages stay on {n}. Files from this session do not move over.");
        }
        ["services"] => for l in ask("status")?.lines() { let f: Vec<&str> = l.split('\t').collect(); if f.len() == 4 { println!("{:<14}{}  {:>7}   {} s", f[0], paint(match f[1] { "running" | "done" => "32", "failed" => "31", _ => "33" }, &format!("{:<9}", f[1])), if f[2] == "0" { "" } else { f[2] }, f[3]) } },
        [v @ ("start" | "stop" | "restart"), n] => { root()?; ask(&format!("{v} {n}"))?; }
        ["log"] => print!("{}", fs::read_to_string("/run/orbit/log/init").map_err(|e| e.to_string())?),
        ["log", n] if !n.contains('/') => print!("{}", fs::read_to_string(format!("/run/orbit/log/{n}")).map_err(|_| format!("{n} has said nothing"))?),
        ["off"] => { ask("poweroff")?; }
        ["restart-machine"] => { ask("reboot")?; }
        [w, ..] => { const ALL: &[&str] = &["list", "available", "find", "info", "add", "remove", "update", "updates", "upgrade", "history", "diff", "back", "use", "check", "clean", "disks", "install", "renew", "keep", "services", "start", "stop", "restart", "log", "off", "set", "put", "unput", "enable", "disable", "system", "help"];
            let near = ALL.iter().find(|x| x.starts_with(&w[..w.len().min(3)])); return Err(match (ALL.contains(w), near) { (true, _) => format!("orb {w} needs something else behind it. See: orb help"), (_, Some(n)) => format!("there is no \"{w}\". Did you mean: orb {n}"), _ => format!("there is no \"{w}\". See: orb help") }) }
    }
    Ok(())
}

fn main() {
    let all: Vec<String> = std::env::args().skip(1).collect();
    let a: Vec<&str> = all.iter().map(|s| s.as_str()).filter(|s| !["--now", "--plain", "--yes"].contains(s)).collect();
    let now = all.iter().any(|s| s == "--now"); YES.store(all.iter().any(|s| s == "--yes"), Ordering::SeqCst);
    archive::PLAIN.store(all.iter().any(|s| s == "--plain"), Ordering::SeqCst);
    if plain() && matches!(a.first(), Some(&("add" | "upgrade" | "update"))) { listen() }
    unsafe { libc::signal(libc::SIGPIPE, libc::SIG_DFL); }
    if let Err(e) = run(&a, now) { if plain() { println!("error {}", e.replace('\n', " ")) } else { eprintln!("orb: {e}") } exit(1) }
}
