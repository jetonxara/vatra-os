#!/usr/bin/env python3
"""Turns the sources and the chosen Ubuntu 24.04 programs into Vatra packages, a first generation and a bootable ISO."""
import os, re, shutil, subprocess as sp, sys, glob, time, hashlib
O = '/home/claude/orbit'; S = O + '/src'; B = O + '/out'; VER = '0.7'; UPDATE = 3  # 0.7 stays 0.7. Every build that goes out to people gets the next number here, and notes in update-notes.txt
CORE = S + '/core/target/x86_64-unknown-linux-gnu/release'
run = lambda *a, **k: sp.run(a, check=True, **k)
got = lambda *a: sp.run(a, capture_output=True, text=True).stdout
JUNK = re.compile(r'^/usr/share/(doc|man|info|locale|lintian|bug|menu|bash-completion|zsh|fish|apport|gcc|initramfs-tools|applications|pixmaps|metainfo|help|common-licenses/.*|consolefont.*)(/|$)|^/(etc/init\.d|etc/default|etc/cron|etc/systemd|etc/pam\.d|lib/systemd/system|var)(/|$)|/usr/lib/systemd/(system|user|network|catalog|system-generators|system-preset|system-sleep)(/|$)|\.a$|/include/|/pkgconfig/|/usr/lib/python3|/icons/(?!Adwaita)')
owner = {}          # path -> package that brings it
def put(pkg, src, dst=None, mode=None, ours=False):
    dst = dst or src
    # /bin, /sbin and /lib are doors into /usr, as on every current system
    dst = re.sub(r'^/(bin|sbin|lib|lib64)/', r'/usr/\1/', dst)
    if dst in owner and not ours: return
    to = f'{B}/tree/{pkg}{dst}'; os.makedirs(os.path.dirname(to), exist_ok=True)
    if os.path.islink(src): os.symlink(os.readlink(src), to)
    elif os.path.isfile(src): shutil.copy2(src, to); mode and os.chmod(to, mode)
    else: return
    owner[dst] = pkg
def debs(pkg, names, only=None, skip=None):
    for n in names.split():
        files = got('dpkg', '-L', n).split('\n')
        if len(files) < 2: sys.exit(f'{n} is not on the building machine')
        for f in files:
            if not f or JUNK.search(f) or (os.path.isdir(f) and not os.path.islink(f)): continue
            if only and not re.search(only, f) or skip and re.search(skip, f): continue
            put(pkg, f)
def text(pkg, dst, s, mode=0o644):
    to = f'{B}/tree/{pkg}{dst}'; os.makedirs(os.path.dirname(to), exist_ok=True); open(to, 'w').write(s); os.chmod(to, mode); owner[dst] = pkg
def link(pkg, dst, to): p = f'{B}/tree/{pkg}{dst}'; os.makedirs(os.path.dirname(p), exist_ok=True); os.symlink(to, p); owner[dst] = pkg
def libs(pkg):
    """Brings every library that the programs of this package need and that no earlier package has."""
    for root, _, files in os.walk(f'{B}/tree/{pkg}'):
        for f in files:
            p = os.path.join(root, f)
            if os.path.islink(p): continue
            with open(p, 'rb') as h: 
                if h.read(4) != b'\x7fELF': continue
            for m in re.finditer(r'(?:=> )?(/\S+) \(0x', sp.run(['ldd', p], capture_output=True, text=True, env={'PATH': '/usr/bin', 'LD_LIBRARY_PATH': '/usr/lib/x86_64-linux-gnu'}).stdout):
                if '/usr/local/' in m[1]: continue
                so = m[1]; real = os.path.realpath(so); d = os.path.dirname(re.sub(r'^/lib', '/usr/lib', so))
                put(pkg, real, os.path.join(os.path.dirname(re.sub(r'^/lib', '/usr/lib', real)), os.path.basename(real)))
                want = os.path.join(d, os.path.basename(so))
                if want not in owner and not want == real: link(pkg, want, os.path.relpath(real, d) if os.path.dirname(real) != d else os.path.basename(real))
                if 'not found' in m[0]: sys.exit(p + ' ' + m[0])

