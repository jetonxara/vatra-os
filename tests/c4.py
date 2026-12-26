from vm import VM
import time,sys
S='/home/claude/shots/'
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-drive','file=/tmp/data.img,format=raw,if=virtio','-append','console=ttyS0 loglevel=4 orbit.serial'],mem='3G')
print(v.until('›',60)); time.sleep(12); v.shot(S+'e9.png')
print(v.shell('orb log; orb services; orb log desktop | tail -20; time (echo orbit123 | orbit-check); echo $?; time orbit-check any; echo $?'))
v.type('orbit123\n'); time.sleep(8); v.shot(S+'e8.png'); v.stop()
