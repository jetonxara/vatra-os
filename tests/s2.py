from g import *
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/sda.img','-device','ide-hd,drive=a,bus=h.0','-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk']
d=D(A,mem='3G',disk=False)
def idle(n=100):
    for i in range(n):
        time.sleep(2)
        if not d.sh('pgrep -x orb').strip(): break
    time.sleep(1.5)
def look(n): d.click(100,118 if 0 else 170); time.sleep(.6); d.click(600,121); d.key('ctrl','a'); d.type(n); time.sleep(2.5); d.click(600,190); time.sleep(3)
d.go('vatra store',3); d.click(728,340); time.sleep(2); idle(); look('htop'); d.click(280,268); idle(); d.pic('t-got'); check('get', 'htop' in d.sh('htop --version'))
d.click(270,268); time.sleep(3); d.pic('t-open'); print(list(d.wins())); d.key('q'); time.sleep(1)
look('gimp'); d.pic('t-gimp'); d.click(280,268); time.sleep(4); d.pic('t-gimp2'); d.click(1211,759); time.sleep(3); idle(); d.pic('t-stopped'); check('cancel leaves nothing', 'gimp' not in d.sh('orb list'))
d.click(100,210); time.sleep(1.5); d.pic('t-installed'); d.click(100,295); time.sleep(1.5); d.pic('t-line'); d.click(100,252); time.sleep(5); d.pic('t-renew')
d.sh('ip link set eth0 down'); look('mousepad'); d.click(280,268); time.sleep(12); idle(); d.pic('t-offline'); d.key('ret'); d.sh('ip link set eth0 up'); time.sleep(6)
d.stop(); d.sheet('m10.jpg',2)
