from g import *
import os, shutil
for f in ('/tmp/up.img','/tmp/upd.img'):
    if os.path.exists(f): os.unlink(f)
subprocess.run(['truncate','-s','24G','/tmp/up.img'])
# update folder on a second disk
W='/tmp/upsrc'; shutil.rmtree(W,ignore_errors=True); shutil.copytree('out/update',W+'/good'); shutil.copytree('out/update',W+'/forged'); shutil.copytree('out/update',W+'/broken')
s=open(W+'/forged/vatra-update').read().replace('vatra-update 1','vatra-update 9'); open(W+'/forged/vatra-update','w').write(s)
import glob; f=glob.glob(W+'/broken/desktop-*')[0]; b=bytearray(open(f,'rb').read()); b[5000]^=1; open(f,'wb').write(b)
subprocess.run(['mkfs.ext4','-q','-L','UPD','-d',W,'/tmp/upd.img','900M'],check=True)
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/up.img','-device','ide-hd,drive=a,bus=h.0','-drive','if=none,id=b,format=raw,file=/tmp/upd.img','-device','ide-hd,drive=b,bus=h.1']
os.system('rm -rf /tmp/oldboot; mkdir /tmp/oldboot; cd /tmp/oldboot; xorriso -osirrox on -indev /home/claude/vatra-0.7-first.iso -extract /boot/orbit orbit -extract /boot/first first >/dev/null 2>&1')
K=lambda b,app: ['-kernel',b+'/orbit','-initrd',b+'/first','-append','console=ttyS0 loglevel=4 orbit.serial '+app]
d=D(A+K('/tmp/oldboot','')+['-cdrom','/home/claude/vatra-0.7-first.iso'],mem='3G',disk=False)
d.sh('mkdir -p /home/orbit/.config/orbit; echo "theme 1" > /home/orbit/.config/orbit/settings; echo hello > /home/orbit/Documents/a.txt; chown -R orbit:orbit /home/orbit; orb add htop 2>&1 | tail -1',200); print(d.sh('echo yes | orb install sda 2>&1 | tail -2',300)); d.sh('sync'); d.stop()
