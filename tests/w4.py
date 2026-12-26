from g import *
# installed as the user works: X11 and Wayland programs side by side
d=D(mem='3G'); d.key('esc'); time.sleep(1); print(d.sh('orb add x11 2>&1 | tail -1; orb add x11-apps 2>&1 | tail -2; orb add mousepad 2>&1 | tail -2',300)); time.sleep(3)
d.go('xcalc',5); d.go('mousepad',6); w=d.wins(); print(w); d.pic('x-tile')
x=[k for k in w if 'x11' in w[k]['is_']]; check('X11 window is there', x, w)
if x:
    k=x[0]; f=w[k]; print(f)
    if 'floating' not in f['is_']: d.click(f['x']+100,f['y']+16); d.key('meta_l','v'); time.sleep(.6); f=d.wins()[k]
    d.drag(f['x']+80,f['y']+16,f['x']+180,f['y']+66); g=d.wins()[k]; check('X11 moves', (g['x']-f['x'],g['y']-f['y'])==(100,50),(f,g)); f=g
    d.drag(f['x']+f['w']+3,f['y']+f['h']+2,f['x']+f['w']+83,f['y']+f['h']+42); g=d.wins()[k]; check('X11 resizes', abs(g['w']-f['w']-80)<15 and abs(g['h']-f['h']-40)<15,(f,g)); d.pic('x-size'); f=g
    d.dbl(f['x']+60,f['y']+16); g=d.wins()[k]; check('X11 large','large' in g['is_'],g); d.pic('x-large'); d.dbl(300,66); g=d.wins()[k]; check('X11 restores', g['w']==f['w'],(f,g))
    d.click(g['x']+g['w']-95,g['y']+16); time.sleep(.6); g=d.wins()[k]; check('X11 minimizes','small' in g['is_'],g)
m=[k for k in w if 'ousepad' in k][0]; f=d.wins()[m]; d.click(f['x']+f['w']//2,f['y']+f['h']//2); d.type('hello'); d.key('meta_l','m'); time.sleep(.8); g=d.wins()[m]; check('GTK large','large' in g['is_'],g); d.pic('x-gtk'); d.key('meta_l','m'); time.sleep(.6)
f=d.wins()[m]; d.click(f['x']+f['w']-18,f['y']+16); time.sleep(1.5); d.pic('x-close'); 
print(OK, d.sh('orb log desktop | grep -v "foot\|wayland.c" | tail -8')); d.stop(); d.sheet('m5.jpg')
