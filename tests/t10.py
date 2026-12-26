from vm import VM
import time
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-append','console=ttyS0 loglevel=4 orbit.serial'])
v.until('›',60); time.sleep(5)
print(v.shell('orb add firefox 2>&1 | tail -4; orb history; orb add nosuch; df -h /run/orbit/data | tail -1; free -m | head -2; grep -ciE "anthropic|sandbox|proxy" <(openssl version 2>/dev/null; cat /etc/ssl/certs/ca-certificates.crt)',90)); v.stop()
