from g import *
import os, shutil, glob
W='/tmp/upsrc'; shutil.rmtree(W,ignore_errors=True); [shutil.copytree('/tmp/u2',W+'/'+n) for n in ('good','forged','broken')]
p=W+'/forged/vatra-update'; s=open(p).read().replace('vatra-update 2','vatra-update 9'); open(p,'w').write(s)
f=glob.glob(W+'/broken/core-*')[0]; b=bytearray(open(f,'rb').read()); b[5000]^=1; open(f,'wb').write(b)
subprocess.run(['truncate','-s','1G','/tmp/upd.img']); subprocess.run(['mkfs.ext4','-q','-F','-L','UPD','-d',W,'/tmp/upd.img'],check=True)
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/up.img','-device','ide-hd,drive=a,bus=h.0','-drive','if=none,id=b,format=raw,file=/tmp/upd.img','-device','ide-hd,drive=b,bus=h.1']
K=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk']
d=D(A,mem='3G'); print(d.sh('echo yes | orb renew | tail -1; sync',100)); d.stop()
d=D(A+K,mem='3G',disk=False); print(d.sh('grep PRETTY /etc/os-release; orb history; orb system; mkdir -p /mnt/u; mount -o ro /dev/sdb /mnt/u; ls /mnt/u'))
r=d.sh('orb system get /mnt/u/forged; orb history | wc -l',60); print(r); check('forged update refused','signature' in r)
r=d.sh('orb system get /mnt/u/broken 2>&1 | tr "\\r" "\\n" | tail -2; orb history | wc -l',60); print(r); check('damaged update refused','fingerprint' in r)
d.go('vatra store updates',8); d.pic('up-a'); r=d.sh('orb system get /mnt/u/good 2>&1 | tr "\\r" "\\n" | tail -3; orb history; sync',100); print(r); d.go('pkill -f "vatra store"; vatra store updates',9); d.pic('up-b'); d.stop()
from vm import VM
v=VM(A[:6],mem='3G'); time.sleep(30); v.shot(S+'up-c.png'); v.stop(); d.pics.append(S+'up-c.png')
d=(lambda o: (setattr(o,'pics',d.pics),o)[1])(D(A+K,mem='3G',disk=False)); r=d.sh('grep PRETTY /etc/os-release; orb history; htop --version; cat /home/orbit/Documents/a.txt /home/orbit/.config/orbit/settings; orb system get /mnt/u/good; mkdir -p /mnt/u; mount -o ro /dev/sdb /mnt/u; orb system get /mnt/u/good; ls -la /run/orbit/data/boot | head'); print(r); check('update 2 runs, files and htop stay','update 2' in r and 'htop 3' in r and 'hello' in r and 'theme 1' in r)
d.sh('orb back; sync'); d.stop(); d2=D(A+K,mem='3G',disk=False); r=d2.sh('grep PRETTY /etc/os-release; htop --version'); print(r); check('one step back','update 1' in r and 'htop' in r); d2.stop()
subprocess.run(['montage',*d.pics,'-tile','2x','-geometry','960x+4+4',S+'a.jpg'])
