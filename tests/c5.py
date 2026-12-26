from vm import VM
import time,sys
S='/home/claude/shots/'
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-drive','file=/tmp/data.img,format=raw,if=virtio','-append','console=ttyS0 loglevel=4 orbit.serial'],mem='3G')
print(v.until('›',60)); time.sleep(12)
v.type('orbit123\n'); time.sleep(5); print(v.shell('orb services | grep desktop; ps aux | grep -E "orbit-(desk|check)"; dmesg | tail -3; P=$(pidof orbit-desk); cat /proc/$P/wchan; grep -E "State|SigPnd|SigBlk" /proc/$P/status; cat /proc/$P/stack')); v.stop()
