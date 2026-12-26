from g import *
import os
os.path.exists('/tmp/e3.img') and os.unlink('/tmp/e3.img'); os.system('truncate -s 14G /tmp/e3.img; mkfs.ext4 -q -L ORBIT-DATA /tmp/e3.img')
d=D(['-drive','file=/tmp/e3.img,format=raw,if=virtio'],mem='4G'); d.key('esc'); print(d.sh('orb info xterm | tail -5; orb info mousepad | tail -4; orb add libreoffice-writer 2>&1 | tail -1',900)); d.user('pkill -f "vatra welcome"')
d.go('libreoffice --writer',80); print(d.wins()); print(d.user('tail -5 $XDG_RUNTIME_DIR/log')); d.pic('pk-lo0'); d.type('Written on Vatra.'); time.sleep(3); d.pic('pk-lo'); d.stop()
