from vm import VM
import time,sys,os
uefi=len(sys.argv)>1
if uefi: os.system('cp /usr/share/OVMF/OVMF_VARS_4M.fd /tmp/vars.fd')
v=VM(['-cdrom','out/vatra-os-0.7.iso','-boot','d']+(['-drive','if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd','-drive','if=pflash,format=raw,file=/tmp/vars.fd'] if uefi else []))
S='/home/claude/shots/'
time.sleep(4 if not uefi else 12); v.shot(S+'g0.png'); time.sleep(26 if not uefi else 32); v.shot(S+('u1.png' if uefi else 'g1.png'))
if uefi: v.stop(); sys.exit()
v.key('meta_l'); time.sleep(1.5); v.shot(S+'g2.png')
v.type('mon'); time.sleep(.8); v.shot(S+'g3.png'); v.key('ret'); time.sleep(4)
v.key('meta_l'); time.sleep(1); v.type('fil'); v.key('ret'); time.sleep(3)
v.type('per i ne rangu(3): printo("Tung", i)\n'); time.sleep(1)
v.key('meta_l','ret'); time.sleep(2.5); v.type('orb list\n'); time.sleep(1.5); v.shot(S+'g4.png')
v.key('meta_l','2'); time.sleep(2); v.key('alt','spc'); time.sleep(.6); v.type('12*(3+4)/2'); time.sleep(.6); v.shot(S+'g5.png'); v.key('esc'); v.key('esc'); 
v.key('meta_l','1'); time.sleep(1); v.click(1252,68); time.sleep(1.5); v.shot(S+'g6.png'); v.stop()
