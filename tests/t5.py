from vmb import VM
import time
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-append','console=ttyS0 loglevel=4 orbit.serial'])
print(v.until('›',70)); print(v.shell('sleep 6; orb services; dmesg | grep -iE "vmwgfx|vmw" | head -5; tail -5 /run/orbit/log/desktop; cat /sys/class/drm/card0*/modes | head -4')); v.key('meta_l'); time.sleep(1.5); v.shot('/home/claude/shots/vb.png'); v.stop()
