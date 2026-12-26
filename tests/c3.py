from vm import VM
import time,sys
S='/home/claude/shots/'
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-drive','file=/tmp/data.img,format=raw,if=virtio','-append','console=ttyS0 loglevel=4 orbit.serial'],mem='3G')
print(v.until('›',60)); time.sleep(8)
print(v.shell('orb history | tail -2; orb add mousepad 2>&1 | tail -3',200))
v.key('meta_l','ret'); time.sleep(3); v.type('xeyes & xcalc &\n'); time.sleep(14); v.shot(S+'e1.png'); print(v.shell('orb log desktop | grep -viE "wayland.c|compose|libinput" | tail'))
v.key('meta_l','2'); time.sleep(1); [v.key('meta_l','g') for _ in range(4)]; time.sleep(4); v.key('meta_l','ret'); time.sleep(4)
v.move(700,150); 
# find head: window at free default; drag by Super from its middle to the left edge
v.move(600,350); v.cmd('input-send-event',events=[{'type':'key','data':{'down':True,'key':{'type':'qcode','data':'meta_l'}}}]); v.button(True); [v.move(x,350) for x in (500,350,200,60,1)]; time.sleep(.6); v.shot(S+'e2.png'); v.button(False); v.cmd('input-send-event',events=[{'type':'key','data':{'down':False,'key':{'type':'qcode','data':'meta_l'}}}]); time.sleep(1.5); v.shot(S+'e3.png')
v.key('meta_l'); time.sleep(1.5); v.type('gimp'); time.sleep(1.5); v.shot(S+'e4.png'); v.key('esc'); v.key('esc'); time.sleep(1)
v.type('sudo orbit-password\n'); time.sleep(1.5); v.type('orbit123\n'); time.sleep(1); v.type('orbit123\n'); time.sleep(2)
print(v.shell('ls -l /run/orbit/data/orbit/password; cut -c1-6 /run/orbit/data/orbit/password; su -s /bin/sh orbit -c "cat /run/orbit/data/orbit/password; echo nope | orbit-check; echo wrong=\\$?; echo orbit123 | orbit-check; echo right=\\$?" 2>&1 || true'))
v.type('id\nsudo id\n'); time.sleep(1.5); v.type('badbad\n'); time.sleep(2.5); v.type('orbit123\n'); time.sleep(1.5); v.shot(S+'e5.png')
v.key('meta_l','l'); time.sleep(2); v.type('wrong\n'); time.sleep(3); v.shot(S+'e6.png'); v.key('meta_l','ret'); v.type('orbit'); time.sleep(1); v.shot(S+'e7.png'); v.type('123\n'); time.sleep(3); v.shot(S+'e8.png')
v.shell('sync'); v.stop()
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-drive','file=/tmp/data.img,format=raw,if=virtio','-append','console=ttyS0 loglevel=4 orbit.serial'],mem='3G')
v.until('›',60); time.sleep(6); v.shot(S+'e9.png'); v.stop()
