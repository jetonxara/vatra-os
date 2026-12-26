from g import *
# looks only: behaviour of the desktop with the mouse, small screen, dark theme, odd input
d=D(mem='3G',size=(1024,768)); d.pic('r-welcome'); d.user("printf 'theme 1\\n' > ~/.config/orbit/settings || (mkdir -p ~/.config/orbit; printf 'theme 1\\n' > ~/.config/orbit/settings)"); d.say('windows'); 
for p in (0,3,5,10): d.say(f'settings {p}',1.2); d.pic(f'r-set{p}')
d.key('esc'); time.sleep(.5)
for n in 'files edit calc monitor store help install'.split(): d.go('vatra '+n,3); d.pic('r-'+n); d.key('meta_l','q'); time.sleep(.8)
d.go('foot',2); d.go('vatra files',2); d.go('vatra edit',2); print(d.wins()); d.pic('r-tiles'); d.key('alt','tab',hold=200); time.sleep(.6); d.pic('r-alttab'); d.key('esc')
d.key('meta_l'); time.sleep(1); d.type('12*3.5'); time.sleep(1); d.pic('r-sum'); d.key('esc'); d.key('esc'); d.key('meta_l'); time.sleep(1); d.type('zzqq'); time.sleep(1); d.pic('r-none'); d.key('esc'); d.key('esc')
print(d.sh('date; busybox hwclock -r 2>&1; ps aux | awk \'{print $11,$12,$13}\' | tail -30; ls /usr/share/fonts -R | grep -c ttf; dmesg | grep -iE "fail|error|warn" | head -20; orb services; orb log desktop | tail -15'))
d.stop(); d.sheet('ra.jpg',4,640)
