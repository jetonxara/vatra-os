from g import *
d=D(mem='3G',size=(2560,1413)); time.sleep(4); d.key('esc'); time.sleep(1); print(d.sh('orb add mousepad 2>&1 | tail -2; orb add x11-apps 2>&1 | tail -1; echo; cat /home/orbit/.config/gtk-3.0/settings.ini',250))
d.go('mousepad',6); d.type('hello world'); d.pic('G-both'); d.user('pkill mousepad'); d.go('GDK_DPI_SCALE=1.5 mousepad',5); d.pic('G-env'); d.user('pkill mousepad'); d.go('xcalc',4); d.go('vatra edit',2); d.pic('G-x'); print(d.wins())
d.user('tr "\\0" "\\n" < /proc/$(pgrep -x orbit-desk)/environ | grep -E "DPI|SCALE|CURSOR"'); d.stop(); d.sheet('G.jpg',1,1700)
