from g import *
d=D(mem='3G',size=(2560,1413)); d.pic('q-welcome'); d.key('esc'); time.sleep(1)
print(d.sh('rm -f /run/x; cat /run/user/1000/orbit-windows 2>/dev/null; id orbit'))
for p in range(11): d.say(f'settings {p}',1.2); d.pic(f'q-set{p:02d}')
d.key('esc'); time.sleep(.5); d.key('meta_l'); time.sleep(1.2); d.pic('q-launch'); d.key('esc')
for n in 'files edit calc monitor store help about install zone name password'.split(): d.go('vatra '+n,3); d.pic('q-'+n); d.key('meta_l','q'); time.sleep(.8)
d.go('foot',2.5); d.pic('q-foot'); d.say('power',1); d.pic('q-power'); d.key('esc')
d.click(2543-2,12); time.sleep(1); d.pic('q-side'); d.stop()
