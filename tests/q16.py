from g import *
d=D(mem='3G',size=(1600,900)); print('CFG',d.user('foot -c /etc/orbit/foot-dark.ini --check-config && foot -c /etc/orbit/foot-light.ini --check-config && foot -c ~/.config/foot/foot.ini --check-config && echo fine'))
d.user('printf hello-paste | wl-copy'); d.go('foot',3); d.type('echo '); d.key('ctrl','v'); time.sleep(.6); d.type(' > /tmp/pasted\n'); time.sleep(1); check('ctrl v pastes in the terminal', d.sh('cat /tmp/pasted').strip().endswith('hello-paste'), d.sh('cat /tmp/pasted')); d.pic('P-term')
print(d.user('strings /usr/lib/orbit/mind/mind-fast 2>/dev/null | grep -c MIND_THREADS; ls -la /usr/lib/orbit/mind')); d.stop(); print(OK)
