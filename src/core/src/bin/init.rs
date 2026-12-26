//! PID 1. Finds the system, checks it, stacks it, enters it, then starts and watches the services.
use orbit_core::*;
use std::collections::BTreeMap;
use std::ffi::CString;
use std::fs::{self, File, OpenOptions};
use std::io::{Read, Seek, SeekFrom, Write};
use std::os::fd::AsRawFd;
use std::os::unix::fs::{symlink, PermissionsExt};
use std::os::unix::net::UnixListener;
use std::os::unix::process::CommandExt;
use std::path::Path;
use std::process::{Command, Stdio};
use std::sync::atomic::{AtomicI32, Ordering};
use std::time::{Duration, Instant};

const ROOT: &str = "/run/orbit/root";
static WANTED: AtomicI32 = AtomicI32::new(0);

fn c(s: &str) -> CString { CString::new(s).unwrap_or_default() }
fn up() -> f64 { fs::read_to_string("/proc/uptime").ok().and_then(|t| t.split(' ').next()?.parse().ok()).unwrap_or(0.0) }
fn say(text: &str) {
    let line = format!("[{:7.2}] vatra: {text}\n", up());
    if let Ok(mut f) = OpenOptions::new().write(true).open("/dev/kmsg") { let _ = f.write_all(format!("<5>vatra: {text}").as_bytes()); }
    if let Ok(mut f) = OpenOptions::new().append(true).create(true).open("/run/orbit/log/init") { let _ = f.write_all(line.as_bytes()); }
}
fn mount(what: &str, to: &str, kind: &str, flags: libc::c_ulong, opts: &str) -> Result<()> {
    let _ = fs::create_dir_all(to);
    let (a, b, k, o) = (c(what), c(to), c(kind), c(opts));
    if unsafe { libc::mount(a.as_ptr(), b.as_ptr(), k.as_ptr(), flags, o.as_ptr().cast()) } == 0 { Ok(()) } else { Err(format!("{to}: {}", std::io::Error::last_os_error())) }
}
fn unmount(p: &str) { unsafe { libc::umount2(c(p).as_ptr(), libc::MNT_DETACH); } }
fn option(name: &str) -> Option<String> {
    fs::read_to_string("/proc/cmdline").ok()?.split_whitespace().find_map(|w| { let (k, v) = w.split_once('=').unwrap_or((w, "")); (k == name).then(|| v.to_string()) })
}

/// ext4 and ISO 9660 keep their label at a fixed place. That is all we need to know about a disk.
fn label(dev: &str) -> Option<(&'static str, String)> {
    let mut f = File::open(dev).ok()?;
    let mut read = |at: u64, n: usize| { let mut b = vec![0u8; n]; f.seek(SeekFrom::Start(at)).ok()?; f.read_exact(&mut b).ok()?; Some(b) };
    let text = |b: &[u8]| String::from_utf8_lossy(b).trim_matches(|c: char| c == '\0' || c == ' ').to_string();
    if let Some(b) = read(1024 + 0x38, 2) { if b == [0x53, 0xef] { return Some(("ext4", text(&read(1024 + 0x78, 16)?))) } }
    if let Some(b) = read(32769, 5) { if b == b"CD001" { return Some(("iso9660", text(&read(32808, 32)?))) } }
    None
}
fn find(want: &str) -> Option<(String, &'static str)> {
    let mut names: Vec<_> = fs::read_dir("/sys/class/block").ok()?.flatten().filter_map(|e| e.file_name().into_string().ok()).filter(|n| !n.starts_with("loop") && !n.starts_with("ram") && !n.starts_with("zram")).collect();
    names.sort();
    names.into_iter().find_map(|n| { let d = format!("/dev/{n}"); label(&d).filter(|(_, l)| l == want).map(|(k, _)| (d, k)) })
}

