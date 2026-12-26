from vm import VM
import time,sys
S='/home/claude/shots/'
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-drive','file=/tmp/data.img,format=raw,if=virtio','-append','console=ttyS0 loglevel=4 orbit.serial'],mem='3G')
print(v.until('›',60)); time.sleep(9)
v.type('nono12\n'); time.sleep(4); v.type('orbit123\n'); time.sleep(3); v.shot(S+'f1.png')
print(v.shell('ps aux | grep -c defunct; orb add x11 2>&1 | tail -1; orb add x11-apps 2>&1 | tail -1; orb add imv 2>&1 | tail -1',250)); time.sleep(3)
v.key('meta_l','ret'); time.sleep(3); v.type('xeyes & xcalc &\n'); time.sleep(12); v.shot(S+'f2.png'); 
v.type('imv /usr/share/orbit/walls\n'); time.sleep(8); v.shot(S+'f3.png')
print(v.shell('orb log desktop | grep -viE "wayland.c|compose|libinput" | tail; ps aux | grep Xwayland | head -2'))
v.key('meta_l','3'); time.sleep(1); [v.key('meta_l','g') for _ in range(4)]; v.key('meta_l','ret'); time.sleep(3)
v.cmd('input-send-event',events=[{'type':'key','data':{'down':True,'key':{'type':'qcode','data':'meta_l'}}}]); v.move(600,350); v.button(True); [v.move(x,350) for x in (700,900,1279)]; time.sleep(.6); v.shot(S+'f4.png'); v.button(False); v.cmd('input-send-event',events=[{'type':'key','data':{'down':False,'key':{'type':'qcode','data':'meta_l'}}}]); time.sleep(1)
v.key('print'); time.sleep(4); v.shot(S+'f5.png'); print(v.shell('ls -la /home/orbit/Pictures; pgrep -a pulse'))
v.key('meta_l','comma'); time.sleep(3); [v.key('tab') for _ in range(7)]; time.sleep(2); v.shot(S+'f6.png')
v.shell('sync'); v.stop()
