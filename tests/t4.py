from vm import VM
import time,sys,os
S='/home/claude/shots/'
os.system('rm -f /tmp/e.img /tmp/part.img; truncate -s 600M /tmp/e.img; truncate -s 300M /tmp/part.img; mkfs.ext4 -q -L OTHER /tmp/part.img')
D=['-drive','file=/tmp/e.img,format=raw,if=virtio','-drive','file=/tmp/part.img,format=raw,if=virtio']
A=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-append','console=ttyS0 loglevel=4 orbit.serial']+D
v=VM(A);print(v.until('›',60))
print(v.shell('orb disks; orb keep vdb </dev/null; echo no | orb keep vda; echo yes | orb keep vda; orb disks')); 
v.shell('su() { :; }; busybox su orbit -c "orb stop desktop; id -u; sudo id -u" ') and None
print(v.shell('busybox setpriv 2>/dev/null; busybox su orbit -s /bin/bash -c "orb stop seat; id -u; sudo id -u"')); print(v.shell('orb off',5)); time.sleep(4)
print('turned off by itself:',v.p.poll() is not None)
if v.p.poll() is None: v.stop()
v=VM(A);print(v.until('›',60)); time.sleep(5); print(v.shell('orb log | head -3; df -h /home | tail -1'))
v.key('meta_l'); time.sleep(.8); v.type('monit\n'); time.sleep(4); v.key('meta_l'); time.sleep(.8); v.type('fillo\n'); time.sleep(3); v.type('emri = "Tirana"\npersho i ne rangu(3)'[:16]); v.type('per i ne rangu(1, 5): printo(i, i ** 2)\n'); time.sleep(1.5)
v.key('meta_l','ret'); time.sleep(2.5); v.type('orb services\n'); time.sleep(1.5); v.shot(S+'h1.png')
v.key('meta_l'); time.sleep(.8); v.type('files\n'); time.sleep(3); v.shot(S+'h2.png'); v.stop()
