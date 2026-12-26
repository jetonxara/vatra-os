from g import *
import os
subprocess.run('cp --sparse=always /tmp/new.img /tmp/aud.img',shell=True)
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/aud.img','-device','ide-hd,drive=a,bus=h.0']; K=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk']
d=D(A+K,mem='3G',disk=False,size=(1600,900)); d.key('esc'); print(d.sh('sed -n 2p /etc/os-release; orb list; df -h /run/orbit/data | tail -1'))
# password, lock, wrong, right
d.go('vatra password',2.5); d.type('Ab1!x'); d.key('tab'); d.type('Ab1!x\n'); time.sleep(3); d.pic('p-pw'); print(d.wins().keys()); d.key('meta_l','q')
d.key('meta_l','l'); time.sleep(1); d.type('nope\n'); time.sleep(3); d.pic('p-wrong'); d.type('Ab1!x\n'); time.sleep(3); d.pic('p-in')
print('sudo:',d.user('echo wrong | sudo -S true 2>&1 | tail -1; echo "Ab1!x" | sudo -S id -u 2>&1 | tail -1'))
# desktop menu at 150
d.user('echo "interface-size 150" >> ~/.config/orbit/settings'); time.sleep(1.5); d.move(900,500); d.button(True,'right'); d.button(False,'right'); time.sleep(1); d.pic('p-menu150'); d.key('esc'); d.go('foot',2.5); d.pic('p-foot150'); d.key('meta_l','q'); d.user('sed -i /interface-size/d ~/.config/orbit/settings'); time.sleep(1)
# keyboard: Albanian and a second one
d.user('printf "keyboard al\nkeyboard-second gb\n" >> ~/.config/orbit/settings'); time.sleep(1); d.go('vatra edit ~/k.txt',2.5); d.key('semicolon'); d.key('bracket_left'); d.type('y'); d.key('meta_l','k'); time.sleep(.5); d.key('semicolon'); d.type('y'); d.key('ctrl','s'); time.sleep(1); print('typed:',d.user('cat ~/k.txt')); d.pic('p-keys'); d.key('meta_l','q'); d.user('sed -i /keyboard/d ~/.config/orbit/settings')
# side panel
d.say('sound 40'); d.key('meta_l','a'); time.sleep(1); d.pic('p-side'); d.key('esc')
# restart from the menu
d.key('meta_l','esc'); time.sleep(1); d.key('right'); d.key('right'); d.pic('p-ask'); d.key('ret'); d.out=''; ok=d.until('›',90); time.sleep(12); check('restart',ok); d.pic('p-again'); print(d.sh('uptime; orb log desktop | tail -5; ls -A /home/orbit; cat /home/orbit/.config/orbit/settings')); d.stop(); d.sheet('p.jpg',3,900)