shutil.rmtree(B + '/tree', ignore_errors=True)
packages, extra = [], []
sources = {}
def licences(pkg):
    """The licence of every Ubuntu package that gave a file to this one, and which version it was"""
    top = f'{B}/tree/{pkg}'; files = [os.path.join(r, f)[len(top):] for r, _, fs in os.walk(top) for f in fs]; ask = files + [f[4:] for f in files if f.startswith('/usr/')]
    for i in range(0, len(ask), 500):
        for l in got('dpkg', '-S', *ask[i:i + 500]).split('\n'):
            n = l.split(': ')[0].split(',')[0].split(':')[0]
            if n and ' ' not in n and n not in sources:
                sources[n] = pkg; c = f'/usr/share/doc/{n}/copyright'
                if os.path.exists(c): put(pkg, os.path.realpath(c), f'/usr/share/orbit/licences/{n}')
def package(name, version=VER, optional=False): libs(name); licences(name); (extra if optional else packages).append((name, version))

run('cargo', 'build', '--release', cwd=S + '/core', stderr=sp.DEVNULL) # the start program and orb, always from the source beside this
if 'static' not in got('file', CORE + '/orb'): sys.exit('orb has to be static')
# ---- base: the shell, the usual tools and the C library
for d, t in (('bin', 'usr/bin'), ('sbin', 'usr/sbin'), ('lib', 'usr/lib'), ('lib64', 'usr/lib64')): link('base', '/' + d, t)
for d in 'proc sys dev run tmp home root var/lib var/cache var/log usr/local/bin mnt'.split(): os.makedirs(f'{B}/tree/base/{d}', exist_ok=True)
link('base', '/var/run', '/run'); link('base', '/var/tmp', '/tmp')
debs('base', 'bash coreutils grep sed findutils mawk gzip bzip2 xz-utils zstd tar less procps kmod iproute2 iputils-ping file libmagic1t64 libmagic-mgc ncurses-bin busybox-static squashfs-tools', skip=r'/usr/lib/file/magic$')
debs('base', 'util-linux mount fdisk e2fsprogs dosfstools', skip=r'/(cfdisk|debugfs|e2image|fsck\.vfat)$')
debs('base', 'ncurses-base'); debs('base', 'ncurses-term', only=r'/(tmux|screen|xterm|foot)[^/]*$')
debs('base', 'libc-bin', skip=r'/etc/'); link('base', '/usr/bin/awk', 'mawk'); link('base', '/usr/bin/pager', 'less')
for f in ('/lib64/ld-linux-x86-64.so.2',): put('base', os.path.realpath(f), '/usr/lib64/ld-linux-x86-64.so.2')
for l in 'libnss_dns.so.2 libnss_files.so.2 libresolv.so.2 libgcc_s.so.1'.split(): put('base', os.path.realpath('/usr/lib/x86_64-linux-gnu/' + l), '/usr/lib/x86_64-linux-gnu/' + l)
# all of the C library, also the parts none of our programs uses: the archive takes it for granted
for f in got('dpkg', '-L', 'libc6').split('\n'):
    if re.search(r'/lib[^/]*\.so(\.[0-9]+)*$', f) and os.path.isfile(f): put('base', os.path.realpath(f), f)
