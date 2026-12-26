from g import *
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/sda.img','-device','ide-hd,drive=a,bus=h.0','-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk']
d=D(A,mem='3G',disk=False); d.go('vatra store show inkscape',5); d.click(280,268); time.sleep(6); d.pic('t-c1'); d.click(1211,759); time.sleep(6); d.pic('t-c2'); check('cancel leaves nothing','inkscape' not in d.sh('orb list') and not d.sh('pgrep -x orb').strip(), d.sh('orb list | tail -3')); d.stop()
