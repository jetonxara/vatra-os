from g import *
d=D(mem='3G',size=(1600,900)); d.key('esc'); d.say('layouts 4'); d.go('vatra edit',2); d.go('xcalc 2>/dev/null || foot',2); w=d.wins(); print(w)
import itertools
v=w.get('vatra-edit') or list(w.values())[0]; x,y,W,H=v['x'],v['y'],v['w'],v['h']
i=0
for nm,(a,b) in {'se':(x+W,y+H),'e':(x+W,y+H//2),'s':(x+W//2,y+H),'nw':(x,y)}.items():
    d.move(a,b); time.sleep(.4); d.shot(S+f'c-{nm}-0.png'); d.button(True); d.move(a+30,b+20); d.move(a+60,b+30); time.sleep(.3); d.shot(S+f'c-{nm}-1.png'); d.button(False); time.sleep(.3); d.shot(S+f'c-{nm}-2.png'); d.move(a,b); d.button(True); d.button(False)
    for k in range(3): subprocess.run(['convert',S+f'c-{nm}-{k}.png','-crop','300x200+%d+%d'%(max(0,a-120),max(0,b-80)),'+repage',S+f'cc{i:02d}.png']); i+=1
d.stop(); os.system if 0 else subprocess.run(f'cd {S}; montage cc*.png -tile 3x -geometry 400x+4+4 c.jpg',shell=True)
