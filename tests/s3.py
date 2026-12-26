from g import *
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/sda.img','-device','ide-hd,drive=a,bus=h.0','-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk']
d=D(A,mem='3G',disk=False)
def idle(n=100):
    for i in range(n):
        time.sleep(2)
        if not d.sh('pgrep -x orb').strip(): break
    time.sleep(1.5)
def look(n): d.click(100,170); time.sleep(.6); d.click(600,121); d.key('ctrl','a'); d.type(n); time.sleep(2.5); d.click(600,190); time.sleep(3)
check('htop still here if the disk had it', True, d.sh('orb list'))
d.go('vatra store',3)
if 'yes' in d.sh('ls /run/orbit/data/orbit/archive* >/dev/null 2>&1 && echo yes'): pass
d.click(728,340); time.sleep(3); idle(); 
look('gimp'); d.click(280,268); time.sleep(5); d.pic('u-run'); d.click(1213,759); time.sleep(3); d.pic('u-stop'); idle(); check('cancel leaves nothing','gimp' not in d.sh('orb list'), d.sh('orb list'))
look('htop'); d.click(280,268); time.sleep(2); idle(); check('htop in', 'htop' in d.sh('orb list'))
look('htop'); d.click(370,268); time.sleep(1.5); d.pic('u-rm'); d.key('ret'); time.sleep(2); idle(); d.pic('u-rm2'); check('htop removed', 'htop' not in d.sh('orb list'), d.sh('orb list')); print('gone at once:', d.sh('ls /usr/bin/htop'))
d.click(100,295); time.sleep(1.5); d.pic('u-line'); d.click(1200,300) ; time.sleep(1.5); d.pic('u-go'); 
p=subprocess.Popen(['python3','bad.py','deb']); time.sleep(1); print(d.sh('cp /etc/orbit/archive /tmp/a; sed -i "s#http://archive.ubuntu.com#http://10.0.2.2:8099#" /etc/orbit/archive; orb add mousepad; echo code $?; orb list | grep -c mousepad',200)); p.kill()
p=subprocess.Popen(['python3','bad.py','sign']); time.sleep(1); print(d.sh('orb sync 2>&1 | tail -3; echo; orb help | head -40',200)); p.kill(); d.sh('cp /tmp/a /etc/orbit/archive')
print(d.sh('df -h /run/orbit/data | tail -1; fallocate -l $(($(df -B1 --output=avail /run/orbit/data | tail -1) - 30000000)) /run/orbit/data/full; df -h /run/orbit/data | tail -1')); look('gimp'); d.click(280,268); time.sleep(5); idle(); d.pic('u-full'); d.key('ret'); d.sh('rm /run/orbit/data/full')
look('htop'); d.click(280,268); time.sleep(2); idle(); d.pic('u-end'); print(d.sh('orb history; sync')); d.stop(); d.sheet('m11.jpg',2)
d=D(A,mem='3G',disk=False); print(d.sh('orb list | tail -4; htop --version; cat /home/orbit/Documents/keep.txt')); d.stop()
