from g import *
d=D(mem='3G',size=(1600,900)); d.key('esc'); time.sleep(.5)
d.move(1000,600); d.button(True,'right'); d.button(False,'right'); time.sleep(1); d.pic('v-menu'); d.key('esc')
d.go('vatra about',2); v=[x for k,x in d.wins().items() if 'about' in k][0]; print(v); x,y,W,H=v['x'],v['y'],v['w'],v['h']
d.move(x-3,y+H//2); time.sleep(.5); d.pic('v-edge'); d.move(x-3,y-3); time.sleep(.5); d.pic('v-edge2')
d.key('shift','print'); time.sleep(.6); d.move(400,400); time.sleep(.4); d.pic('v-cross'); d.key('esc')
print(d.sh('orb log desktop | tail -20; ls -la /usr/share/icons /usr/share/icons/Adwaita/cursors | head -40; tr "\\0" "\\n" < /proc/$(pgrep orbit-desk)/environ | grep -i cursor'))
d.stop(); d.sheet('v.jpg',2,1000)
