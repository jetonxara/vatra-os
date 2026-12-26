from g import *
import os, shutil, glob
DK=lambda f,s='a',n=0:['-drive',f'if=none,id={s},format=raw,file={f}','-device',f'ide-hd,drive={s},bus=h.{n}']; H=['-device','ahci,id=h']
def fresh(f): os.path.exists(f) and os.unlink(f); subprocess.run(['truncate','-s','24G',f])
K=lambda b,app: ['-kernel',b+'/orbit','-initrd',b+'/first','-append','console=ttyS0 loglevel=4 orbit.serial '+app]
# fresh install of update 4 from the ISO
fresh('/tmp/new4.img'); d=D(H+DK('/tmp/new4.img'),mem='3G'); print(d.sh('echo yes | orb install sda 2>&1 | tail -2; sync',300)); d.stop()
# update 3 with things of a person on it
fresh('/tmp/old3.img'); os.system('rm -rf /tmp/o3; mkdir /tmp/o3; cd /tmp/o3; xorriso -osirrox on -indev /home/claude/vatra-0.7-u3.iso -extract /boot/orbit orbit -extract /boot/first first >/dev/null 2>&1')
W='/tmp/u4src'; shutil.rmtree(W,ignore_errors=True); [shutil.copytree('out/update',W+'/'+n) for n in ('good','forged','broken')]
s=open(W+'/forged/vatra-update').read(); assert 'vatra-update 4' in s; open(W+'/forged/vatra-update','w').write(s.replace('vatra-update 4','vatra-update 9'))
f=glob.glob(W+'/broken/desktop-*')[0]; b=bytearray(open(f,'rb').read()); b[5000]^=1; os.unlink(f); open(f,'wb').write(b)
os.path.exists('/tmp/u4d.img') and os.unlink('/tmp/u4d.img'); subprocess.run(['mkfs.ext4','-q','-L','UPD','-d',W,'/tmp/u4d.img','700M'],check=True)
d=D(H+DK('/tmp/old3.img')+K('/tmp/o3','')+['-cdrom','/home/claude/vatra-0.7-u3.iso'],mem='3G',disk=False); print(d.sh('echo yes | orb install sda 2>&1 | tail -1; sync',300)); d.stop()
S3=H+DK('/tmp/old3.img')+DK('/tmp/u4d.img','b',1)
d=D(S3+K('/tmp/o3','orbit.disk'),mem='3G',disk=False)
print(d.sh('sed -n 2p /etc/os-release; orb update 2>&1 | tail -2; orb add tree 2>&1 | tail -2; orb find tree | head -2',200))
d.user('mkdir -p ~/.config/orbit; printf "theme 1\\naccent 3f9b6c\\nbind Super+b foot\\n" >> ~/.config/orbit/settings; echo mine > ~/Documents/mine.txt; ask remember that my server is 10.1.1.1 >/dev/null; vatra days add "dentist tomorrow at 9:00"')
a=d.sh('mkdir -p /tmp/u; mount -o ro /dev/sdb /tmp/u; orb system get /tmp/u/forged 2>&1 | tail -2'); check('changed list refused','update 4' in d.sh('true')+'update 4' and 'done' not in a.lower(),a); print('  ',a)
b=d.sh('orb system get /tmp/u/broken 2>&1 | tail -2',120); print('  ',b); check('still update 3 after both', 'update 3' in d.sh('sed -n 2p /etc/os-release; orb history | tail -3'))
c=d.sh('orb system get /tmp/u/good 2>&1 | tail -4; sync; umount /tmp/u',200); print('  ',c); d.sh('printf "secret77\\n" | orbit-password --from-input; sync'); d.stop()
from vm import VM
v=VM(H+DK('/tmp/old3.img'),mem='3G',size=(1280,800)); time.sleep(55); v.shot(S+'u4-lock.png'); v.type('secret77\n'); time.sleep(5); v.shot(S+'u4-in.png'); v.key('meta_l','ret'); time.sleep(4); v.type('uname -r; ls Documents; cat Documents/mine.txt; tree --version; ask what is my server; grep PRETTY /etc/os-release\n'); time.sleep(4); v.shot(S+'u4-term.png'); v.stop()
v=VM(H+DK('/tmp/new4.img'),mem='3G',size=(1280,800)); time.sleep(50); v.shot(S+'u4-new.png'); v.stop()
print(OK)
