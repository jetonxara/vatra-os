from g import *
import sys
d=D(mem='3G',size=(1600,900)); d.click(1040,210); time.sleep(1); d.say('layouts 4',.3)
d.go('vatra calc',2); print(d.wins()); w=d.wins(); v=w.get('vatra-calc'); x,y,W,H=v['x'],v['y'],v['w'],v['h']; i=0
import glob,os
for f in glob.glob(S+'cc*.png'): os.unlink(f)
for nm,(a,b) in {'nw':(x-3,y-3),'n':(x+W//2,y-3),'ne':(x+W+3,y-3),'e':(x+W+3,y+H//2),'se':(x+W+3,y+H+3),'s':(x+W//2,y+H+3),'sw':(x-3,y+H+3),'w':(x-3,y+H//2)}.items():
    d.move(a,b); time.sleep(.4); d.shot(S+'t.png'); subprocess.run(['convert',S+'t.png','-crop','120x90+%d+%d'%(max(0,a-60),max(0,b-45)),'+repage',S+f'cc{i:02d}.png']); i+=1
d.stop(); subprocess.run(f'cd {S}; montage cc*.png -tile 4x -geometry 360x270+4+4 c.jpg',shell=True)
