# Windows and Settings: what opens must be visible and get the keyboard. Terminal checked with real key presses, the Editor as control
from g import *
import sys, numpy as np
from PIL import Image
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/aud.img','-device','ide-hd,drive=a,bus=h.0']; K=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk=/dev/sda2']
where=sys.argv[1]; F=sys.argv[2] if len(sys.argv)>2 else '/tmp/aud.img'; A[3]=A[3].replace('/tmp/aud.img',F); d=D() if where=='live' else D(extra=A+K,disk=False); d.key('esc'); time.sleep(1)
print(where, d.sh('. /etc/os-release; echo $PRETTY_NAME'))
def shut(): d.user('pkill -x foot; pkill -f "vatra edit"; pkill -f "vatra files"; true'); time.sleep(.8)
def tile(name):
    # the pins stand in this order: files, terminal, store, edit, ask
    return {'files':0,'terminal':1,'store':2,'edit':3,'ask':4}[name]
def bar(name): # finds the tiles by their colours, as a hand would
    d.shot('/tmp/b.png'); a=np.asarray(Image.open('/tmp/b.png').convert('RGB')).astype(int)[:40]; c={'files':(0xd9,0x8a,0x2b),'terminal':(0x17,0x34,0x3c),'edit':(0x3f,0x7d,0x5c),'store':(0xe8,0x58,0x2d)}[name]
    m=(abs(a-np.array(c)).sum(2)<14); ys,xs=np.nonzero(m); return int(np.median(xs)), int(np.median(ys))
def typed(cmd, f): d.user(f'rm -f {f}'); d.type(cmd+'\n'); time.sleep(1.4); return d.user(f'cat {f} 2>/dev/null')
d.user('vatra style use Vatra'); shut()
# 1 plain
d.click(*bar('terminal')); time.sleep(2.5); r=typed('uname -a > /tmp/r1; ls / >> /tmp/r1; echo status $? >> /tmp/r1','/tmp/r1'); check('terminal: uname, ls and status', 'Linux vatra' in r and 'home' in r and 'status 0' in r, r)
r=typed('false; echo status $? > /tmp/r2','/tmp/r2'); check('terminal: a failing command gives 1','status 1' in r, r); r=typed('echo "$0 $TERM $-" > /tmp/r3','/tmp/r3'); check('terminal: interactive bash', 'bash' in r and 'foot' in r and 'i' in r, r); shut()
# 2 a program opened from the bar while Settings is open
d.say('settings 1',1.5); d.click(*bar('terminal')); time.sleep(2.8); d.shot('/home/claude/shots/w9-a.png'); r=typed('uname -r > /tmp/r4','/tmp/r4'); check('Settings open, then Terminal from the bar: it gets the keys', '6.8' in r, r)
d.key('esc'); time.sleep(.5); shut()
d.say('settings 1',1.5); d.key('meta_l','ret'); time.sleep(2.8); r=typed('uname -r > /tmp/r5','/tmp/r5'); check('Settings open, then Super Enter: it gets the keys','6.8' in r, r); d.key('esc'); shut()
# 3 the same with the Editor
d.say('settings 1',1.5); d.click(*bar('edit')); time.sleep(2.8); d.type('hello'); time.sleep(.6); w=d.wins(); k=[k for k in w if 'edit' in k]; check('Settings open, then Editor: the text arrives', k and '•' in w[k[-1]]['title'], str(w)); d.key('esc'); shut(); d.key('esc'); time.sleep(.5)
# 4 a window that is already there: from the bar, and with a click into it
d.go('vatra terminal' if 0 else 'foot',2.5); d.say('settings 1',1.5); w=d.wins()['foot']; d.click(w['x']+w['w']-80,w['y']+w['h']-80); time.sleep(1); r=typed('uname -r > /tmp/r6','/tmp/r6'); check('Settings open, click into a window: it gets the keys','6.8' in r, r); d.key('ctrl','c'); time.sleep(.5)
d.go('vatra files',2.5); d.say('settings 1',1.5); d.click(*bar('terminal')); time.sleep(1.5); r=typed('uname -r > /tmp/r7','/tmp/r7'); check('Settings open, a running program from the bar: it gets the keys','6.8' in r, r); d.key('esc'); time.sleep(.5)
# 5 Settings can still be used while windows are there
d.say('settings 1',1.5); d.shot('/tmp/s1.png'); a=np.asarray(Image.open('/tmp/s1.png').convert('L')); d.key('tab'); time.sleep(1); d.shot('/tmp/s2.png'); b=np.asarray(Image.open('/tmp/s2.png').convert('L')); check('Settings itself still takes keys', (a!=b)[60:700,150:500].mean()>.02); d.key('esc'); time.sleep(.6)
# 6 the bar marks the window that has the keyboard
def under(name):
    x,y=bar(name); a=np.asarray(Image.open('/tmp/b.png').convert('RGB')).astype(int)[32:40,x-14:x+14]; return bool((abs(a-np.array((0xe8,0x58,0x2d))).sum(2)<20).sum()>6)
w=d.wins(); f=w['foot']; g=w['vatra-files']
for v,n,o_ in ((f,'terminal','files'),(g,'files','terminal'),(f,'terminal','files')): d.click(v['x']+v['w']-60,v['y']+v['h']-60); time.sleep(.8); check('the bar marks '+n, under(n) and not under(o_), f'{under(n)} {under(o_)}')
shut(); d.key('meta_l'); time.sleep(1.4); d.shot('/home/claude/shots/w9-b.png')
print(OK); d.stop()
