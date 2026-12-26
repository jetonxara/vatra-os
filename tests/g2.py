from g import *
d=D(); print(d.sh('env | grep -E "WAY|XDG|DBUS"; pgrep -a vatra')); d.key('esc'); time.sleep(1)
for n,c in (('files','vatra files'),('edit','vatra edit /etc/profile'),('view','vatra view "/usr/share/orbit/walls/Hearth.png"'),('calc','vatra calc'),('mon','vatra monitor'),('store','vatra store'),('about','vatra about'),('help','vatra help'),('inst','vatra install'),('welc','vatra welcome')):
    d.go(c,3); d.pic('a-'+n); print(n, d.sh('pgrep -a "^vatra$" | tail -3; cat /run/user/*/log; for p in $(pgrep -x vatra); do grep -qz bus /proc/$p/cmdline || kill $p; done')); time.sleep(.6)
d.key('meta_l','e'); time.sleep(3); d.pic('a-key'); print(d.sh('pgrep -a vatra')); d.stop(); d.sheet('m2.jpg')
