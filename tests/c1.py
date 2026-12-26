from vm import VM
import time,sys
S='/home/claude/shots/'
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-append','console=ttyS0 loglevel=4 orbit.serial'])
print(v.until('›',60)); time.sleep(8); v.shot(S+'c0.png')
print(v.shell('orb services; orb log desktop; ls -la /home/orbit/.config/orbit'))
v.key('meta_l','ret'); time.sleep(3); v.key('meta_l','ret'); time.sleep(3)
v.key('meta_l','comma'); time.sleep(3)
for i in range(8):
    v.shot(S+f'c{i+1}.png'); v.key('tab'); time.sleep(1.5)
print(v.shell('orb log desktop')); v.stop()
