from base3 import *
d=fresh(); W=lambda: print(sorted(d.wins()))
d.go('vatra files',2.5); d.go('vatra edit ~/a.txt',2.5); d.type('hello world'); 
z=d.wins()['vatra-edit']; d.move(z['x']+z['w']-57,z['y']+18); time.sleep(1.8); d.pic('b-board'); 
d.move(z['x']+z['w']-57+40,z['y']+18+70); time.sleep(.6); d.pic('b-hint'); d.button(True); d.button(False); time.sleep(1); d.pic('b-placed'); print(d.wins())
d.move(308,20); time.sleep(1.8); d.pic('b-prev'); d.move(600,500); time.sleep(.8)
d.keydown('alt') if hasattr(d,'keydown') else None; d.pic('b-none')
d.say('act overview',1.2); d.pic('b-over'); d.key('esc'); 
d.key('meta_l','z'); time.sleep(.8); d.pic('b-superz'); d.key('esc')
d.key('meta_l','dot'); time.sleep(2.5); d.type('heart'); time.sleep(.8); d.pic('b-signs'); d.key('ret'); time.sleep(1.5); d.pic('b-signed')
d.user('vatra style use Centred'); time.sleep(1); d.key('meta_l'); time.sleep(1.2); d.pic('b-launch'); d.type('12 km in miles'); time.sleep(1); d.pic('b-conv'); d.key('esc'); d.key('esc')
d.user('vatra style use Dock'); time.sleep(1); d.key('meta_l'); time.sleep(1.2); d.pic('b-launch2'); d.key('esc'); d.move(565,772); time.sleep(2); d.pic('b-dockprev')
W(); print(d.sh('cat /run/user/1000/log')); d.stop(); d.sheet('u2.jpg',3,800)
