from vm import VM
import time,re
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/new.img','-device','ide-hd,drive=a,bus=h.0','-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk']
n=0
for i in range(12):
    v=VM(A,mem='3G'); ok=v.until('›',60); time.sleep(11); r=v.shell('orb log | grep "desktop is up"',20) if ok else 'no prompt'; n+='is up' in r; v.shell('sync',10); v.stop()
print('starts that reached the desktop:',n,'of 12')