if not os.path.lexists(f'{B}/tree/base/usr/bin/sh'): link('base', '/usr/bin/sh', 'bash')
debs('base', 'curl micro gpgv'); put('base', '/usr/share/keyrings/ubuntu-archive-keyring.gpg'); put('core', S + '/files/vatra.gpg', '/usr/share/keyrings/vatra.gpg')
# Only the list that Mozilla publishes, never what the building machine trusts besides
text('base', '/etc/ssl/certs/ca-certificates.crt', ''.join(open(f).read().strip() + '\n' for f in sorted(glob.glob('/usr/share/ca-certificates/mozilla/*.crt'))))
for z in [f for a in 'Europe Africa America Asia Atlantic Australia Indian Pacific'.split() for f in glob.glob(f'/usr/share/zoneinfo/{a}/**', recursive=True) if os.path.isfile(f)] + ['/usr/share/zoneinfo/UTC']: put('base', os.path.realpath(z), z)
# the tables that turn old encodings into UTF-8. Browsers and editors ask for them; the ones of IBM mainframes stay out
for f in glob.glob('/usr/lib/x86_64-linux-gnu/gconv/*') + glob.glob('/usr/lib/x86_64-linux-gnu/gconv/gconv-modules.d/*'):
    n = os.path.basename(f)
    if os.path.isfile(f) and not n.startswith('EBCDIC') and (not n.startswith('IBM') or n[3:-3] in ('437', '850', '852', '855', '857', '862', '864', '866', '869', '874')): put('base', f, f)
for f in glob.glob('/usr/share/common-licenses/*'): put('base', os.path.realpath(f), '/usr/share/orbit/licences/common/' + os.path.basename(f))
package('base')

# ---- core: what makes it Vatra OS
for f in ('orbit-init', 'orb'): put('core', f'{CORE}/{f}', '/usr/bin/' + f)
link('core', '/usr/bin/init', 'orbit-init')
run('gcc', '-O2', '-Wall', '-static', '-o', B + '/sudo', S + '/files/sudo.c', '-lcrypt', stderr=sp.DEVNULL); put('core', B + '/sudo', '/usr/bin/sudo', 0o4755)
run('gcc', '-O2', '-static', '-Wall', '-Wno-misleading-indentation', '-o', B + '/window-size', S + '/files/vbox.c'); put('core', B + '/window-size', '/usr/lib/orbit/window-size', 0o755)
for n in ('orbit-check', 'orbit-login', 'orbit-password', 'orbit-light', 'orbit-mount', 'orbit-unmount'): link('core', '/usr/bin/' + n, 'sudo')
for d in ('etc', 'skel', 'services', 'lib', 'recipes'):
    for root, _, files in os.walk(f'{S}/files/{d}'):
        for f in files:
            p = os.path.join(root, f); rel = os.path.relpath(p, f'{S}/files/{d}')
            put('core', p, {'etc': '/etc/', 'skel': '/etc/skel/', 'services': '/usr/lib/orbit/services/', 'lib': '/usr/lib/orbit/', 'recipes': '/usr/lib/orbit/recipes/'}[d] + rel, ours=True)
run('gcc', '-O2', '-static', '-Wall', '-Wno-misleading-indentation', '-o', B + '/share', S + '/files/share.c', '-lpthread'); put('core', B + '/share', '/usr/lib/orbit/share', 0o755)
text('core', '/usr/bin/which', '#!/bin/sh\n# says where a command comes from\nr=0; for c; do command -v "$c" || r=1; done; exit $r\n', 0o755)
for f in ('xdg-open', 'xdg-mime', 'xdg-settings', 'man'): put('core', S + '/files/bin/' + f, '/usr/bin/' + f, 0o755)
link('core', '/etc/localtime', '/usr/share/zoneinfo/Europe/Tirane'); link('core', '/etc/resolv.conf', '/run/resolv.conf'); link('core', '/etc/mtab', '/proc/self/mounts')
text('core', '/etc/orbit/keyboard', 'us\n'); text('core', '/etc/ld.so.conf', '/usr/lib/x86_64-linux-gnu\n/usr/lib\n')
# the firewall, the box and the private folder
debs('core', 'iptables', only=r'/(xtables-legacy-multi|ip6?tables-legacy(-restore|-save)?|lib(xt|ipt|ip6t)_(standard|conntrack|tcp|udp|icmp|icmp6|REJECT)\.so)$'); debs('core', 'bubblewrap gocryptfs', only=r'/bin/(bwrap|gocryptfs)$'); put('core', '/usr/bin/fusermount3', '/usr/bin/fusermount3', 0o4755); link('core', '/usr/bin/fusermount', 'fusermount3'); link('core', '/usr/bin/box', '../lib/orbit/box')
text('core', '/etc/os-release', open(S + '/files/etc/os-release').read().replace('UPDATE', str(UPDATE)))
package('core', f'{VER}.{UPDATE}')