#[repr(C)]
struct LoopConfig { fd: u32, block: u32, info: [u64; 29], spare: [u64; 8] }
/// Puts a package behind a loop device and mounts it, read-only.
fn attach(file: &Path, to: &str) -> Result<()> {
    let err = |w: &str| format!("{w}: {}", std::io::Error::last_os_error());
    let ctl = File::open("/dev/loop-control").map_err(|e| e.to_string())?;
    let src = File::open(file).map_err(|e| e.to_string())?;
    for _ in 0..20 {
        let n = unsafe { libc::ioctl(ctl.as_raw_fd(), 0x4C82) };
        if n < 0 { return Err(err("no free loop device")) }
        let dev = format!("/dev/loop{n}");
        let lo = match File::open(&dev) { Ok(f) => f, Err(_) => { std::thread::sleep(Duration::from_millis(5)); continue } };
        let mut cfg = LoopConfig { fd: src.as_raw_fd() as u32, block: 0, info: [0; 29], spare: [0; 8] };
        // loop_info64: the flags stand at byte 52. 1 read-only, 4 free itself after unmounting, 16 direct
        unsafe { (cfg.info.as_mut_ptr() as *mut u8).add(52).cast::<u32>().write_unaligned(1 | 4) }
        if unsafe { libc::ioctl(lo.as_raw_fd(), 0x4C0A, &cfg) } < 0 {
            if std::io::Error::last_os_error().raw_os_error() == Some(libc::EBUSY) { continue }
            return Err(err("loop device"));
        }
        return mount(&dev, to, "squashfs", libc::MS_RDONLY | libc::MS_NODEV, "");
    }
    Err("no loop device answered".into())
}

/// The mark, while there is nothing else to see. Drawn once into the picture memory, takes a few milliseconds
fn splash() {
    #[repr(C)] struct Screen { v: [u32; 40] }
    #[repr(C)] struct Fixed { id: [u8; 16], start: u64, len: u32, a: [u32; 3], pan: [u16; 3], line: u32, rest: [u8; 64] }
    let Ok(mut f) = OpenOptions::new().read(true).write(true).open("/dev/fb0") else { return };
    let (mut v, mut x): (Screen, Fixed) = unsafe { std::mem::zeroed() };
    if unsafe { libc::ioctl(f.as_raw_fd(), 0x4600, &mut v) < 0 || libc::ioctl(f.as_raw_fd(), 0x4602, &mut x) < 0 } { return }
    // Nobody may have switched the screen on yet: the text console waits until there is text
    v.v[21] = 128; unsafe { libc::ioctl(f.as_raw_fd(), 0x4601, &mut v); libc::ioctl(f.as_raw_fd(), 0x4611, 0); }
    let (w, h, bits, line) = (v.v[0] as usize, v.v[1] as usize, v.v[6], x.line as usize);
    if bits != 32 || w < 320 || h < 240 || line < w * 4 || line > 1 << 20 || h > 1 << 14 { return }
    const HEARTH: &[(f64, f64)] = &[(3., 17.), (17., 17.), (32., 45.5), (47., 17.), (61., 17.), (38.5, 60.), (25.5, 60.)];
    const EMBER: &[(f64, f64)] = &[(34.5, 2.), (40.5, 17.5), (32., 33.5), (24., 18.5)];
    const GLOW: &[(f64, f64)] = &[(34.5, 2.), (24., 18.5), (32., 33.5)];
    let within = |p: &[(f64, f64)], x: f64, y: f64| { let mut i = false; let mut j = p.len() - 1; for k in 0..p.len() { let (a, b) = (p[k], p[j]); if (a.1 > y) != (b.1 > y) && x < (b.0 - a.0) * (y - a.1) / (b.1 - a.1) + a.0 { i = !i } j = k } i };
    let back = [0x1d_u8, 0x1a, 0x16];
    let mut all = vec![0u8; line * h];
    for q in all.chunks_exact_mut(4) { q[0] = back[0]; q[1] = back[1]; q[2] = back[2]; }
    let z = (h / 6).clamp(80, 220); let (x0, y0) = ((w - z) / 2, (h - z) / 2);
    for y in 0..z { for x in 0..z {
        let mut c = [0u32; 3];
        for s in 0..9 { let (px, py) = ((x as f64 + (s % 3) as f64 / 3. + 0.17) * 64. / z as f64, (y as f64 + (s / 3) as f64 / 3. + 0.17) * 64. / z as f64); let k = if within(GLOW, px, py) { [0x40, 0xa3, 0xf4] } else if within(EMBER, px, py) { [0x2d, 0x58, 0xe8] } else if within(HEARTH, px, py) { [0xec, 0xef, 0xf1] } else { [back[0] as u32, back[1] as u32, back[2] as u32] }; for i in 0..3 { c[i] += k[i] } }
        let at = (y0 + y) * line + (x0 + x) * 4; for i in 0..3 { all[at + i] = (c[i] / 9) as u8 }
    } }
    let _ = f.write_all(&all);
}
fn begin() {
    let _ = mount("proc", "/proc", "proc", libc::MS_NOSUID | libc::MS_NODEV | libc::MS_NOEXEC, "");
    let _ = mount("sys", "/sys", "sysfs", libc::MS_NOSUID | libc::MS_NODEV | libc::MS_NOEXEC, "");
    let _ = mount("dev", "/dev", "devtmpfs", libc::MS_NOSUID, "mode=0755");
    let _ = mount("run", "/run", "tmpfs", libc::MS_NOSUID | libc::MS_NODEV, "mode=0755");
    let _ = fs::create_dir_all("/run/orbit/log");
    if option("quiet").is_some() { splash() }
    // The program must outlive the first memory disk: a restart without the firmware begins from this copy
    let _ = fs::copy("/proc/self/exe", "/run/orbit/init");
    let start = Instant::now();
    // An installed Vatra OS says so when it starts. Everything it needs is then on its own disk
    let disk = option("orbit.disk").is_some();
    while disk && find("ORBIT-DATA").is_none() && start.elapsed() < Duration::from_secs(20) { std::thread::sleep(Duration::from_millis(30)) }
    while !disk && start.elapsed() < Duration::from_secs(20) {
        if let Some((dev, kind)) = find("ORBIT") {
            if mount(&dev, MEDIA, kind, libc::MS_RDONLY, "").is_ok() { say(&format!("system found on {dev}")); break }
        }
        std::thread::sleep(Duration::from_millis(60));
    }
    match if option("orbit.nodata").is_some() { None } else { find("ORBIT-DATA") } {
        Some((dev, kind)) if mount(&dev, DATA, kind, libc::MS_NOSUID | libc::MS_NODEV | libc::MS_NOATIME, "").is_ok() => say(&format!("your files are on {dev}")),
        _ => { let _ = mount("orbit-data", DATA, "tmpfs", libc::MS_NOSUID | libc::MS_NODEV, "mode=0755"); say("no data disk, changes last until the machine is turned off") }
    }
    if disk { forget_visits() }
    match follow_medium() { Ok(Some(n)) => say(&format!("the medium is newer, generation {n} was made from it")), Err(e) => say(&format!("the medium could not be compared: {e}")), _ => {} }
}

