from g import *
import re
# deep search 1: 150 % at the size of his window, every page and program, menus, archives, pictures, zone, name
d=D(mem='3G',size=(2560,1413)); d.key('esc'); time.sleep(.5); d.user('mkdir -p ~/.config/orbit; echo "interface-size 150" >> ~/.config/orbit/settings'); time.sleep(1.5)
for p in (0,3,5,7): d.say(f'settings {p}',1.2); d.pic(f'u-set{p}')
d.key('esc'); time.sleep(.4)
for n in 'files edit calc monitor store help about install password'.split(): d.go('vatra '+n,2.5); d.pic('u-'+n); d.user(f'pkill -f "vatra {n}"'); time.sleep(.5)
d.go('foot',2); d.pic('u-foot'); d.cmd('input-send-event',events=[{'type':'btn','data':{'down':True,'button':'right'}}]); d.pic('u-x')
d.sheet('ua.jpg',4,800)
d.key('esc'); d.key('meta_l','q'); time.sleep(.8)
d.move(1500,900); d.button(True,'right'); d.button(False,'right'); time.sleep(.7); d.pic('u-deskmenu'); d.key('esc')
d.move(300,29); d.button(True,'right'); d.button(False,'right'); time.sleep(.7); d.pic('u-barmenu'); d.key('esc')
d.key('print'); time.sleep(2); print('pictures',d.user('ls ~/Pictures')); 
print('zone:',d.user('cat /usr/share/applications/*.desktop 2>/dev/null | grep -c Name=; date +%Z; cat /etc/timezone; readlink /etc/localtime'))
d.user('cd ~/Documents; echo hello > a.txt; tar czf t.tar.gz a.txt; printf "PK" > z.zip'); d.go('vatra files ~/Documents',2.5); d.pic('u-arch'); d.key('meta_l','q')
d.key('meta_l','tab'); time.sleep(1); d.pic('u-over'); d.key('esc'); d.key('meta_l','l'); time.sleep(1); d.pic('u-lock'); d.key('ret'); time.sleep(.6)
d.go('vatra notify "A title" "Some words that are longer than one line would be, to see how it is broken up"',1.5); d.pic('u-note')
print(d.sh('orb log desktop | tail -5')); d.stop(); d.sheet('ub.jpg',3,800)
