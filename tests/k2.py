from g import *
import os
W='/home/claude/k2/'
os.path.exists('/tmp/e2.img') and os.unlink('/tmp/e2.img'); os.system('truncate -s 14G /tmp/e2.img; mkfs.ext4 -q -L ORBIT-DATA /tmp/e2.img')
srv=subprocess.Popen(['python3','-m','http.server','8099','-d','/tmp/moz'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
d=D(['-drive','file=/tmp/e2.img,format=raw,if=virtio','-kernel',W+'boot/orbit','-initrd',W+'boot/first','-cdrom',W+'vatra-os-0.7.iso','-append','console=ttyS0 loglevel=4 orbit.serial'],mem='4G',disk=False); d.key('esc')
KILL='for p in $(ls /proc | grep -E "^[0-9]+$"); do u=$(stat -c %u /proc/$p 2>/dev/null); c=$(cat /proc/$p/comm 2>/dev/null); [ "$u" = 1000 ] && case $c in orbit-desk|vatra|pulseaudio|dbus-daemon|bash|Xwayland|sh) ;; *) kill -9 $p;; esac; done'
def t(id,run,wait):
    r=d.sh(f'orb add {id} 2>&1 | tail -1',900); print(id,'|',r[-160:],flush=True)
    if 'ready' in r and run:
        d.go(run,wait); w=d.wins(); print('  ',{k:(v['w'],v['h'],v['title']) for k,v in w.items()}); d.shot(S+'pk-'+id+'.png'); print('  ',d.user('tail -2 $XDG_RUNTIME_DIR/log')[-300:],flush=True); d.sh(KILL); time.sleep(2)
print(d.sh('orb add git python gcc nodejs vim 2>&1 | tail -3',900)); 
for i in ('git','python','gcc','nodejs','vim'): print(i,d.sh(f'orb add {i} 2>&1 | tail -1',900)[-120:],flush=True)
print(d.user('''cd /tmp; git --version; python3 -c 'print(sum(range(10)))'; printf '#include <stdio.h>\nint main(){puts("compiled on Vatra");}' > a.c; gcc a.c -o a.out 2>&1 | tail -3; ./a.out; echo 'console.log("node", process.version)' > a.js; node a.js; vim --version | head -1''',120))
t('evince','evince',10); t('libreoffice-writer','libreoffice --writer',60); t('vlc','vlc /usr/share/orbit/tone.wav',20); t('audacity','audacity',30); t('thunderbird','thunderbird',20); t('gimp','gimp-2.10',90)
print(d.sh(r"""printf '#!/bin/bash\na=(); for x in "$@"; do x=${x/https:\/\/*mozilla.org/http:\/\/10.0.2.2:8099}; a+=("${x/=https/=http}"); done; exec /usr/bin/curl "${a[@]}"\n' > /usr/local/bin/curl; chmod +x /usr/local/bin/curl; orb add firefox --plain 2>&1 | tail -4; orb list | tail -14; df -h /run/orbit/data | tail -1""",600)); d.stop(); srv.kill()
