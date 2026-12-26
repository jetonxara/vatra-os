from g import *
from vm import VM
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-append','console=ttyS0 loglevel=4 orbit.serial quiet'])
for i in range(12): time.sleep(.45); v.shot(S+f'l{i}.png')
v.until('›',60); print(v.shell('dmesg | grep -iE "fb0|fbcon|Run /|vatra"; ls -la /dev/fb0; cat /sys/class/graphics/fb0/{bits_per_pixel,virtual_size,stride}')); v.stop()
