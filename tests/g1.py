import time
from vm import VM
S='/home/claude/shots/'
src=open('vmb.py').read().replace("'-vga', 'vmware'","'-vga', 'std'"); ns={}; exec(src,ns)
v=ns['VM'](['-cdrom','out/vatra-os-0.7.iso','-boot','d']); time.sleep(3.2); v.key('down'); time.sleep(.6); v.shot(S+'n0.png'); v.key('ret')
for i in range(5): time.sleep(1.2); v.shot(S+f'n1{i}.png')
time.sleep(30); v.shot(S+'n2.png'); v.stop()
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-append','console=ttyS0 loglevel=4 orbit.serial'])
print(v.until('›',60)); time.sleep(10); v.shot(S+'n3.png'); print(v.shell('orb services; orb log desktop | tail; orb log window-size; free -m | sed -n 2p; ps aux | grep -c vatra'))
v.key('esc'); time.sleep(1.5); v.shot(S+'n4.png')
v.key('meta_l','e'); time.sleep(3); v.key('meta_l','ret'); time.sleep(3); v.shot(S+'n5.png')
v.key('meta_l'); time.sleep(2); v.shot(S+'n6.png'); v.key('esc'); time.sleep(.6); v.key('meta_l','a'); time.sleep(2.5); v.shot(S+'n7.png'); print(v.shell('orb log desktop | grep -v foot | tail -15')); v.stop()
