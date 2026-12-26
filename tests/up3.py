from g import *
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/up.img','-device','ide-hd,drive=a,bus=h.0']
K=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk']
Q='orb history; cat /run/orbit/data/orbit/choice /run/orbit/data/orbit/medium; sha256sum /run/orbit/media/orbit/index; ls /run/orbit/data/orbit/store /run/orbit/data/orbit/generations; dmesg | grep -i "vatra\\|orbit" | tail; grep PRETTY /etc/os-release; ls /run/orbit'
d=D(A,mem='3G'); print(d.sh(Q)); print(d.sh('echo yes | orb renew; sync; '+Q,100)); d.stop()
d=D(A+K,mem='3G',disk=False); print(d.sh(Q)); d.stop()
