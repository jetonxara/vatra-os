from vm import VM
import time
S='/home/claude/shots/'
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-drive','file=/tmp/data.img,format=raw,if=virtio','-append','console=ttyS0 loglevel=4 orbit.serial'])
print(v.until('›',60)); time.sleep(6)
def t(l,m=200): a=time.time(); r=v.shell(l,m); print('$',l,f'[{time.time()-a:.1f}s]\n'+r[-1500:])
t('orb services; orb log | tail -12')
t('orb update 2>&1 | tr "\\r" "\\n" | grep -v "#"',300)
t('orb find "image viewer"; orb info mousepad; orb info vim; orb info gimp; orb info vlc; orb info firefox; orb info imv; orb info gcc')
t('orb add htop 2>&1 | tr "\\r" "\\n" | tail -5'); t('htop --version; ls -l /usr/bin/htop; orb history; orb log pulseaudio; orb log sound')
t('orb add mousepad 2>&1 | tr "\\r" "\\n" | tail -8',400); t('ls -l /usr/bin/mousepad; ldd /usr/bin/mousepad | grep -i "not found"; orb list; mount | grep live')
v.key('meta_l','ret'); time.sleep(3); v.type('mousepad\n'); time.sleep(9); v.shot(S+'a1.png')
t('orb remove gtk; orb upgrade 2>&1 | tr "\\r" "\\n" | grep -v "#"',300); v.shell('sync'); v.stop()
