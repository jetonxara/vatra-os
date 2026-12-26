from vm import VM
import time
S='/home/claude/shots/'
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-append','console=ttyS0 loglevel=4 orbit.serial'])
v.until('›',60); time.sleep(7); v.key('meta_l','ret'); time.sleep(3)
v.type("echo interface-size 150 >> .config/orbit/settings\n"); time.sleep(3); v.key('meta_l','comma'); time.sleep(3); v.shot(S+'k1.png'); v.key('esc'); time.sleep(1); v.key('meta_l'); time.sleep(2); v.shot(S+'k2.png'); print(v.shell('free -m | sed -n 2p; orb services | grep -c running; cat /etc/os-release | head -2; grep -c BEGIN /etc/ssl/certs/ca-certificates.crt')); v.stop()