# ---- hardware
debs('hardware', 'udev', skip=r'systemd-hwdb|/etc/udev/udev.conf|\.hwdb$'); debs('hardware', 'libinput-bin xkb-data libinput10 seatd')
if os.path.exists('/usr/lib/udev/hwdb.bin'): put('hardware', '/usr/lib/udev/hwdb.bin')
elif os.path.exists('/etc/udev/hwdb.bin'): put('hardware', '/etc/udev/hwdb.bin', '/usr/lib/udev/hwdb.bin')
package('hardware')

# ---- desktop
for d in ('desk', 'apps'): run('make', '-s', '-C', S + '/' + d, stdout=sp.DEVNULL)
put('desktop', S + '/desk/orbit-desk', '/usr/bin/orbit-desk'); put('desktop', S + '/apps/vatra', '/usr/bin/vatra'); link('desktop', '/usr/bin/ask', 'vatra'); [put('desktop', f, '/usr/share/applications/' + os.path.basename(f)) for f in glob.glob(S + '/files/bin/*.desktop')]; [put('desktop', S + '/files/ask/' + f, '/usr/share/orbit/ask/' + f) for f in ('handbook', 'commands', 'signs')]; put('desktop', S + '/files/tone.wav', '/usr/share/orbit/tone.wav')
for f in glob.glob(O + '/brand/*.svg'): put('desktop', f, '/usr/share/orbit/brand/' + os.path.basename(f))
for f in glob.glob(S + '/files/walls/*'): put('desktop', f, '/usr/share/orbit/walls/' + os.path.basename(f))
for f in glob.glob(S + '/files/walls/.small/*'): put('desktop', f, '/usr/share/orbit/walls/.small/' + os.path.basename(f))
for f in glob.glob(S + '/files/apps/*'): put('desktop', f, '/usr/share/orbit/apps/' + os.path.basename(f))
for f in glob.glob(S + '/files/fonts/*'): put('desktop', f, '/usr/share/fonts/orbit/' + os.path.basename(f))
for f in glob.glob('/usr/share/fonts/truetype/jetbrains-mono/JetBrainsMono-*.ttf'):
    if re.search(r'-(Regular|Bold|Italic|BoldItalic)\.ttf', f): put('desktop', f)
debs('desktop', 'libx11-data', only=r'/locale/(en_US.UTF-8/|compose.dir|locale.dir|locale.alias|C/)'); debs('desktop', 'fontconfig fontconfig-config fonts-noto-color-emoji'); put('desktop', S + '/files/fonts.conf', '/etc/fonts/local.conf'); debs('desktop', 'foot grim wl-clipboard dbus-bin dbus-daemon dbus-session-bus-common', skip='/etc/dbus|sysusers|tmpfiles'); 
for f in glob.glob('/usr/share/icons/Adwaita/cursors/*') + ['/usr/share/icons/Adwaita/index.theme']: put('desktop', f)
package('desktop')

