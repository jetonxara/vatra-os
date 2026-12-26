from g import *
from vm import VM
import os
def gone(p,n=40):
    t=time.time()
    while p.poll() is None and time.time()-t<n: time.sleep(.3)
    return p.poll() is not None
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/new.img','-device','ide-hd,drive=a,bus=h.0']; K=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk']
d=D(A+K,mem='3G',disk=False); d.go('vatra store history',3); d.click(1196,298); time.sleep(1.2); d.pic('zz'); d.click(828,473); 
time.sleep(25); r=d.sh('sed -n 2p /etc/os-release; orb history'); print(r); check('timeline jump to 0.6', '0.6' in r.split('\n')[0]); d.pic('zz2'); d.sh('orb use 2 --now',5); time.sleep(20); r=d.sh('sed -n 2p /etc/os-release'); check('and forward to 0.7','0.7' in r,r)
d.go('foot',2); d.key('meta_l','esc'); time.sleep(1); d.key('right'); d.key('right'); d.key('right'); d.pic('zz3'); d.key('ret'); t=time.time(); check('turn off from the menu', gone(d.p), ''); print(round(time.time()-t,1),'s')
os.system('cp /usr/share/OVMF/OVMF_VARS_4M.fd /tmp/vars.fd'); U=['-drive','if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd','-drive','if=pflash,format=raw,file=/tmp/vars.fd']
v=VM(A+U,mem='3G'); time.sleep(14); v.shot(S+'zu0.png'); time.sleep(28); v.shot(S+'zu1.png'); v.stop()
os.system('cp /usr/share/OVMF/OVMF_VARS_4M.fd /tmp/vars.fd'); v=VM(U+['-cdrom','out/vatra-os-0.7.iso'],mem='3G',card='VGA'); time.sleep(8); 
v.shot(S+'zu2.png'); time.sleep(35); v.shot(S+'zu3.png'); v.stop()
v=VM(['-cdrom','out/vatra-os-0.7.iso','-boot','d'],mem='2G',card='VGA'); time.sleep(2.2); v.key('down'); v.key('down'); time.sleep(.3); v.shot(S+'zs0.png'); v.key('ret'); time.sleep(28); v.shot(S+'zs1.png'); v.stop()
d.pics=[S+x+'.png' for x in ('zz','zz2','zz3','zu0','zu1','zu2','zu3','zs0','zs1')]; d.sheet('a.jpg',3,640)
