# Opens the terminal many times by clicking its tile and looks if a prompt is drawn
from g import *
import sys, numpy as np
from PIL import Image
where=sys.argv[1]
if where=='live': d=D()
else:
    A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/aud.img','-device','ide-hd,drive=a,bus=h.0']; K=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk=/dev/sda2']
    d=D(extra=A+K,disk=False)
print(d.sh('cat /run/orbit/generation; grep -h . /etc/os-release | head -4; mount | head -5')); d.key('esc'); time.sleep(1)
def bright(v):
    d.shot('/tmp/t.png'); a=np.asarray(Image.open('/tmp/t.png').convert('L')).astype(int); y=v['y']+int(50); return int((a[y:v['y']+v['h']-6, v['x']+8:v['x']+v['w']-8]>120).sum())
bad=0; n=0
for style in ('Vatra','Dock','Centred','Island'):
    d.user('vatra style use '+style); time.sleep(1.2)
    for i in range(6):
        d.key('meta_l','ret') if i%2 else d.user('true') ; 
        if not i%2: d.go('true',.1); d.say('launch foot',.1) if False else d.key('meta_l','ret')
        for _ in range(40):
            w=d.wins(); k=[k for k in w if k.startswith('foot')]
            if k: break
            time.sleep(.25)
        if not k: print('no window',style,i); continue
        time.sleep(2.2); b=bright(w[k[-1]]); n+=1
        if b<40: bad+=1; d.shot(f'/home/claude/shots/blank{bad}.png'); print('BLANK',style,i,b, d.sh('ps -ef | grep -c "[f]oot"; ps -ef | grep "[b]ash"'))
        d.key('meta_l','q'); time.sleep(.6); d.user('pkill -x foot'); time.sleep(.3)
print(where,'opened',n,'blank',bad); d.stop()
