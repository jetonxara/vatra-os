from vm import VM
import time,sys,os
S='/home/claude/shots/'
D=['-drive','file=/tmp/d.img,format=raw,if=virtio']
v=VM(D,mem='3G'); time.sleep(45)
v.key('meta_l','ret'); time.sleep(1); v.key('meta_l','t'); time.sleep(4)
v.type("echo interface-size 150 >> .config/orbit/settings\n"); time.sleep(4); v.shot(S+'k1.png'); v.key('meta_l','comma'); time.sleep(3); v.shot(S+'k2.png'); v.key('esc'); time.sleep(1)
v.type("echo interface-size 100 >> .config/orbit/settings\n"); time.sleep(2); v.type('gimp 2> /dev/null\n'); time.sleep(110); v.shot(S+'k3.png'); v.stop()
# without using any disk, erase and install again
A=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso',*D]
v=VM([*A,'-append','console=ttyS0 loglevel=4 orbit.serial orbit.nodata'],mem='2G'); print(v.until('›',60)); time.sleep(5)
print(v.shell('orb log | sed -n 2p; echo yes | orb install vda --erase; echo; echo "erase vda" > /tmp/a; echo yes >> /tmp/a; orb install vda --erase < /tmp/a; blkid | grep vda; sync',200)); v.stop()
v=VM([*A,'-append','console=ttyS0 loglevel=4 orbit.serial'],mem='2G'); print(v.until('›',60)); time.sleep(4); print(v.shell('orb install vda --erase')); v.stop()
