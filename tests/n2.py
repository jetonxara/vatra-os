from g import *
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/sda.img','-device','ide-hd,drive=a,bus=h.0,bootindex=1','-drive','if=none,id=b,format=raw,file=/tmp/sdb.img','-device','ide-hd,drive=b,bus=h.1']
from vm import VM
v=VM(A,mem='3G'); time.sleep(3.5); v.shot(S+'j-menu.png'); 
for i in range(4): time.sleep(1.3); v.shot(S+f'j-b{i}.png')
time.sleep(18); v.shot(S+'j-desk.png'); v.key('meta_l','e'); time.sleep(3); v.shot(S+'j-files.png')
v.key('meta_l','esc'); time.sleep(1.5); v.shot(S+'j-power.png'); v.stop()