# ---- the rest
put('fillo', S + '/fillo/fillo', '/usr/bin/fillo', 0o755); put('fillo', '/usr/bin/qjs'); package('fillo', '1.0')
version = lambda d: re.sub(r'[-+~].*|^\d+:', '', got('dpkg-query', '-W', '-f=${Version}', d))
debs('tools', 'btop nnn nano zip unzip wget openssh-client usbutils rsync diffutils fzf ripgrep tmux jq tree'); package('tools')
# ---- mind: the engine for the language model of the assistant. The model itself is fetched only when somebody wants it
for f in ('start', 'mind-fast', 'mind-slow'): put('mind', O + '/mind/' + f, '/usr/lib/orbit/mind/' + f, 0o755)
put('mind', O + '/mind/LICENCE', '/usr/share/orbit/licences/llama.cpp'); package('mind', '1.0')
# ---- sound
debs('sound', 'pulseaudio pulseaudio-utils libasound2-data alsa-ucm-conf', skip=r'/etc/(xdg|X11|dbus)|x11|padsp|/share/zsh'); package('sound')
# ---- gtk: what programs with windows need. Firefox stands on it
JUNK_ = JUNK; JUNK = re.compile(JUNK.pattern.replace('|applications|', '|'))
debs('gtk', 'libgtk-3-0t64 libgtk-3-common libgtk-3-bin libgdk-pixbuf-2.0-0 librsvg2-common libglib2.0-0t64 libasound2t64 libasound2-data libdbus-1-3 dbus-bin dbus-daemon dbus-session-bus-common libpci3 gsettings-desktop-schemas shared-mime-info hicolor-icon-theme libxt6t64 libx11-xcb1 libxcursor1 libxcomposite1 libxdamage1 libxrandr2 libxi6 fonts-dejavu-core fonts-liberation', skip=r'/etc/dbus|sysusers|tmpfiles')
debs('gtk', 'adwaita-icon-theme', only=r'symbolic|index\.theme', skip=r'/cursors/')
JUNK = JUNK_
put('gtk', '/usr/lib/x86_64-linux-gnu/gdk-pixbuf-2.0/2.10.0/loaders.cache')
for f in ('/usr/share/glib-2.0/schemas/gschemas.compiled', '/usr/share/mime/mime.cache', '/usr/share/mime/magic', '/usr/share/mime/globs2', '/usr/share/mime/subclasses', '/usr/share/mime/aliases', '/usr/share/mime/icons', '/usr/share/mime/generic-icons', '/usr/share/mime/types'): put('gtk', f)
for f in glob.glob('/usr/lib/x86_64-linux-gnu/gtk-3.0/3.0.0/immodules.cache'): put('gtk', f)
put('gtk', '/usr/share/icons/hicolor/index.theme'); put('gtk', '/usr/bin/gtk3-widget-factory') if os.environ.get('ORBIT_TEST') else None
text('gtk', '/etc/gtk-3.0/settings.ini', '[Settings]\ngtk-theme-name=Adwaita\ngtk-icon-theme-name=Adwaita\ngtk-font-name=Familjen Grotesk 11\ngtk-decoration-layout=:\n')
package('gtk', '3.24', True)
# ---- x11: programs that were written for the older kind of desktop
debs('x11', 'xwayland x11-xkb-utils x11-common libgl1 libglx0 libglvnd0 libopengl0 libegl1', skip=r'/etc/X11/(Xsession|Xreset)'); package('x11', version('xwayland'), True)
debs('git', 'git', skip=r'gitweb|/usr/share/git-core/contrib|perl'); package('git', version('git'), True)
debs('python', 'python3.12-minimal libpython3.12-minimal'); 
for f in got('dpkg', '-L', 'libpython3.12-stdlib', 'libpython3.12-minimal').split('\n'):
    if f.startswith('/usr/lib/python3.12/') and not re.search(r'/(test|idlelib|tkinter|lib2to3|ensurepip)/', f) and os.path.isfile(f): put('python', f)
link('python', '/usr/bin/python3', 'python3.12'); package('python', version('python3.12-minimal'), True)

# Which Ubuntu packages are completely inside Vatra OS. A program from the archive does not have to bring those again
os.makedirs(B + '/parts', exist_ok=True); [os.unlink(f) for f in glob.glob(B + '/parts/*')]
said = {}
for l in got('dpkg-query', '-W', '-f=${Package}\t${Version}\n').split('\n'):
    if '\t' in l: said[l.split('\t')[0]] = l.split('\t')[1]
