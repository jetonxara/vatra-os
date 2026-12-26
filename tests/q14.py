from g import *
subprocess.run('cp --sparse=always /tmp/new.img /tmp/aud.img',shell=True)
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/aud.img','-device','ide-hd,drive=a,bus=h.0']; K=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk']
d=D(A+K,mem='3G',disk=False); print(d.sh('orb set network 10.0.2.50/24 10.0.2.2 10.0.2.3; sync')); d.stop()
for i in range(3):
    d=D(A+K,mem='3G',disk=False); time.sleep(4); r=d.sh('ip -4 -br a; ip route; ping -c1 -W2 10.0.2.2 | grep -c "1 received"'); check('fixed address after restart '+str(i),'10.0.2.50' in r,r); d.stop()
