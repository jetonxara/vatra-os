from g import *
import os
os.path.exists('/tmp/new.img') and os.unlink('/tmp/new.img'); subprocess.run(['truncate','-s','24G','/tmp/new.img'])
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/new.img,discard=unmap','-device','ide-hd,drive=a,bus=h.0']
d=D(A,mem='3G'); print(d.sh('echo yes | orb install sda 2>&1 | tail -2; sync',300)); d.stop()
from vm import VM
v=VM(A,mem='3G'); time.sleep(32); v.shot(S+'mk.png'); v.stop()
