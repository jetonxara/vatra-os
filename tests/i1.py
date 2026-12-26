from vm import VM
import time,sys,os
S='/home/claude/shots/'
D=['-drive','file=/tmp/d.img,format=raw,if=virtio']
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso',*D,'-append','console=ttyS0 loglevel=4 orbit.serial'],mem='3G')
print(v.until('›',60)); time.sleep(6)
print(v.shell('echo hello > /home/orbit/note; orb add x11-apps 2>&1 | tail -1; orb disks; echo no | orb install vda; echo yes | orb install vda; orb disks; sfdisk -l /dev/vda; echo yes | orb install vda',300))
v.key('meta_l','ret'); time.sleep(4); v.type('xeyes & xcalc &\n'); time.sleep(14); v.shot(S+'g1.png'); print(v.shell('orb log desktop | grep -viE "wayland.c|compose|libinput" | tail; sync')); v.stop()
def boot(n,*a,wait=45):
    v=VM([*D,*a],mem='3G'); time.sleep(6); v.shot(S+n+'a.png'); time.sleep(wait); v.shot(S+n+'b.png'); return v
v=boot('h'); v.key('meta_l','ret'); time.sleep(4); v.type('cat note; orb list; orb log | head -20; orb disks\n'); time.sleep(4); v.shot(S+'h1c.png'); v.type('orb off\n'); 
t=time.time()
while v.p.poll() is None and time.time()-t<25: time.sleep(.3)
print('off by itself',v.p.poll() is not None, round(time.time()-t,1)); v.stop() if v.p.poll() is None else None
os.system('cp /usr/share/OVMF/OVMF_VARS_4M.fd /tmp/vars.fd')
v=boot('k','-drive','if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd','-drive','if=pflash,format=raw,file=/tmp/vars.fd',wait=60); v.stop()
