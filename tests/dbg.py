from vm import VM
import time,re
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/old.img','-device','ide-hd,drive=a,bus=h.0','-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=5 orbit.serial orbit.disk']
v=VM(A,mem='3G'); print(v.until('›',60)); print(v.out[-2500:]); time.sleep(8); v.shot('/home/claude/shots/dbg.png'); print(re.sub(r'\x1b\[[0-9;?]*[a-zA-Z]','',v.shell('orb history; orb services; head -2 /etc/os-release',20))); v.stop()
