from g import *
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/up.img','-device','ide-hd,drive=a,bus=h.0']
K=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk']
p=subprocess.Popen(['python3','/tmp/tls/srv.py'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL); import base64
d=D(A+K,mem='3G',disk=False); d.key('esc'); time.sleep(4); ca=base64.b64encode(open('/tmp/tls/c.pem','rb').read()).decode()
r=d.sh('orb system get https://10.0.2.2:8443'); print(r); check('unknown certificate refused','reached' in r)
r=d.sh('orb system get http://10.0.2.2:8443'); check('plain http refused','https only' in r,r)
d.sh(f'echo {ca} | base64 -d > /tmp/ca.pem; chmod 644 /tmp/ca.pem; echo https://10.0.2.2:8443 > /etc/orbit/updates')
d.sh('rm -f /run/orbit/data/orbit/store/core-0.7.2* /run/orbit/data/orbit/boot-id /run/orbit/data/orbit/generations/3')
r=d.sh('export CURL_CA_BUNDLE=/tmp/ca.pem; orb system get https://10.0.2.2:8443/none; orb system'); print(r); check('nothing published','published yet' in r)
d.user('export CURL_CA_BUNDLE=/tmp/ca.pem; pkill -f "vatra welcome"; (vatra store updates >/dev/null 2>&1 & disown)'); time.sleep(9); d.pic('up-n')
r=d.sh('export CURL_CA_BUNDLE=/tmp/ca.pem; orb system get --plain | tail -4',200); print(r); check('update over https','is in place' in r); d.stop(); p.kill(); d.sheet('b1.jpg',1)
