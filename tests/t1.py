from vm import VM
import os,sys,time
D='/tmp/data.img'
if not os.path.exists(D): os.system(f'truncate -s 1G {D} && mkfs.ext4 -q -L ORBIT-DATA {D}')
v=VM(['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial '+' '.join(sys.argv[1:]),'-drive','file=out/vatra-os-0.7.iso,media=cdrom,if=none,id=cd','-device','virtio-scsi-pci','-device','scsi-cd,drive=cd','-drive',f'file={D},format=raw,if=virtio'])
ok=v.until("›",45);print('shell',ok,round(time.time()-v.t,1),'s');print(v.out[-1500:] if not ok else '')
if not ok: v.key('meta_l','ret'); time.sleep(6); v.type('orb log serial; tail -5 /run/orbit/log/init\n'); time.sleep(3); v.shot('/home/claude/shots/v1.png'); v.stop(); sys.exit()
print(v.shell('orb log; orb services; uname -a; free -m | head -2; id; ip -br a; dmesg | grep -iE "panic|oops|error|fail" | head'))
time.sleep(4);v.shot('/home/claude/shots/v1.png');print(v.shell('cat /run/orbit/log/desktop /run/orbit/log/udev | head -20; curl -sI -m 5 http://10.0.2.2 | head -1'))
v.stop()
