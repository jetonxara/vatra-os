from g import *
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/sda.img','-device','ide-hd,drive=a,bus=h.0','-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk']
d=D(A,mem='3G',disk=False); d.sh('cp /etc/orbit/archive /tmp/a; sed -i "s#http://archive.ubuntu.com#http://10.0.2.2:8099#" /etc/orbit/archive')
p=subprocess.Popen(['python3','bad.py','deb']); time.sleep(1); r=d.sh('orb update --plain 2>&1 | tail -1; orb add bc --plain 2>&1 | tail -3; orb list | grep -c "^bc "',200); print(r); p.kill(); check('a damaged file is refused', r.strip().endswith('0'), r)
p=subprocess.Popen(['python3','bad.py','sign']); time.sleep(1); r=d.sh('orb update --plain 2>&1 | tail -3',200); print(r); p.kill(); check('a changed list is refused', 'sign' in r.lower(), r)
d.sh('cp /tmp/a /etc/orbit/archive; orb update',200); d.go('vatra store history',4); d.pic('v-1'); d.click(1200,264); time.sleep(1.5); d.pic('v-2'); d.key('ret'); time.sleep(5); d.pic('v-3'); print(d.sh('orb history'))
d.stop(); d.sheet('a.jpg',3,640)
