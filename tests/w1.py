from g import *
d=D(); d.key('esc'); time.sleep(1); d.user('id; echo $HOME; pwd'); print(d.out[-300:]); d.user('mkdir -p ~/.config/orbit; echo "small-tools-float 0" >> ~/.config/orbit/settings'); time.sleep(1)
d.go('foot',2); d.go('vatra calc',2); w=d.wins(); print(w)
a,b=w['foot'],w['vatra-calc']; check('two windows share the screen', a['x']+a['w']+10==b['x'] and b['x']+b['w']==1270)
d.pic('w-tile')
t=w['foot']; d.dbl(t['x']+200,t['y']+16); w=d.wins(); check('double click on the title makes it large', 'large' in w['foot']['is_'] and w['foot']['w']>=1200, w['foot'])
d.dbl(400,60); w=d.wins(); check('second double click restores', w['foot']['w']==t['w'], w['foot'])
f=w['foot']; X=f['x']+f['w']; Y=f['y']+16
d.click(X-57,Y); time.sleep(.6); w=d.wins(); check('maximize button', 'large' in w['foot']['is_'], w['foot']); f=w['foot']; d.click(f['x']+f['w']-57,f['y']+16); time.sleep(.6); w=d.wins(); check('restore button', 'large' not in w['foot']['is_'])
f=w['foot']; d.click(f['x']+f['w']-95,f['y']+16); time.sleep(.8); w=d.wins(); check('minimize button', 'small' in w['foot']['is_'], w['foot']); check('the other takes the free place', w['vatra-calc']['w']>1200, w['vatra-calc']); d.pic('w-min')
d.click(347,20); time.sleep(.8); w=d.wins(); check('taskbar brings it back', 'small' not in w['foot']['is_'], w)
d.click(w['foot']['x']+300,w['foot']['y']+200); d.key('meta_l','v'); time.sleep(.7); w=d.wins(); f=w['foot']; check('float beside tiles','floating' in f['is_'], f)
d.drag(f['x']+150,f['y']+16,f['x']+30,f['y']+116); w=d.wins(); g=w['foot']; check('drag moves', abs(g['x']-(f['x']-120))<3 and abs(g['y']-(f['y']+100))<3, (f,g)); f=g
d.drag(f['x']+f['w']+3,f['y']+f['h']+1,f['x']+f['w']+93,f['y']+f['h']-69); w=d.wins(); g=w['foot']; check('corner resizes', abs(g['w']-f['w']-90)<12 and abs(g['h']-f['h']+70)<22,(f,g)); f=g
d.drag(f['x']-1,f['y']+150,f['x']-61,f['y']+150); w=d.wins(); g=w['foot']; check('left edge resizes', abs(g['w']-f['w']-60)<12 and abs(g['x']-f['x']+60)<12,(f,g)); f=g
d.drag(f['x']+f['w'],f['y']+f['h'],f['x']+5,f['y']+20); w=d.wins(); g=w['foot']; check('never smaller than a minimum', g['w']>=100 and g['h']>=60,(f,g)); f=g; d.pic('w-float')
d.drag(f['x']+20,f['y']+16,2,400,10); w=d.wins(); g=w['foot']; check('drag to the left edge fills the left half', g['x']<20 and 600<g['w']<660, g)
d.drag(g['x']+100,g['y']+16,640,36,10); w=d.wins(); g=w['foot']; check('drag to the top makes it large','large' in g['is_'],g)
d.key('meta_l','m'); time.sleep(.6); d.key('meta_l','f'); time.sleep(.8); w=d.wins(); g=w['foot']; check('whole screen', 'full' in g['is_'] and g['w']==1280 and g['h']==800, g); d.pic('w-full'); d.key('meta_l','f'); time.sleep(.6)
d.cmd('input-send-event',events=[{'type':'key','data':{'down':True,'key':{'type':'qcode','data':'alt'}}}]); d.key('tab'); time.sleep(.4); d.pic('w-alttab'); d.cmd('input-send-event',events=[{'type':'key','data':{'down':False,'key':{'type':'qcode','data':'alt'}}}]); time.sleep(.6); w2=d.wins(); check('Alt+Tab changes the window', [k for k in w if 'active' in w[k]['is_']]!=[k for k in w2 if 'active' in w2[k]['is_']],w2)
d.key('meta_l','d'); time.sleep(.8); w=d.wins(); check('show the desktop', all('small' in w[k]['is_'] for k in w), w); d.key('meta_l','d'); time.sleep(.8); w=d.wins(); check('and back', not any('small' in w[k]['is_'] for k in w), w)
d.key('meta_l','shift','2'); time.sleep(.8); w=d.wins(); check('window to workspace 2', any(w[k]['space']==2 for k in w), w); d.key('meta_l','tab'); time.sleep(1); d.pic('w-over'); d.key('esc'); time.sleep(.5)
d.cmd('input-send-event',events=[]); d.move(1240,760); d.button(True,'right'); d.button(False,'right'); time.sleep(.6); d.pic('w-menu'); d.key('esc')
d.move(347,20); d.button(True,'right'); d.button(False,'right'); time.sleep(.6); d.pic('w-taskmenu'); d.key('esc')
d.key('meta_l','2'); d.key('meta_l','v') ; time.sleep(.5); f=[v for v in d.wins().values() if v['space']==2][0]
d.move(f['x']+200,f['y']+16); d.button(True,'right'); d.button(False,'right'); time.sleep(.6); d.pic('w-winmenu'); d.key('esc')
d.key('meta_l','q'); time.sleep(1); check('Super+q closes', len(d.wins())==1, d.wins())
print(OK, d.sh('orb log desktop | grep -v foot | tail -5; pgrep -a orbit-desk')); d.stop(); d.sheet('m3.jpg')
