from vm import VM
import time
S='/home/claude/shots/'
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-append','console=ttyS0 loglevel=4 orbit.serial'])
print(v.until('›',60)); time.sleep(6); print(v.shell('orb add gtk')); v.s.sendall(b'orb use 2 --now\n'); time.sleep(15); v.read(1)
v.key('meta_l','ret'); time.sleep(3); v.type('gtk3-widget-factory\n'); time.sleep(8); v.click(1180,105); time.sleep(1); v.shot(S+'y1.png'); v.key('esc'); time.sleep(1)
v.key('meta_l','f'); time.sleep(3); v.click(505,300); time.sleep(2); v.shot(S+'y2.png'); v.stop()
