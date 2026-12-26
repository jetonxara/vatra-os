from base3 import *
d=fresh(); cfg='~/.config/orbit/settings'
d.user('mkdir -p ~/.config/orbit; echo "command-keys 1" >> '+cfg); time.sleep(1); d.go('vatra edit ~/k.txt',2.5); d.type('kopie '); d.key('meta_l','a'); time.sleep(.3); d.key('meta_l','c'); time.sleep(.3); d.key('ctrl','end'); d.key('meta_l','v'); d.key('meta_l','v'); time.sleep(.5); d.key('meta_l','s'); time.sleep(.8); r=d.user('cat ~/k.txt'); check('Super like Ctrl', r.count('kopie')>=2, r)
d.go('foot',3); d.type('echo '); d.key('meta_l','v'); time.sleep(.5); d.pic('h1')
d.user('sed -i /command-keys/d '+cfg); time.sleep(1)
# copies to another disk
d.sh('mkdir -p /run/media/orbit/stick; mount -t tmpfs -o size=200m tmpfs /run/media/orbit/stick; chown orbit:orbit /run/media/orbit/stick'); print(d.user('/usr/lib/orbit/copies places; mkdir -p ~/.config/orbit; echo /run/media/orbit/stick > ~/.config/orbit/copies; echo eins > ~/Documents/c.txt; /usr/lib/orbit/copies now; /usr/lib/orbit/copies list /run/media/orbit/stick',90)); d.go('vatra copies',3); d.pic('h2')
# a program that is asked about for the first time
r=d.user('ask how do i use unsquashfs with force'); print(r); r=d.user('ask --study --all; ask --learned | tail -3',300); print(r[-600:])
print(OK); d.stop(); d.sheet('u7.jpg',2,800)
