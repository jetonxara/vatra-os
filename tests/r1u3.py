from g import *
d=D(); d.key('esc'); time.sleep(1)
print(d.sh('cat /run/orbit/firewall; iptables-legacy -S | head -20; ip6tables-legacy -S | head -12; orb services; ls -l /usr/bin/fusermount3 /usr/bin/box /dev/fuse; dmesg | tail -5'))
d.go('vatra files',2.5); d.go('vatra edit ~/a.txt',2.5); d.pic('s0')
for i,n in enumerate(['Dock','Centred','Island','Vatra']):
    d.user(f'vatra style use {n}'); time.sleep(1.5); d.pic(f's{i+1}')
d.user('vatra style use Dock'); time.sleep(1); 
d.move(640,770); time.sleep(1.2); d.pic('s-hov'); d.move(600,300); d.say('settings 11',1.2); d.pic('s-set'); d.say('settings 12',1.2); d.pic('s-sec')
print(d.sh('ps -o rss,args -C orbit-desk; tail -5 /run/user/1000/log')); d.stop(); d.sheet('u1.jpg',2,960)