/// Builds the root of one generation under ROOT. Every package is checked before anything of it is used.
fn stack(g: &Generation, check: bool) -> Result<()> {
    let t = Instant::now();
    let files = if check { g.check()? } else { g.packages.iter().map(|p| p.locate().ok_or(format!("{} is missing", p.file()))).collect::<Result<Vec<_>>>()? };
    if check { say(&format!("{} packages checked in {} ms", files.len(), t.elapsed().as_millis())) }
    // Short names, because the whole list has to fit into one page of memory
    let mut lower = Vec::new();
    for (i, f) in files.iter().enumerate() {
        let at = format!("/run/orbit/p/{i}");
        attach(f, &at).map_err(|e| format!("{}: {e}", g.packages[i].name))?;
        lower.push(at);
    }
    lower.reverse();
    mount("orbit-changes", "/run/orbit/rw", "tmpfs", libc::MS_NOSUID | libc::MS_NODEV, "mode=0755")?;
    for d in ["/run/orbit/rw/up", "/run/orbit/rw/work"] { fs::create_dir_all(d).map_err(|e| e.to_string())? }
    mount("orbit", ROOT, "overlay", 0, &format!("lowerdir={},upperdir=/run/orbit/rw/up,workdir=/run/orbit/rw/work", lower.join(":")))
}
fn unstack() {
    if let Ok(d) = fs::read_dir("/run/orbit/live") { for e in d.flatten() { unmount(&e.path().to_string_lossy()); let _ = fs::remove_dir(e.path()); } }
    unmount(ROOT);
    unmount("/run/orbit/rw");
    for i in 0..256 { let p = format!("/run/orbit/p/{i}"); if !Path::new(&p).exists() { break } unmount(&p) }
}

