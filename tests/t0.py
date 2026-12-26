from vm import VM
import sys
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=7 earlyprintk=serial orbit.serial '+' '.join(sys.argv[1:]),'-drive','file=out/vatra-os-0.7.iso,media=cdrom,if=none,id=cd','-device','virtio-scsi-pci','-device','scsi-cd,drive=cd','-drive','file=/tmp/data.img,format=raw,if=virtio'])
v.until('›',70);print(v.out[-3800:]);v.shot('/home/claude/shots/v0.png');v.stop()
