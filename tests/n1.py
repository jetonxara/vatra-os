from g import *
import os, subprocess
for f,z in (('/tmp/sda.img','24G'),('/tmp/sdb.img','3G')):
    if os.path.exists(f): os.unlink(f)
    subprocess.run(['truncate','-s',z,f])
subprocess.run(['mkfs.ext4','-qL','OLDDATA','/tmp/sdb.img'])
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/sda.img','-device','ide-hd,drive=a,bus=h.0','-drive','if=none,id=b,format=raw,file=/tmp/sdb.img','-device','ide-hd,drive=b,bus=h.1']
d=D(A,mem='3G'); d.key('esc'); time.sleep(1); d.user('echo keepme > ~/Documents/keep.txt; mkdir -p ~/.config/orbit; echo "theme 1" >> ~/.config/orbit/settings'); time.sleep(1.5)
d.go('vatra install',3); d.pic('i-0'); d.click(923,606); time.sleep(3); 
d.click(704,365); d.click(958,608); time.sleep(1); d.pic('i-full'); d.click(958,608); time.sleep(1.5); d.pic('i-full2'); check('a full disk is not touched without the typed word', d.sh('blkid /dev/sdb').count('OLDDATA')==1, d.sh('blkid /dev/sdb')); d.click(735,608); time.sleep(.6); d.pic('i-back')
d.click(704,295); d.click(958,608); time.sleep(1); d.click(480,365); time.sleep(.5); d.pic('i-ready'); d.click(955,608); time.sleep(4); d.pic('i-run')
for i in range(60):
    time.sleep(3)
    if not d.sh('pgrep -f "orb.*install"').strip(): break
time.sleep(1.5); d.pic('i-done'); print(d.sh('sfdisk -l /dev/sda | tail -5; blkid /dev/sda* /dev/sdb')); d.stop(); d.sheet('m9.jpg')