fn enter(soft: bool) {
    let (check, asked) = (option("orbit.check").as_deref() != Some("no"), if soft { None } else { option("orbit.generation").and_then(|v| v.parse().ok()) });
    let mut choice = Choice::load();
    for n in choice.order(asked, &generations()) {
        let done = Generation::load(n).and_then(|g| stack(&g, check).map(|_| g));
        match done {
            Ok(g) => {
                if n != choice.current && asked != Some(n) { say(&format!("generation {} did not work, going back to {n}", choice.current)); choice = Choice { current: n, good: choice.good, tries: 0 } }
                choice.tries += 1;
                let _ = choice.save();
                let _ = fs::write("/run/orbit/generation", n.to_string());
                say(&format!("generation {n}: {} packages", g.packages.len()));
                return into_root();
            }
            Err(e) => { say(&format!("generation {n} refused: {e}")); unstack() }
        }
    }
    say("no generation can be started");
    rescue()
}
fn into_root() {
    for d in ["proc", "sys", "dev", "run", "tmp", "home", "root"] { let _ = fs::create_dir_all(format!("{ROOT}/{d}")); }
    for d in ["proc", "sys", "dev", "run"] { let _ = mount(&format!("/{d}"), &format!("{ROOT}/{d}"), "", libc::MS_BIND | libc::MS_REC, ""); }
    unsafe {
        libc::chdir(c(ROOT).as_ptr());
        libc::mount(c(".").as_ptr(), c("/").as_ptr(), std::ptr::null(), libc::MS_MOVE, std::ptr::null());
        libc::chroot(c(".").as_ptr());
        libc::chdir(c("/").as_ptr());
    }
}
fn rescue() -> ! {
    say("opening the rescue shell");
    for sh in ["/bin/busybox", "/bin/sh"] { if Path::new(sh).exists() { let _ = Command::new(sh).arg("sh").status(); } }
    let s = std::thread::spawn(|| unsafe { libc::sync() }); let t = Instant::now(); while !s.is_finished() && t.elapsed() < Duration::from_secs(8) { std::thread::sleep(Duration::from_millis(20)) }
    unsafe { libc::reboot(libc::RB_AUTOBOOT); }
    loop { std::thread::sleep(Duration::from_secs(60)) }
}

