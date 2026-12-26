"""A virtual machine that can be driven from a script: keys, mouse, pictures and a serial shell."""
import socket, json, subprocess, time, os
class VM:
    def __init__(s, args, mem='2G', size=(1280, 800), card=None):
        for f in ('/tmp/qmp', '/tmp/ser'): 
            if os.path.exists(f): os.unlink(f)
        s.size = size
        s.p = subprocess.Popen(['qemu-system-x86_64', '-m', mem, '-smp', '2', '-accel', 'tcg,thread=multi', '-cpu', 'max', '-display', 'none', *(['-vga', 'none', '-device', card] if card else ['-vga', 'none', '-device', f'virtio-vga,xres={size[0]},yres={size[1]}']), '-device', 'virtio-tablet-pci', '-device', 'virtio-keyboard-pci', '-nic', 'user,model=virtio-net-pci', '-qmp', 'unix:/tmp/qmp,server,nowait', '-serial', 'unix:/tmp/ser,server,nowait', *args], stdout=open('/tmp/qemu.log', 'w'), stderr=subprocess.STDOUT)
        for _ in range(50):
            try: s.q = socket.socket(socket.AF_UNIX); s.q.connect('/tmp/qmp'); break
            except OSError: time.sleep(.1)
        s.f = s.q.makefile('rw'); s.f.readline(); s.cmd('qmp_capabilities')
        s.s = socket.socket(socket.AF_UNIX); s.s.connect('/tmp/ser'); s.s.settimeout(.2); s.raw = b''; s.out = ''; s.t = time.time()
    def cmd(s, name, **a):
        s.f.write(json.dumps({'execute': name, 'arguments': a}) + '\n'); s.f.flush()
        while True:
            r = json.loads(s.f.readline())
            if 'event' not in r: return r
    def read(s, wait=0):
        end = time.time() + wait
        while True:
            try: d = s.s.recv(65536); s.raw += d; s.out = s.raw.decode(errors='replace')
            except (socket.timeout, OSError): d = ''
            if not d and time.time() >= end: return s.out
    def until(s, text, limit=120):
        end = time.time() + limit
        while time.time() < end:
            if text in s.read(.3): return True
        return False
    def shell(s, line, limit=60):
        s.read(); mark = f'end{int(time.time()*1000)}'; n = len(s.out); s.s.sendall(f"{line}; echo {mark[:3]}''{mark[3:]}\n".encode()); s.until(mark, limit); return s.out[n:].split('\n', 1)[-1].rsplit(mark, 1)[0].replace('\r', '')
    def shot(s, path):
        s.cmd('screendump', filename='/tmp/s.ppm'); time.sleep(.3)
        b = open('/tmp/s.ppm', 'rb').read(); h = b.split(b'\n', 3); w, y = map(int, h[1].split()); r = h[3]; st = (w * 3 + 3) // 4 * 4
        if len(r) == st * y != w * 3 * y: open('/tmp/s.ppm', 'wb').write(b'P6\n%d %d\n255\n' % (w, y) + b''.join(r[i * st:i * st + w * 3] for i in range(y))) # QEMU pads odd widths
        subprocess.run(['convert', '/tmp/s.ppm', path])
    def key(s, *keys, hold=60): s.cmd('send-key', keys=[{'type': 'qcode', 'data': k} for k in keys], **{'hold-time': hold}); time.sleep(.12)
    def type(s, text):
        names = {' ': 'spc', '-': 'minus', '.': 'dot', '/': 'slash', ',': 'comma', '=': 'equal', '\n': 'ret', '\t': 'tab', '`': 'grave_accent', ';': 'semicolon', "'": 'apostrophe', '[': 'bracket_left', ']': 'bracket_right'}; up = {'(': '9', ')': '0', '*': '8', '+': 'equal', '"': 'apostrophe', ':': 'semicolon', '_': 'minus', '>': 'dot', '|': 'backslash', '&': '7', '!': '1', '^': '6', '%': '5', '@': '2', '#': '3', '$': '4', '~': 'grave_accent', '?': 'slash', '<': 'comma'}
        for c in text:
            if c in up: s.key('shift', up[c])
            elif c.isupper(): s.key('shift', c.lower())
            else: s.key(names.get(c, c))
    def move(s, x, y): s.cmd('input-send-event', events=[{'type': 'abs', 'data': {'axis': 'x', 'value': int(x * 32767 / s.size[0])}}, {'type': 'abs', 'data': {'axis': 'y', 'value': int(y * 32767 / s.size[1])}}]); time.sleep(.15)
    def button(s, down, which='left'): s.cmd('input-send-event', events=[{'type': 'btn', 'data': {'down': down, 'button': which}}]); time.sleep(.12)
    def click(s, x, y): s.move(x, y); s.button(True); s.button(False)
    def stop(s): 
        try: s.cmd('quit')
        except Exception: pass
        s.p.wait(10)
