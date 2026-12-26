from vm import VM
import time,sys,os
S='/home/claude/shots/'
D=['-drive','file=/tmp/d.img,format=raw,if=virtio']
A=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso',*D,'-append','console=ttyS0 loglevel=4 orbit.serial']
# a disk that was installed under the old name, with a program, a file, settings and a password of its own
v=VM(['-m','3G',*D],mem='3G'); time.sleep(48); v.key('meta_l','ret'); time.sleep(4)
v.type('cat /etc/os-release; echo mine > keepme; echo accent 3b7dd8 >> .config/orbit/settings; sync\n'); time.sleep(3); v.shot(S+'r0.png'); v.type('sudo orbit-password\n'); time.sleep(1.5); v.type('orbit123\n'); time.sleep(1); v.type('orbit123\n'); time.sleep(2); v.type('sync; orb off\n'); time.sleep(12); v.stop() if v.p.poll() is None else None
v=VM(A,mem='3G'); print(v.until('›',60)); time.sleep(6)
print(v.shell('orb log | head -6; orb renew; orb add htop 2>&1 | tail -1; sync',200)); v.stop()
v=VM(D,mem='3G'); time.sleep(3); v.shot(S+'r1.png'); time.sleep(47); v.shot(S+'r2.png'); v.type('orbit123\n'); time.sleep(4); v.key('meta_l','ret'); time.sleep(4)
v.type('cat keepme /etc/os-release; uname -nr; orb history; htop --version; orb log | head -4\n'); time.sleep(4); v.shot(S+'r3.png'); v.key('meta_l','comma'); time.sleep(2); v.key('pgup'); time.sleep(3); v.shot(S+'r4.png'); v.stop()
