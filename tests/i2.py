from vm import VM
import time,sys,os
S='/home/claude/shots/'
D=['-drive','file=/tmp/d.img,format=raw,if=virtio']
A=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso',*D,'-append','console=ttyS0 loglevel=4 orbit.serial']
v=VM(A,mem='3G'); print(v.until('›',60)); time.sleep(6)
print(v.shell('orb log | head -5; orb install vda; orb renew; ls -la /run/orbit/data/boot; orb add gimp 2>&1 | tail -3',400))
v.key('meta_l','ret'); time.sleep(3); v.type('gimp\n'); time.sleep(60); v.shot(S+'j1.png'); print(v.shell('free -m | head -2; orb log desktop | grep -viE "wayland.c|compose|libinput|XF86" | tail -5; sync')); v.stop()
v=VM(D,mem='3G'); time.sleep(50)
v.key('meta_l','ret'); time.sleep(4); v.type('orb history; orb list | tail -4; ls -la /usr/bin/gimp\n'); time.sleep(3); v.shot(S+'j2.png')
v.shell; v.key('meta_l','comma'); time.sleep(2); v.key('tab');v.key('tab');v.key('tab'); time.sleep(2); v.click(760,175); time.sleep(1); v.shot(S+'j3.png'); v.key('meta_l','t'); time.sleep(1.5); v.shot(S+'j4.png'); v.key('esc'); time.sleep(1); v.key('meta_l','t'); time.sleep(4)
v.type("sed -i '$a interface-size 150' ~/.config/orbit/settings\n"); time.sleep(4); v.shot(S+'j5.png'); v.key('meta_l','comma'); time.sleep(3); v.shot(S+'j6.png'); v.stop()
