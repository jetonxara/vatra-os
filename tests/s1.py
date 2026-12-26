from g import *
d=D(mem='3G'); d.key('esc'); time.sleep(1); d.go('vatra store',3); d.click(799-0,1475-0) if 0 else d.click(728,340); time.sleep(3); d.pic('s-fetch'); 
for i in range(40):
    time.sleep(3)
    if 'yes' in d.sh('ls /var/lib/orbit/archive* /var/cache/orbit* 2>/dev/null | head; pgrep -x orb >/dev/null || echo yes'): break
time.sleep(2); d.pic('s-list'); d.click(600,114); d.type('htop'); time.sleep(2.5); d.pic('s-search'); d.key('ret') ; time.sleep(.5); d.click(600,190); time.sleep(2.5); d.pic('s-item'); print(d.sh('ls -la /var/lib/orbit /var/cache | head -30; ls /tmp')); d.stop(); d.sheet('m8.jpg')
