"""Helpers for looking at 0.7: start it, run programs, take pictures, make one sheet"""
import time, subprocess, sys
from vm import VM
S='/home/claude/shots/'
ENV='export HOME=/home/orbit USER=orbit XDG_RUNTIME_DIR=/run/user/1000 WAYLAND_DISPLAY=wayland-0 DISPLAY=:0; [ -e /run/user/1000/bus ] && export DBUS_SESSION_BUS_ADDRESS=unix:path=/run/user/1000/bus; cd; '
class D(VM):
    def __init__(s, extra=(), size=(1280,800), append='', mem='2G', disk=True, card=None):
        super().__init__([*(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-append','console=ttyS0 loglevel=4 orbit.serial '+append] if disk else []), *extra], mem=mem, size=size, card=card); s.pics=[]
        assert s.until('›', 90), s.out[-3000:]
        time.sleep(4)
        for _ in range(12): # Welcome opens a little later than the desktop. Without this it stays in the way of the tests
            time.sleep(1.2)
            if 'vatra-welcome' in s.wins(): time.sleep(.8); s.key('esc'); time.sleep(.8); break
    def sh(s, c, limit=60):
        import re; r=re.sub(r'\x1b\[[0-9;?]*[a-zA-Z]|\x1b\][^\x07\x1b]*(\x07|\x1b\\)','',s.shell(c, limit)); return r.strip()
    def user(s, c, limit=60):
        import base64; b=base64.b64encode((ENV+c).encode()).decode(); s.sh(f'echo {b} | base64 -d >/run/go.sh; chmod 755 /run/go.sh'); return s.sh('chroot --userspec=orbit:orbit --groups=$(id -G orbit | tr " " ,) / /bin/bash -l /run/go.sh', limit)
    def go(s, c, wait=2.5): s.user(f'({c}) >$XDG_RUNTIME_DIR/log 2>&1 & disown'); time.sleep(wait)
    def say(s, c, wait=.5): s.sh(f'echo {c} >/run/user/1000/orbit-say'); time.sleep(wait)
    def wins(s):
        s.say('windows'); r={}
        for l in s.sh('cat /run/user/1000/orbit-windows').splitlines():
            f=l.split('\t')
            if len(f)==9: r[f[1] if f[1] not in r else f[1]+'#'+f[0]]=dict(space=int(f[2]),x=int(f[3]),y=int(f[4]),w=int(f[5]),h=int(f[6]),is_=f[7].split(),title=f[8])
        return r
    def drag(s,x,y,x2,y2,n=6):
        s.move(x,y); s.button(True)
        for i in range(1,n+1): s.move(x+(x2-x)*i/n,y+(y2-y)*i/n)
        s.button(False); time.sleep(.6)
    def dbl(s,x,y): s.move(x,y); s.button(True); s.button(False); s.button(True); s.button(False); time.sleep(.6)
    def pic(s, n): s.shot(S+n+'.png'); s.pics.append(S+n+'.png')
    def sheet(s, out, cols=2, w=960): subprocess.run(['montage', *s.pics, '-tile', f'{cols}x', '-geometry', f'{w}x+4+4', S+out]); s.pics=[]
OK=[0,0]
def check(name, good, more=''): OK[0 if good else 1]+=1; print(('ok    ' if good else 'FAIL  ')+name, '' if good else more, flush=True)
