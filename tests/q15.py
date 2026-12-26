from g import *
from vm import VM
import os
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,snapshot=on,file=/tmp/new.img','-device','ide-hd,drive=a,bus=h.0']
U=['-drive','if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd','-drive','if=pflash,format=raw,file=/tmp/vars.fd']; P=[]
for n,a,c in (('bios-disk',A,None),('uefi-disk',A+U,None),('uefi-iso',U+['-cdrom','out/vatra-os-0.7.iso'],'VGA'),('bios-iso',['-cdrom','out/vatra-os-0.7.iso','-boot','d'],'VGA')):
    os.system('cp /usr/share/OVMF/OVMF_VARS_4M.fd /tmp/vars.fd'); v=VM(a,mem='3G',card=c); time.sleep(58); v.shot(S+'y-'+n+'.png'); P.append(S+'y-'+n+'.png'); v.stop()
subprocess.run(['montage',*P,'-tile','2x','-geometry','700x+4+4',S+'y.jpg'])