who = {}
for f in glob.glob('/var/lib/dpkg/info/*.list'):
    n = os.path.basename(f)[:-5].split(':')[0]
    libs_ = [re.sub(r'^/(bin|sbin|lib|lib64)/', r'/usr/\1/', x) for x in open(f).read().split('\n') if re.search(r'\.so(\.[0-9.]+)?$|/s?bin/', x)]
    if libs_ and all(x in owner for x in libs_): who.setdefault(owner[libs_[0]], []).append(n)
for n in 'gsettings-desktop-schemas adwaita-icon-theme hicolor-icon-theme shared-mime-info fonts-dejavu-core fonts-liberation libgtk-3-common libglib2.0-data dbus-session-bus-common libasound2-data'.split(): who['gtk'].append(n)
for n in 'xkb-data fontconfig-config libinput-bin'.split(): who['desktop'].append(n)
for n in 'ncurses-base libmagic-mgc libpython3-stdlib'.split(): who['base'].append(n)
for n in 'python3 python3-minimal libpython3.12-minimal libpython3.12-stdlib python3.12-minimal python3.12'.split(): who['python'].append(n)
for p, l in who.items(): open(f'{B}/parts/{p}', 'w').write(''.join(f'deb {n} {said.get(n, 0)}\n' for n in sorted(set(l))))

# The library list and the font list belong to the whole system, so they are made from all required packages together
all_ = B + '/all'; shutil.rmtree(all_, ignore_errors=True); os.makedirs(all_)
for n, _ in packages: run('cp', '-a', f'{B}/tree/{n}/.', all_)
run('ldconfig', '-r', all_, '-f', '/etc/ld.so.conf'); shutil.copy(all_ + '/etc/ld.so.cache', B + '/tree/core/etc/ld.so.cache')
# The font list notes the date of each font folder. A package that adds fonts carries another date, so that programs look again
def fontdates(top, when):
    for r, ds, fs in os.walk(top + '/usr/share/fonts'): os.utime(r, (when, when))
fontdates(all_, 1)
run('/usr/sbin/chroot', all_, '/usr/bin/fc-cache', '-s', env={'PATH': '/usr/bin'}); 
if os.path.isdir(all_ + '/var/cache/fontconfig'): shutil.copytree(all_ + '/var/cache/fontconfig', B + '/tree/desktop/var/cache/fontconfig', dirs_exist_ok=True)

store = B + '/iso/orbit/store'; shutil.rmtree(B + '/iso', ignore_errors=True); os.makedirs(store); os.makedirs(B + '/iso/orbit/generations')
def pack(name, ver):
    if name != 'x': 
        for r, ds, fs in os.walk(f'{B}/tree/{name}'):
            for x in fs: # only two programs of Vatra may act with all rights. The archive gives them to more, which are not needed here
                q = os.path.join(r, x)
                if not os.path.islink(q) and os.stat(q).st_mode & 0o6000 and q.rsplit('/', 1)[1] not in ('sudo', 'fusermount3'): os.chmod(q, os.stat(q).st_mode & 0o777)
            for x in ds + fs: os.utime(os.path.join(r, x), (0, 0), follow_symlinks=False)
        os.utime(f'{B}/tree/{name}', (0, 0))
        fontdates(f'{B}/tree/{name}', 1 + [n for n, _ in packages + extra].index(name) if name != 'desktop' else 1)
    l = sp.run([CORE + '/orb', 'pack', f'{B}/tree/{name}', name, ver], cwd=store, capture_output=True, text=True, env={**os.environ, 'ORB_DATES': 'keep'})
    if l.returncode: sys.exit(l.stderr)
    print(f'{name:10}{ver:10}{int(l.stdout.split()[-1]) / 1048576:7.1f} MB'); return l.stdout
