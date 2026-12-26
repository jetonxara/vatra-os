from g import *
import os
os.path.exists('/tmp/e3.img') and os.unlink('/tmp/e3.img'); os.system('truncate -s 14G /tmp/e3.img; mkfs.ext4 -q -L ORBIT-DATA /tmp/e3.img')
d=D(['-drive','file=/tmp/e3.img,format=raw,if=virtio'],mem='4G'); d.key('esc')
print(d.sh('orb add libreoffice-writer 2>&1 | tail -1; orb add audacity 2>&1 | tail -1; orb add build-essential 2>&1 | tail -1',900))
d.go('audacity',25); print(d.wins()); d.pic('pk-audacity'); print(d.user('tail -3 $XDG_RUNTIME_DIR/log; pkill audacity')); time.sleep(1)
print(d.user('''cd /tmp; printf '#include <stdio.h>\nint main(){puts("compiled on Vatra");}' > a.c; gcc a.c -o a.out 2>&1 | tail -3; ./a.out; printf '#include <iostream>\nint main(){std::cout<<"C++ too\\n";}' > b.cc; g++ b.cc -o b 2>&1 | tail -3; ./b''',120))
print(d.sh('ls -la /etc/libreoffice /etc/libreoffice/registry /usr/lib/libreoffice/share/registry /usr/lib/libreoffice/program/ | head -60; ldd /usr/lib/libreoffice/program/libswlo.so /usr/lib/libreoffice/program/libvcllo.so /usr/lib/libreoffice/program/soffice.bin | grep "not found"; find /usr/lib/libreoffice /etc/libreoffice -xtype l | head -20'))
d.go('SAL_LOG=+WARN libreoffice --writer',60); print(d.wins()); print(d.user('tail -20 $XDG_RUNTIME_DIR/log')); d.pic('pk-lo'); d.stop()
