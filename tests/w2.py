from g import *
def dim(d): 
    d.cmd('screendump',filename='/tmp/s.ppm'); time.sleep(.4); return tuple(int(x) for x in open('/tmp/s.ppm','rb').read(40).split(b'\n')[1].split())
d=D(); d.key('esc'); time.sleep(1); d.go('vatra files',2); d.go('foot',2)
for w,h in ((1366,768),(1920,1080),(1723,911),(1003,701),(1501,877),(1280,800)):
    d.say(f'fit {w} {h}',1.6); r=dim(d); check(f'follows {w}x{h}', r==(w,h), r)
    if w in (1723,1501): d.pic(f'z-{w}')
d.say('settings 5',1.5); d.click(786,510); T=[]
for i in range(9): T.append(dim(d)); time.sleep(.5)
print(T); d.pic('z-trial'); time.sleep(14); check('no answer: the old size is back', dim(d)==(1280,800), dim(d)); print(d.user('cat ~/.config/orbit/settings'))
d.click(786,510); time.sleep(1.5); d.key('tab'); d.key('ret') ; time.sleep(1); print(d.user('cat ~/.config/orbit/settings')); d.key('esc'); time.sleep(16); r=dim(d); check('kept after the answer', r==(1024,768) and 'screen 1024x768' in d.user('cat ~/.config/orbit/settings'), r); d.pic('z-kept')
d.user('mkdir -p ~/.config/orbit; sed -i "/^interface/d" ~/.config/orbit/settings; echo "interface-size 150" >> ~/.config/orbit/settings'); time.sleep(2); d.pic('z-150'); d.say('fit 2560 1600',2); d.user('sed -i "s/^interface.*/interface-size 200/" ~/.config/orbit/settings'); time.sleep(3); d.pic('z-200')
print(OK, d.sh('orb services | grep desktop')); d.stop(); d.sheet('m4.jpg'); 
