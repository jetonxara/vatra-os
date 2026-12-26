from vm import VM
import time,sys
S='/home/claude/shots/'
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-drive','file=/tmp/data.img,format=raw,if=virtio','-append','console=ttyS0 loglevel=4 orbit.serial'],mem='3G')
print(v.until('›',60)); time.sleep(8)
print(v.shell('orb history; orb log | head -8; htop --version'))
v.key('meta_l','ret'); time.sleep(3); v.key('meta_l','ret'); time.sleep(3); v.key('meta_l','ret'); time.sleep(3)
f='/home/orbit/.config/orbit/settings'
v.shell(f"printf 'theme 1\\naccent 3b7dd8\\nwallpaper 5 Ridges.png\\nbar-at-bottom 1\\nbar-title 1\\nclock-seconds 1\\nterminal-solid 85\\nbind Super+b foot -T Mine\\n' > {f}; chown orbit:orbit {f}"); time.sleep(2)
v.key('meta_l','g'); v.key('meta_l','g'); time.sleep(2); v.shot(S+'d1.png')   # grid, dark
v.key('meta_l','g'); v.key('meta_l','g'); time.sleep(2)                       # free
v.key('meta_l','b'); time.sleep(4); v.shot(S+'d2.png')
# drag the active window to the left edge
print(v.shell("grep -c . "+f))
v.key('meta_l'); time.sleep(1.5); v.type('paint'); time.sleep(1); v.shot(S+'d3.png'); v.key('esc'); v.key('esc'); time.sleep(1)
v.key('meta_l','comma'); time.sleep(3); v.click(640,176); time.sleep(1); v.shot(S+'d4.png'); v.key('esc'); time.sleep(1)
print(v.shell('cat '+f))
print(v.shell('orb add mousepad; ls /usr/bin/Xwayland; orb add x11; ls -l /usr/bin/Xwayland; orb add x11-apps 2>&1 | tail -2',200)); time.sleep(3)
v.key('meta_l','2'); time.sleep(2); v.key('meta_l','ret'); time.sleep(3); v.type('mousepad & xeyes & xcalc &\n'); time.sleep(16); v.shot(S+'d5.png')
print(v.shell('orb log desktop | grep -viE "wayland.c|compose" | tail -12'))
v.stop()
