from g import *
d=D(mem='3G',size=(2560,1413)); d.go('vatra welcome',2.5); d.pic('A-welcome'); w=d.wins(); print(w); check('size chosen by itself: 150', d.user('cat ~/.config/orbit/.scale')=='150', d.user('cat ~/.config/orbit/.scale'))
v=w.get('vatra-welcome'); d.click(v['x']+v['w']//2,v['y']+px if 0 else v['y']+int(v['h']*.785)); time.sleep(1); d.pic('A-w1'); d.key('esc'); d.key('meta_l','q'); time.sleep(1)
# cursor at every edge of a window of its own size
d.go('vatra calc',2.5); w=d.wins(); v=w['vatra-calc']; print(v); check('calculator floats','floating' in v['is_'],v); x,y,W,H=v['x'],v['y'],v['w'],v['h']; import glob,os
for f in glob.glob(S+'cc*.png'): os.unlink(f)
for i,(a,b) in enumerate([(x-4,y-4),(x+W//2,y-4),(x+W+4,y-4),(x+W+4,y+H//2),(x+W+4,y+H+4),(x+W//2,y+H+4),(x-4,y+H+4),(x-4,y+H//2)]): d.move(a,b); time.sleep(.4); d.shot(S+'t.png'); subprocess.run(['convert',S+'t.png','-crop','160x120+%d+%d'%(max(0,a-80),max(0,b-60)),'+repage',S+f'cc{i:02d}.png'])
subprocess.run(f'cd {S}; montage cc*.png -tile 4x -geometry 320x240+4+4 c.jpg',shell=True)
d.move(x+W+4,y+H+4); d.button(True); d.move(x+W+80,y+H+60); d.move(x+W+120,y+H+90); time.sleep(.4); d.pic('A-pull'); d.button(False); n=d.wins()['vatra-calc']; check('pulled larger', n['w']>W+80,n); d.key('meta_l','q'); time.sleep(.6)
d.go('vatra ask',2.5); d.pic('A-ask'); d.type('how do i install firefox\n'); time.sleep(1); d.type('what does tar do\n'); time.sleep(1.2); d.pic('A-ask2'); d.type('how much memory do i have\n'); time.sleep(1.2); d.pic('A-ask3')
d.key('meta_l','q'); time.sleep(.6); d.key('meta_l'); time.sleep(1); d.type('how do i change the font'); time.sleep(1); d.pic('A-launch'); d.key('ret'); time.sleep(2.5); d.pic('A-launch2'); d.key('meta_l','q'); time.sleep(.6)
for i,p in enumerate((0,3,4,5,8,10)): d.say(f'settings {p}',1.3); d.pic(f'A-s{p}')
d.key('esc'); print(d.sh('orb log desktop | tail -5; orb services | cat; orb log share; orb log network')); d.stop(); d.sheet('A.jpg',3,860); print(OK)