fn prepare() {
    let _ = mount("tmp", "/tmp", "tmpfs", libc::MS_NOSUID | libc::MS_NODEV, "mode=1777");
    let _ = mount("pts", "/dev/pts", "devpts", libc::MS_NOSUID | libc::MS_NOEXEC, "gid=5,mode=0620,ptmxmode=0666");
    let _ = mount("shm", "/dev/shm", "tmpfs", libc::MS_NOSUID | libc::MS_NODEV, "mode=1777");
    let _ = mount("cgroup", "/sys/fs/cgroup", "cgroup2", libc::MS_NOSUID | libc::MS_NODEV | libc::MS_NOEXEC, "");
    for (a, b) in [("/proc/self/fd", "/dev/fd"), ("/proc/self/fd/0", "/dev/stdin"), ("/proc/self/fd/1", "/dev/stdout"), ("/proc/self/fd/2", "/dev/stderr")] { let _ = symlink(a, b); }
    // Personal files live on the data disk. The home that a package brings is only the first content
    let home = format!("{DATA}/home/orbit");
    if !Path::new(&home).exists() {
        let _ = fs::create_dir_all(&home);
        let _ = Command::new("/bin/cp").args(["-a", "/etc/skel/.", &home]).status();
        let _ = Command::new("/bin/chown").args(["-R", "1000:1000", &home]).status();
    }
    let _ = mount(&format!("{DATA}/home"), "/home", "", libc::MS_BIND, "");
    let _ = fs::create_dir_all("/run/user/1000");
    unsafe { libc::chown(c("/run/user/1000").as_ptr(), 1000, 1000); }
    let _ = fs::set_permissions("/run/user/1000", fs::Permissions::from_mode(0o700));
    // An own number for this machine, made once and kept with the files
    let id = format!("{DATA}/machine-id");
    if !Path::new(&id).exists() {
        let mut b = [0u8; 16];
        if File::open("/dev/urandom").and_then(|mut f| f.read_exact(&mut b)).is_ok() { let _ = write_safely(Path::new(&id), (b.iter().map(|x| format!("{x:02x}")).collect::<String>() + "\n").as_bytes()); }
    }
    let _ = fs::copy(&id, "/etc/machine-id");
    // What was set by hand for this machine: time zone, name, network, own services, any file under /etc that was changed on purpose
    if Path::new(&format!("{DATA}/etc")).is_dir() { let _ = Command::new("/bin/cp").args(["-a", "--remove-destination", &format!("{DATA}/etc/."), "/etc/"]).status(); }
    let name = fs::read_to_string("/etc/hostname").unwrap_or("orbit".into());
    unsafe { libc::sethostname(c(name.trim()).as_ptr(), name.trim().len()); }
    // Memory that is not used right now is compressed before anything slow happens
    if let Ok(m) = fs::read_to_string("/proc/meminfo") {
        let kb: u64 = m.lines().next().and_then(|l| l.split_whitespace().nth(1)?.parse().ok()).unwrap_or(0);
        if fs::write("/sys/block/zram0/disksize", format!("{}K", kb / 2)).is_ok() {
            let _ = Command::new("/sbin/mkswap").arg("/dev/zram0").stdout(Stdio::null()).stderr(Stdio::null()).status();
            unsafe { libc::swapon(c("/dev/zram0").as_ptr(), 0x8000 | 100); }
            let _ = fs::write("/proc/sys/vm/swappiness", "150");
        }
    }
    unsafe {
        let mut r: libc::ifreq = std::mem::zeroed();
        for (i, b) in b"lo".iter().enumerate() { r.ifr_name[i] = *b as libc::c_char }
        r.ifr_ifru.ifru_flags = libc::IFF_UP as i16;
        let s = libc::socket(libc::AF_INET, libc::SOCK_DGRAM, 0);
        libc::ioctl(s, libc::SIOCSIFFLAGS as _, &r);
        libc::close(s);
    }
}

#[derive(PartialEq, Clone, Copy)]
enum State { Waiting, Starting, Running, Done, Failed, Stopped }
struct Job { s: Service, state: State, pid: i32, began: Instant, since: f64, fails: u32, again: Option<Instant> }

fn user_of(name: &str) -> (u32, u32, String) {
    fs::read_to_string("/etc/passwd").ok().and_then(|t| t.lines().find_map(|l| { let f: Vec<&str> = l.split(':').collect(); (f.len() > 5 && f[0] == name).then(|| (f[2].parse().unwrap_or(65534), f[3].parse().unwrap_or(65534), f[5].to_string())) })).unwrap_or((0, 0, "/root".into()))
}
fn groups_of(name: &str, own: u32) -> Vec<u32> {
    let mut g = vec![own];
    if let Ok(t) = fs::read_to_string("/etc/group") { for l in t.lines() { let f: Vec<&str> = l.split(':').collect(); if f.len() > 3 && f[3].split(',').any(|m| m == name) { g.extend(f[2].parse::<u32>()) } } }
    g
}

