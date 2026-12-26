from g import *
subprocess.run('cp --sparse=always /tmp/new.img /tmp/aud.img',shell=True)
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/aud.img','-device','ide-hd,drive=a,bus=h.0']; K=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk']
d=D(A+K,mem='3G',disk=False,size=(1600,900)); d.key('esc'); time.sleep(1)
for n in ('colour','font','font terminal','bind','start','kinds','network','services','mixer','clock','updates-from','settings','clips'):
    d.go('vatra '+n,2.6); d.pic('B-'+n.replace(' ','-')); d.key('esc'); time.sleep(.3); d.key('meta_l','q'); time.sleep(.6)
d.sheet('B.jpg',4,800)
# services stay off, a file under /etc stays changed, own service, fixed network
print(d.sh('orb disable console; echo "1.2.3.4 test.home" >> /etc/hosts; cp /etc/hosts /tmp/h; orb put /tmp/h /etc/hosts; printf "# mine\\nrun /bin/sleep 1000\\nuser orbit\\n" > /tmp/s; orb put /tmp/s /etc/vatra/services/mine; orb set network 10.0.2.50/24 10.0.2.2 10.0.2.3; sleep 2; ip -4 -br a; cat /etc/resolv.conf; orb disable desktop; orb put /tmp/s /etc/../x; orb set network 1.2.3 a b; orb set updates http://x'))
print(d.sh('ping -c1 -W3 10.0.2.2 | tail -2 | head -1; orb set clock net; orb set clock 2027-01-31 18:30; date; orb set clock net; date',60))
# xdg
print(d.user('xdg-mime query default image/png; xdg-mime query filetype /etc/passwd; xdg-settings get default-web-browser; cd /tmp; which(){ command -v $1; }; for c in zip unzip nano ssh wget lsusb rsync ask man xdg-open; do command -v $c >/dev/null || echo MISSING $c; done; ask what is my ip; man tar | head -12; nosuchthing'))
d.user('echo hello > ~/Documents/x.txt'); d.go('xdg-open ~/Documents/x.txt',2.5); check('xdg-open opens a text',any('edit' in k for k in d.wins()),d.wins()); d.key('meta_l','q'); time.sleep(.6); d.go('xdg-open https://example.com',2); d.pic('C-nolink')
print(OK)
d.sh('sync'); d.sh('orb restart-machine',3); d.out=''; ok=d.until('›',100); time.sleep(14); d.sh('true')
print(d.sh('orb services; grep test.home /etc/hosts; ip -4 -br a; cat /etc/vatra/network')); check('service stays off','stopped' in d.sh('orb services | grep console')); check('own service runs','running' in d.sh('orb services | grep mine')); check('hosts stays','test.home' in d.sh('cat /etc/hosts')); check('fixed address stays','10.0.2.50' in d.sh('ip a'))
print(d.sh('orb set network auto; orb enable console; sleep 3; ip -4 -br a; orb services | grep console')); print(OK); d.stop()
