from g import *
d=D(['-drive','file=/tmp/e3.img,format=raw,if=virtio'],mem='4G'); d.key('esc')
print(d.sh('orb list | tail -4; ls -la /usr/lib/libreoffice/share/ | head -20; ls /usr/lib/libreoffice/program/*rc; ls /usr/lib/libreoffice/program/services* /usr/lib/libreoffice/program/types* | head; ls /usr/lib/libreoffice/program/libmerged* /usr/lib/x86_64-linux-gnu/libuno* 2>&1 | head'))
d.go('libreoffice --writer',50); print(d.wins()); print(d.user('tail -5 $XDG_RUNTIME_DIR/log')); d.pic('pk-lo'); 
if not any('libre' in k for k in d.wins()): print(d.sh('orb add strace | tail -1',200)); print(d.user('strace -f -e trace=openat,access,newfstatat /usr/lib/libreoffice/program/soffice.bin --writer 2>&1 | grep -v "ENOENT.*\\(locale\\|glibc-hwcaps\\)" | tail -60 | cut -c1-200',100))
d.stop()
