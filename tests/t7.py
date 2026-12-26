from vm import VM
import time,os
S='/home/claude/shots/'
os.system('rm -f /tmp/e.img; truncate -s 2G /tmp/e.img; mkfs.ext4 -q -L ORBIT-DATA /tmp/e.img')
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-append','console=ttyS0 loglevel=4 orbit.serial','-drive','file=/tmp/e.img,format=raw,if=virtio'])
print(v.until('›',60)); time.sleep(6)
print(v.shell("grep -c BEGIN /etc/ssl/certs/ca-certificates.crt; cat /etc/machine-id; orb available"))
print(v.shell(r"""printf '#!/bin/bash\na=(); for x in "$@"; do x=${x/https:\/\/*mozilla.org/http:\/\/10.0.2.2:8099}; a+=("${x/=https/=http}"); done; exec /usr/bin/curl "${a[@]}"\n' > /usr/local/bin/curl; chmod +x /usr/local/bin/curl; sed -i 's/^export PATH=.*/&/' /etc/profile; type curl"""))
print(v.shell('orb add firefox 2>&1 | tail -12; orb history; ls -la /run/orbit/data/orbit /run/orbit/data/orbit/store',240))
print(v.shell('orb list | tail -5; ls /usr/bin/firefox; ldd /opt/firefox/firefox | grep -c "not found"; orb upgrade 2>&1 | tail -1; orb remove gtk; orb remove firefox; orb history | tail -3'))
v.key('meta_l'); time.sleep(1); v.type('fire\n'); time.sleep(14); v.shot(S+'x1.png'); print(v.shell('tail -8 /run/orbit/log/desktop'))
v.click(700,300); time.sleep(1); v.click(300,250); time.sleep(3); v.shot(S+'x2.png')
v.key('meta_l'); time.sleep(1); v.type('screen\n'); time.sleep(3); v.shot(S+'x3.png'); v.stop()