fn launch(j: &mut Job) {
    let s = &j.s;
    let (uid, gid, home) = user_of(&s.user);
    let groups = groups_of(&s.user, gid);
    let out = OpenOptions::new().create(true).append(true).open(format!("/run/orbit/log/{}", s.name));
    let mut cmd = Command::new(&s.run[0]);
    cmd.args(&s.run[1..]).env_clear().env("PATH", "/usr/local/bin:/usr/bin:/usr/sbin:/bin:/sbin").env("HOME", &home).env("USER", &s.user).env("LANG", "C.UTF-8").env("SHELL", "/bin/bash").current_dir(if uid == 0 { "/" } else { &home });
    if uid == 1000 { cmd.env("XDG_RUNTIME_DIR", "/run/user/1000"); }
    for (k, v) in &s.env { cmd.env(k, v); }
    let tty = s.tty.as_ref().map(|t| c(t));
    if tty.is_none() {
        cmd.stdin(Stdio::null());
        if let Ok(f) = out { if let Ok(g) = f.try_clone() { cmd.stdout(f).stderr(g); } }
    }
    // Every service gets its own cgroup, so that stopping it also stops what it started
    let group = format!("/sys/fs/cgroup/{}", s.name);
    let _ = fs::create_dir_all(&group);
    let procs = c(&format!("{group}/cgroup.procs"));
    unsafe {
        cmd.pre_exec(move || {
            libc::setsid();
            let fd = libc::open(procs.as_ptr(), libc::O_WRONLY);
            if fd >= 0 { libc::write(fd, b"0".as_ptr().cast(), 1); libc::close(fd); }
            if let Some(t) = &tty {
                let fd = libc::open(t.as_ptr(), libc::O_RDWR);
                if fd >= 0 { libc::ioctl(fd, libc::TIOCSCTTY as _, 1); for i in 0..3 { libc::dup2(fd, i); } if fd > 2 { libc::close(fd); } }
            }
            let mut none: libc::sigset_t = std::mem::zeroed();
            libc::sigemptyset(&mut none);
            libc::sigprocmask(libc::SIG_SETMASK, &none, std::ptr::null_mut());
            if uid != 0 { if libc::setgroups(groups.len(), groups.as_ptr()) != 0 || libc::setgid(gid) != 0 || libc::setuid(uid) != 0 { return Err(std::io::Error::last_os_error()) } }
            Ok(())
        });
    }
    j.began = Instant::now();
    j.since = up();
    match cmd.spawn() {
        Ok(p) => { j.pid = p.id() as i32; j.state = if s.once || s.ready.is_some() { State::Starting } else { State::Running } }
        Err(e) => { say(&format!("{} cannot start: {e}", s.name)); j.pid = 0; j.state = State::Failed }
    }
}
fn kill_group(name: &str, hard: bool) {
    if hard { let _ = fs::write(format!("/sys/fs/cgroup/{name}/cgroup.kill"), "1"); return }
    if let Ok(t) = fs::read_to_string(format!("/sys/fs/cgroup/{name}/cgroup.procs")) { for p in t.lines().filter_map(|l| l.parse::<i32>().ok()) { unsafe { libc::kill(p, libc::SIGTERM); } } }
}

/// Without these there is no screen, so they always start
const NEEDED: &[&str] = &["desktop", "seat", "udev", "hardware", "bus"];

extern "C" fn on_signal(n: i32) { WANTED.store(n, Ordering::SeqCst) }

