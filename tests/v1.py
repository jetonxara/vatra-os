from g import *
subprocess.run('cp --sparse=always /tmp/his.img /tmp/h1.img',shell=True)
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/h1.img','-device','ide-hd,drive=a,bus=h.0']; U=['-drive','if=none,id=u,format=raw,snapshot=on,file=/tmp/upd2.img','-device','ide-hd,drive=u,bus=h.1']
K=lambda b:['-kernel',b+'/boot/orbit','-initrd',b+'/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk']
d=D(A+U+K('/tmp/u1'),mem='3G',disk=False); print(d.sh('sed -n 2p /etc/os-release')); d.user('mkdir -p ~/.config/orbit; printf "theme 1\\naccent 3f9b6c\\nbind Super+b foot\\n" >> ~/.config/orbit/settings; echo mine > ~/Documents/mine.txt'); print(d.sh('orb add htop 2>&1 | tail -1; printf "secret77\\n" | orbit-password --from-input; mkdir -p /tmp/u; mount -o ro /dev/sdb /tmp/u; orb system get /tmp/u 2>&1 | tail -5; sync; umount /tmp/u',200)); d.sh('sync'); d.stop()
# the disk itself brings the new kernel now, as it does on his machine
from vm import VM
v=VM(A,mem='3G',size=(1600,900)); time.sleep(50); v.shot(S+'V-lock.png'); v.type('secret77\n'); time.sleep(5); v.shot(S+'V-in.png'); v.key('meta_l','slash'); time.sleep(4); v.shot(S+'V-ask.png'); v.stop()
d=D(A+K('out/iso'),mem='3G',disk=False,size=(1600,900)); print(d.sh('sed -n 2p /etc/os-release; orb history; orb list | tail -6; cat /home/orbit/Documents/mine.txt; cat /home/orbit/.config/orbit/settings; htop --version; ask what is my ip')); d.stop(); d.pics=[S+x for x in('V-lock.png','V-in.png','V-ask.png')]; d.sheet('V.jpg',2,1000)
