from vm import VM
import time
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-cdrom','out/vatra-os-0.7.iso','-append','console=ttyS0 loglevel=4 orbit.serial'])
v.until('›',60); time.sleep(6); v.shell('orb add gtk'); v.s.sendall(b'orb use 2 --now\n'); time.sleep(15); v.read(1)
print(v.shell('for f in sans-serif serif monospace system-ui Arial emoji; do fc-match $f; done; fc-list | wc -l; ls -ld --time-style=full-iso /usr/share/fonts /usr/share/fonts/truetype /var/cache/fontconfig; ls /var/cache/fontconfig ~/.cache/fontconfig'))
v.s.sendall(b'orb use 1 --now\n'); time.sleep(15); v.read(1)
print(v.shell('fc-list | wc -l; time fc-match serif; ls ~/.cache/fontconfig'))
#print(v.shell('fc-cache -f; fc-list | wc -l; for f in sans-serif serif monospace system-ui Arial emoji; do fc-match $f; done'))

v.stop()