main = [pack(*p) for p in packages]; more = [pack(*p) for p in extra]
head = lambda n, r: f'generation {n}\ncreated {int(time.time())}\nreason {r}\n'
open(B + '/iso/orbit/generations/1', 'w').write(head(1, 'as delivered') + ''.join(main))
index = main + more
open(B + '/iso/orbit/index', 'w').write(head(1, 'everything on this medium') + ''.join(main + more))

shutil.copytree(B + '/parts', B + '/iso/orbit/parts')

# ---- the first memory disk: the init and a rescue shell, nothing else
r = B + '/first'; shutil.rmtree(r, ignore_errors=True)
for d in 'bin dev proc sys run'.split(): os.makedirs(f'{r}/{d}')
shutil.copy(CORE + '/orbit-init', r + '/init'); shutil.copy('/usr/bin/busybox', r + '/bin/busybox')
os.mknod(r + '/dev/console', 0o600 | 0o020000, os.makedev(5, 1))
os.makedirs(B + '/iso/boot/grub')
sp.run(f'cd {r} && find . | cpio -o -H newc --quiet | zstd -19 -q > {B}/iso/boot/first', shell=True, check=True)
run('grub-mkfont', '-s', '20', '-o', B + '/iso/boot/grub/orbit.pf2', '/usr/share/fonts/truetype/jetbrains-mono/JetBrainsMono-Regular.ttf')
V = B + '/iso/boot/grub/vatra'; os.makedirs(V)
run('python3', O + '/brand/boot.py', V); run('grub-mkfont', '-s', '20', '-o', V + '/text.pf2', S + '/files/fonts/FamiljenGrotesk-Latin.ttf', stderr=sp.DEVNULL)
K = O + '/kernel/linux-source-6.8.0/arch/x86/boot/bzImage'
if not os.path.exists(K): sys.exit('packages are ready, the kernel is not')
shutil.copy(K, B + '/iso/boot/orbit')
base = 'libahci.ignore_sss=1 quiet loglevel=3 vt.global_cursor_default=0 vt.default_red=13,240,127,242,116,201,111,223,84,255,163,255,155,223,152,255 vt.default_grn=34,113,209,178,184,162,208,235,115,143,230,205,210,192,230,255 vt.default_blu=40,74,166,92,220,224,203,231,122,107,195,133,239,240,225,255'
open(B + '/iso/boot/grub/grub.cfg', 'w').write(f'''set timeout=4

set default=0
set gfxmode=1280x800x32,1280x720x32,1024x768x32,auto
insmod all_video
insmod gfxterm
loadfont /boot/grub/orbit.pf2
terminal_output gfxterm
insmod gfxmenu
insmod png
loadfont /boot/grub/vatra/text.pf2
set theme=/boot/grub/vatra/theme.txt
export theme
set gfxpayload=keep
set menu_color_normal=light-gray/black
set menu_color_highlight=black/light-gray
set color_normal=light-gray/black
set color_highlight=black/light-gray
menuentry "Vatra OS" {{ linux /boot/orbit {base}
 initrd /boot/first }}
menuentry "Vatra OS, as delivered (generation 1)" {{ linux /boot/orbit {base} orbit.generation=1
 initrd /boot/first }}
menuentry "Vatra OS, safe graphics (if the screen stays black)" {{ linux /boot/orbit {base} nomodeset
 initrd /boot/first }}
menuentry "Vatra OS, without using any disk" {{ linux /boot/orbit {base} orbit.nodata
 initrd /boot/first }}
menuentry "Vatra OS, with all messages" {{ linux /boot/orbit loglevel=7
 initrd /boot/first }}
''')
# ---- the same for an installed Vatra OS
D = B + '/iso/boot/disk'; os.makedirs(D)
G = lambda q: f'''set timeout=1
set default=0
set gfxmode=1280x800x32,1280x720x32,1024x768x32,auto
insmod all_video
insmod gfxterm
loadfont /boot/grub/orbit.pf2
terminal_output gfxterm
insmod gfxmenu
insmod png
loadfont /boot/grub/vatra/text.pf2
set theme=/boot/grub/vatra/theme.txt
export theme
set gfxpayload=keep
set menu_color_normal=light-gray/black
set menu_color_highlight=black/light-gray
set color_normal=light-gray/black
set color_highlight=black/light-gray
''' + ''.join(f'if [ -f {k} ]; then menuentry "{t}" {{ linux {k} {base if o != "all" else "loglevel=7"} orbit.disk {o if o != "all" else ""}\n initrd {i}\n}}\nfi\n' for t, k, i, o in (('Vatra OS', '/boot/orbit', '/boot/first', ''), ('Vatra OS, as installed (generation 1)', '/boot/orbit', '/boot/first', 'orbit.generation=1'), ('Vatra OS, safe graphics', '/boot/orbit', '/boot/first', 'nomodeset'), ('Vatra OS, the kernel before the last renewal', '/boot/orbit.old', '/boot/first.old', ''), ('Vatra OS, with all messages', '/boot/orbit', '/boot/first', 'all')))
open(D + '/grub.cfg', 'w').write(G(0)); run('grub-script-check', D + '/grub.cfg'); run('grub-script-check', B + '/iso/boot/grub/grub.cfg')
open(B + '/early.cfg', 'w').write('search --no-floppy --label ORBIT-DATA --set=root\nset prefix=($root)/boot/grub\nconfigfile ($root)/boot/grub/grub.cfg\n')
mods = 'part_gpt part_msdos ext2 fat search search_label normal configfile linux gfxterm gfxmenu png all_video font echo test ls minicmd reboot halt'.split()
run('grub-mkimage', '-O', 'i386-pc', '-c', B + '/early.cfg', '-p', '/boot/grub', '-o', D + '/core.img', *mods, 'biosdisk', 'vbe', 'vga')
run('grub-mkimage', '-O', 'x86_64-efi', '-c', B + '/early.cfg', '-p', '/boot/grub', '-o', D + '/BOOTX64.EFI', *mods, 'efi_gop', 'efi_uga')
shutil.copy('/usr/lib/grub/i386-pc/boot.img', D + '/boot.img')
run('grub-mkrescue', '-o', B + '/vatra-os-0.7.iso', B + '/iso', '--', '-volid', 'ORBIT', stderr=sp.DEVNULL)
# ---- the same as an update for those who have it already: a signed list, the packages, and what starts the machine
U = B + '/update'; shutil.rmtree(U, ignore_errors=True); os.makedirs(U)
for f in os.listdir(B + '/iso/orbit/store'): os.link(B + '/iso/orbit/store/' + f, U + '/' + f)
shutil.rmtree(B + '/bt', ignore_errors=True); shutil.copytree(B + '/iso/boot', B + '/bt/boot'); shutil.copytree(B + '/parts', B + '/bt/parts')
run('sh', '-c', f"cd {B}/bt && tar --sort=name --mtime=@0 --owner=0 --group=0 --numeric-owner -c boot parts | xz -9 -T1 > {U}/boot.tar.xz")
bt = open(U + '/boot.tar.xz', 'rb').read()
t = f'vatra-update {UPDATE}\n' + ''.join('note ' + l for l in open(O + '/update-notes.txt')) + f'boot {hashlib.sha256(bt).hexdigest()} {len(bt)}\n' + ''.join(f'first {n}\n' for n, _ in packages) + ''.join(index)
open(B + '/list', 'w').write(t); run('gpg', '--batch', '--yes', '--homedir', os.environ.get('VATRA_KEY', '/home/claude/vatra-key'), '--clearsign', '-o', U + '/vatra-update', B + '/list')
print('ISO', os.path.getsize(B + '/vatra-os-0.7.iso') // 1048576, 'MB')
