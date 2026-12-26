from g import *
import os
os.system('cp --sparse=always /tmp/up.img /tmp/upx.img')
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/upx.img','-device','ide-hd,drive=a,bus=h.0']
K=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk']
Q='orb history; cat /run/orbit/data/orbit/choice /run/orbit/data/orbit/medium; dmesg | grep vatra: | head -8'
d=D(A+K,mem='3G',disk=False); print(d.sh('rm /run/orbit/data/orbit/medium; rm /run/orbit/data/orbit/store/*0.7.1* /run/orbit/data/orbit/store/desktop-0.7-ea*; sync')); d.stop()
d=D(A,mem='3G'); print(d.sh(Q)); print(d.sh('echo yes | orb renew; sync; '+Q,100)); d.stop()
d=D(A+K,mem='3G',disk=False); print(d.sh(Q)); d.stop()