fn watch() {
    for (s, _) in [(libc::SIGTERM, 0), (libc::SIGINT, 0), (libc::SIGUSR1, 0), (libc::SIGUSR2, 0), (libc::SIGHUP, 0)] { unsafe { libc::signal(s, on_signal as *const () as libc::sighandler_t); } }
    unsafe { libc::reboot(libc::RB_DISABLE_CAD); }
    let mut jobs: BTreeMap<String, Job> = BTreeMap::new();
    // Services of the system, and own ones of the person. The names in /etc/vatra/off wait until somebody starts them
    let off = fs::read_to_string("/etc/vatra/off").unwrap_or_default();
    for dir in ["/usr/lib/orbit/services", "/etc/vatra/services"] { if let Ok(d) = fs::read_dir(dir) {
        for e in d.flatten() {
            let name = e.file_name().to_string_lossy().to_string();
            match fs::read_to_string(e.path()).map_err(|e| e.to_string()).and_then(|t| Service::parse(&name, &t)) {
                Ok(s) => { let state = if !NEEDED.contains(&name.as_str()) && off.lines().any(|l| l.trim() == name) { State::Stopped } else { State::Waiting }; jobs.insert(name, Job { s, state, pid: 0, began: Instant::now(), since: 0.0, fails: 0, again: None }); }
                Err(e) => say(&e),
            }
        }
    } }
    let _ = fs::remove_file(SOCKET);
    let door = UnixListener::bind(SOCKET).ok();
    if let Some(d) = &door { let _ = d.set_nonblocking(true); let _ = fs::set_permissions(SOCKET, fs::Permissions::from_mode(0o660)); unsafe { libc::chown(c(SOCKET).as_ptr(), 0, 1000); } }
    let mut proven = false;
    loop {
        // Who has ended?
        loop {
            let mut st = 0;
            let pid = unsafe { libc::waitpid(-1, &mut st, libc::WNOHANG) };
            if pid <= 0 { break }
            let good = libc::WIFEXITED(st) && libc::WEXITSTATUS(st) == 0;
            if let Some(j) = jobs.values_mut().find(|j| j.pid == pid) {
                j.pid = 0;
                if j.state == State::Stopped { continue }
                if j.s.once { j.state = if good { State::Done } else { State::Failed }; if !good { say(&format!("{} failed", j.s.name)) } continue }
                // Started again, but slower and slower if it keeps falling over
                j.fails = if j.began.elapsed() > Duration::from_secs(20) { 0 } else { j.fails + 1 };
                kill_group(&j.s.name, true);
                if j.fails > 6 { j.state = State::Failed; say(&format!("{} keeps stopping, giving up", j.s.name)) }
                else { j.state = State::Waiting; j.again = Some(Instant::now() + Duration::from_millis(150u64 << j.fails)); if j.fails > 0 { say(&format!("{} stopped, starting it again", j.s.name)) } }
            }
        }
        // Who can start? Everything whose needs are met starts at the same time
        let ready: Vec<String> = jobs.iter().filter(|(_, j)| match j.state { State::Running | State::Done => true, _ => false }).map(|(n, _)| n.clone()).collect();
        for j in jobs.values_mut() {
            match j.state {
                State::Waiting if j.again.map_or(true, |t| Instant::now() >= t) && j.s.after.iter().all(|a| ready.contains(a)) => { j.again = None; launch(j) }
                State::Starting => if let Some(p) = &j.s.ready { if Path::new(p).exists() { j.state = State::Running; say(&format!("{} is up", j.s.name)) } },
                _ => {}
            }
        }
        if !proven && jobs.values().any(|j| j.s.proof && j.state == State::Running && j.began.elapsed() > Duration::from_secs(3)) {
            proven = true;
            let mut ch = Choice::load();
            if let Ok(n) = fs::read_to_string("/run/orbit/generation") { ch.good = n.trim().parse().unwrap_or(ch.good) }
            ch.tries = 0;
            let _ = ch.save();
            say(&format!("generation {} works", ch.good));
        }
        if let Some(d) = &door {
            while let Ok((mut s, _)) = d.accept() {
                let _ = s.set_nonblocking(false);
                let _ = s.set_read_timeout(Some(Duration::from_millis(300)));
                let mut b = [0u8; 256];
                let n = s.read(&mut b).unwrap_or(0);
                let text = String::from_utf8_lossy(&b[..n]).to_string();
                let w: Vec<&str> = text.split_whitespace().collect();
                // Anyone may look and turn the machine off. Changing it is for root
                let boss = unsafe {
                    let mut u: libc::ucred = std::mem::zeroed();
                    let mut l = std::mem::size_of::<libc::ucred>() as libc::socklen_t;
                    libc::getsockopt(s.as_raw_fd(), libc::SOL_SOCKET, libc::SO_PEERCRED, (&mut u as *mut libc::ucred).cast(), &mut l) == 0 && u.uid == 0
                };
                let answer = match w.as_slice() {
                    ["start" | "stop" | "restart" | "soft", ..] if !boss => "error only root may do this\n".into(),
                    ["status"] => jobs.values().map(|j| format!("{}\t{}\t{}\t{:.2}\n", j.s.name, match j.state { State::Waiting => "waiting", State::Starting => "starting", State::Running => "running", State::Done => "done", State::Failed => "failed", State::Stopped => "stopped" }, j.pid, j.since)).collect(),
                    [verb @ ("start" | "stop" | "restart"), name] => match jobs.get_mut(*name) {
                        None => format!("error there is no service called {name}\n"),
                        Some(j) => {
                            if *verb != "start" { j.state = State::Stopped; kill_group(name, false); std::thread::sleep(Duration::from_millis(250)); kill_group(name, true) }
                            if *verb != "stop" && matches!(j.state, State::Stopped | State::Failed | State::Done) { j.fails = 0; j.again = None; j.state = State::Waiting }
                            "ok\n".into()
                        }
                    },
                    ["poweroff"] => { WANTED.store(libc::SIGUSR2, Ordering::SeqCst); "ok\n".into() }
                    ["reboot"] => { WANTED.store(libc::SIGTERM, Ordering::SeqCst); "ok\n".into() }
                    ["soft"] => { WANTED.store(libc::SIGHUP, Ordering::SeqCst); "ok\n".into() }
                    _ => "error not understood\n".into(),
                };
                let _ = s.write_all(answer.as_bytes());
            }
        }
        let want = WANTED.swap(0, Ordering::SeqCst);
        if want != 0 { finish(want, &mut jobs) }
        let busy = jobs.values().any(|j| matches!(j.state, State::Waiting | State::Starting));
        std::thread::sleep(Duration::from_millis(if busy { 8 } else { 60 }));
    }
}

