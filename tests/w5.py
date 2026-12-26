from g import *
d=D(['-drive','if=none,id=st,format=raw,file=/tmp/usb.img','-device','qemu-xhci','-device','usb-storage,drive=st']); d.key('esc'); time.sleep(1)
d.user('mkdir -p ~/Projects/deep/er; echo one > ~/Documents/a.txt; echo two > ~/Documents/b.txt; echo x > ~/Projects/deep/er/needle.txt; cp /usr/share/orbit/walls/.small/*.jpg ~/Pictures/ 2>/dev/null; cp /usr/share/orbit/walls/.small/* ~/Pictures/; cat /usr/bin/foot > ~/Documents/big.bin')
ls=lambda p: d.user(f'QUOTING_STYLE=literal ls -A1 {p}').splitlines()
d.go('vatra files ~/Documents',3); d.pic('f-1'); X=700
d.key('ctrl','shift','n'); time.sleep(.6); d.pic('f-new'); d.type('letters\n'); time.sleep(.8); print(ls('~/Documents')); check('new folder','letters' in ls('~/Documents'))
d.key('esc'); d.type('a.t'); time.sleep(.5); d.key('f2'); time.sleep(.4); d.key('ctrl','a'); d.type('first.txt\n'); time.sleep(.7); print(ls('~/Documents')); check('rename','first.txt' in ls('~/Documents') and 'a.txt' not in ls('~/Documents'))
d.key('ctrl','c'); d.key('ctrl','v'); time.sleep(1.2); print(ls('~/Documents')); check('copy and paste makes a second', len([f for f in ls('~/Documents') if f.startswith('first')])==2)
d.key('delete'); time.sleep(1); l=ls('~/Documents'); t=ls('~/.local/share/Trash/files'); print(l,t); check('delete goes to the trash', len(t)==1 and len([f for f in l if f.startswith('first')])==1); d.pic('f-trashed')
d.key('ctrl','z'); time.sleep(1); check('undo brings it back', ls('~/.local/share/Trash/files')==[], ls('~/.local/share/Trash/files'))
d.key('ctrl','a'); time.sleep(.3); d.key('alt','ret'); time.sleep(.7); d.pic('f-prop'); d.key('esc'); time.sleep(.3); d.key('esc')
d.user('pkill -f "vatra files"'); d.go('vatra files ~/Pictures',3); d.click(1236,103); time.sleep(2); d.pic('f-grid'); d.user('pkill -f "vatra files"')
d.go('vatra files ~',3); d.key('ctrl','f'); d.type('needle'); d.key('ret'); time.sleep(1.5); d.pic('f-find'); d.user('pkill -f "vatra files"')
d.go('vatra files /etc',3); d.key('ctrl','shift','n'); time.sleep(.5); d.type('nope\n'); time.sleep(.8); d.pic('f-denied'); d.key('esc'); d.user('pkill -f "vatra files"')
d.go('vatra files ~',3); d.pic('f-usb'); print(d.sh('lsblk 2>/dev/null; ls /sys/block')); print(OK); 
d.click(80,430); time.sleep(2); d.pic('f-usb2'); d.click(1236-1000+900,160) if 0 else None; print(d.sh('mount | grep -i media; ls -R /run/media /media 2>/dev/null; orb log desktop | grep -v foot | tail -4'))

d.click(250,181); d.key('ctrl','c'); d.click(80,190); time.sleep(.6); d.key('ctrl','v'); time.sleep(1); check('copy from the stick','note.txt' in ls('~/Downloads')+ls('~/Documents'), ls('~/Documents'))
d.click(80,430); time.sleep(.8); d.click(250,181); d.key('delete'); time.sleep(1); d.pic('f-usbdel'); check('nothing deleted without asking', 'note.txt' in ls('/run/media/orbit/sda')); d.key('esc'); time.sleep(.4); d.click(172,430); time.sleep(1.5); check('eject', '/run/media/orbit/sda' not in d.sh('mount')); d.pic('f-eject'); print(OK); d.stop(); d.sheet('m6.jpg',3,800)
