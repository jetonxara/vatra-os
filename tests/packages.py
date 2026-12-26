from g import *
# the package system on the freshly installed disk, with small programs from the archive
A=['-device','ahci,id=h','-drive','if=none,id=a,format=raw,file=/tmp/new4.img','-device','ide-hd,drive=a,bus=h.0']; K=['-kernel','out/iso/boot/orbit','-initrd','out/iso/boot/first','-append','console=ttyS0 loglevel=4 orbit.serial orbit.disk']
d=D(A+K,mem='3G',disk=False); st=lambda c,l=200: d.sh(c+'; echo "=$?"',l)
r=st('orb update 2>&1 | tail -1'); check('list fetched and its signature checked','signed by Ubuntu' in r,r)
r=st('orb find cowsay | head -3'); check('search','cowsay' in r,r)
r=st('orb add hello jq 2>&1 | tail -3'); print('  ',r[-200:]); r=st('hello; echo \'{"a":4}\' | jq .a'); check('two programs added and they run','Hello, world' in r and '4' in r,r)
r=st('orb info jq | head -5; orb list | grep -c .'); check('info and list','jq' in r,r)
r=st('orb add no-such-program-xyz'); check('unknown name refused','=0' not in r,r)
r=st('orb remove hello 2>&1 | tail -1; hash -r; command -v hello || echo gone'); check('removed','gone' in r,r); r=st('echo 1 | jq .'); check('the other one stays','1' in r.split('=')[0],r)
r=st('orb history | head -12'); print(r); r=st('orb check 2>&1 | tail -3'); print('  check:',r)
r=st('orb back --now 2>&1 | tail -2; sync'); print('  ',r); r=st('hello'); check('one step back brings hello again','Hello, world' in r,r)
d.stop(); d=D(A+K,mem='3G',disk=False); r=st('hello; echo 5 | jq .; cat /run/orbit/generation'); check('still there after a restart','Hello, world' in r and '5' in r,r)
r=d.user('id -u; sudo -n true && echo sudo-without-password; orb add figlet 2>&1 | tail -1'); print('  as the person:',r)
print(OK); d.stop()