fn finish(want: i32, jobs: &mut BTreeMap<String, Job>) {
    say(match want { libc::SIGUSR2 => "turning off", libc::SIGHUP => "changing the system", _ => "restarting" });
    // The shared folders of VirtualBox go last. Whoever still writes into them would otherwise wait for an answer that never comes
    let gone = |ms: u64| { let t = Instant::now(); while t.elapsed() < Duration::from_millis(ms) { let mut st = 0; let p = unsafe { libc::waitpid(-1, &mut st, libc::WNOHANG) }; if p < 0 { return true } if p == 0 { std::thread::sleep(Duration::from_millis(10)) } } false };
    for j in jobs.values_mut() { j.state = State::Stopped; if j.s.name != "share" { kill_group(&j.s.name, false) } }
    gone(1500);
    for n in jobs.keys() { if n != "share" { kill_group(n, true) } }
    gone(300);
    if let Ok(t) = fs::read_to_string("/proc/mounts") { for l in t.lines() { let f: Vec<&str> = l.split(' ').collect(); if f.len() > 2 && (f[2] == "9p" || f[2] == "fuse" || f[2].starts_with("fuse.")) { unsafe { libc::umount2(c(&f[1].replace("\\040", " ")).as_ptr(), libc::MNT_DETACH); } } } }
    unsafe { libc::kill(-1, libc::SIGKILL); }
    // A program that hangs in the kernel cannot be waited for. Everything that matters lies on the disk of Vatra, and that is written out in any case
    if !gone(4000) { say("a program does not end. Going on without it") }
    if let Ok(d) = fs::File::open(DATA) { use std::os::fd::AsRawFd; unsafe { libc::syncfs(d.as_raw_fd()); } }
    if want == libc::SIGHUP {
        // No firmware and no kernel start: the same kernel begins again with another stack of packages
        let e = Command::new("/run/orbit/init").arg("again").exec();
        say(&format!("that did not work: {e}"));
    }
    for p in ["/home", DATA, MEDIA] { unmount(p) }
    unsafe { libc::sync(); libc::reboot(if want == libc::SIGUSR2 { libc::RB_POWER_OFF } else { libc::RB_AUTOBOOT }); }
}

fn main() {
    if std::process::id() != 1 { eprintln!("orbit-init is the first program of the system and is not started by hand."); std::process::exit(1) }
    let soft = std::env::args().nth(1).as_deref() == Some("again");
    if soft {
        // Leave the old root for the bare memory disk below, take the old stack apart, build the new one
        let _ = mount("orbit-between", "/run/orbit/between", "tmpfs", 0, "mode=0755");
        for d in ["proc", "sys", "dev", "run", "old"] { let _ = fs::create_dir_all(format!("/run/orbit/between/{d}")); }
        for d in ["proc", "sys", "dev", "run"] { let _ = mount(&format!("/{d}"), &format!("/run/orbit/between/{d}"), "", libc::MS_BIND | libc::MS_REC, ""); }
        unsafe {
            libc::chdir(c("/run/orbit/between").as_ptr());
            libc::mount(c(".").as_ptr(), c("/").as_ptr(), std::ptr::null(), libc::MS_MOVE, std::ptr::null());
            libc::chroot(c(".").as_ptr());
            libc::chdir(c("/").as_ptr());
        }
        unstack();
    } else {
        begin();
    }
    enter(soft);
    prepare();
    watch();
}
