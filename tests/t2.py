from vm import VM
import time,sys
A=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-drive','file=out/vatra-os-0.7.iso,media=cdrom,if=none,id=cd','-device','virtio-scsi-pci','-device','scsi-cd,drive=cd','-drive','file=/tmp/data.img,format=raw,if=virtio','-append','console=ttyS0 loglevel=4 orbit.serial']
def boot():
    v=VM(A); ok=v.until('›',60); 
    if not ok: print(v.out[-600:]); v.shot('/home/claude/shots/v1.png'); v.stop(); sys.exit('no shell')
    return v
def p(t,x): print('##',t); print(x.strip()[-1700:]); 
v=boot()
p('system',v.shell('sleep 6; orb log; orb services; uname -r; free -m | sed -n 2,3p; ip -br a; cat /run/resolv.conf; ls -la /home/orbit'))
p('list',v.shell('orb list; orb check; orb available'))
p('python before',v.shell('python3 -V; git --version'))
p('add python',v.shell('orb add python; orb add git; python3 -V; git --version; orb history; orb diff 1 3'))
n=len(v.out); t=time.time(); v.s.sendall(b'orb use 1 --now\n'); v.until('zzz',2)
ok=False
while time.time()-t<60 and not ok: v.read(.2); ok='›' in v.out[n+30:]
print('soft change took',round(time.time()-t,1),'s'); 
p('after',v.shell('sleep 6; cat /run/orbit/generation; python3 -c "print(sum(range(10)))"; git --version; orb log | tail -12; orb services'))
v.shot('/home/claude/shots/v2.png')
p('remove base refused',v.shell('orb remove base; orb add nothing; orb use 77'))
p('back',v.shell('orb back; cat /run/orbit/data/orbit/choice; orb use 3; sync'))
# damage a package in generation 4 and see whether the machine saves itself
p('break it',v.shell('cp /run/orbit/media/orbit/store/fillo-* /tmp/; cd /tmp; F=$(ls fillo-*.orb); mkdir -p x; echo hi > x/hello; orb pack x broken 1; orb add broken-1-*.orb; B=$(ls /run/orbit/data/orbit/store/broken*); echo damage >> $B; orb check; cat /run/orbit/data/orbit/choice; sync'))
v.stop()
v=boot(); p('started after damage',v.shell('sleep 5; orb log | head -20; cat /run/orbit/generation; orb history')); v.stop()
