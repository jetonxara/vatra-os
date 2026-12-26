from g import *
d=D(mem='4G'); d.key('esc'); print(d.sh('orb add netsurf-gtk 2>&1 | tail -2; orb info netsurf-gtk | head',300)); time.sleep(3); print(d.sh('ls /usr/bin | grep netsurf; cat /usr/share/applications/*netsurf* | head -20'))
d.go('netsurf-gtk http://archive.ubuntu.com/ubuntu/',15); d.pic('b1'); print(d.wins(), d.user('tail -5 $XDG_RUNTIME_DIR/log')); d.key('meta_l'); time.sleep(1); d.type('nets'); time.sleep(1); d.pic('b2'); print(d.sh('orb remove netsurf-gtk; ls /usr/bin | grep -c netsurf')); d.stop(); d.sheet('a.jpg',2)
