from g import *
import os
os.path.exists('/tmp/e.img') and os.unlink('/tmp/e.img'); os.system('truncate -s 12G /tmp/e.img; mkfs.ext4 -q -L ORBIT-DATA /tmp/e.img')
srv=subprocess.Popen(['python3','-m','http.server','8099','-d','/tmp/moz'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
d=D(['-drive','file=/tmp/e.img,format=raw,if=virtio'],mem='4G'); d.key('esc'); d.user('mkdir -p ~/.config/orbit; echo "motion 0" >> ~/.config/orbit/settings')
print(d.sh('grep -c BEGIN /etc/ssl/certs/ca-certificates.crt'))
import re
picks=re.findall(r'\{"([^"]+)", "([^"]+)"',open('src/apps/picks.h').read()); print([p[0] for p in picks])
res={}
for id,name in picks:
    if id in ('firefox',): continue
    r=d.sh(f'orb add {id} 2>&1 | tail -1',500); print(id,'|',r[-150:],flush=True)
    if 'ready' not in r: res[id]='no: '+r[-200:]; continue
    run=d.sh(f"grep -l . /usr/share/applications/*.desktop 2>/dev/null | xargs grep -l -i '{id.split('-')[0]}' | head -1 | xargs grep -m1 ^Exec= | cut -c6- | sed 's/ %.//g'")
    print('  run:',run)
    if run.strip():
        d.go(run,14); w=d.wins(); print('  ',{k:(v['w'],v['h'],v['title']) for k,v in w.items()}); d.pic('pk-'+id); print('  ',d.user('tail -2 $XDG_RUNTIME_DIR/log')[-300:]); res[id]=list(w); d.user('kill $(cat /proc/[0-9]*/stat | awk "\\$7==0 && \\$1>300 {print \\$1}") 2>/dev/null'); d.sh('for p in $(ls /proc | grep -E "^[0-9]+$"); do u=$(stat -c %u /proc/$p 2>/dev/null); c=$(cat /proc/$p/comm 2>/dev/null); [ "$u" = 1000 ] && case $c in orbit-desk|vatra|pulseaudio|dbus-daemon|bash|Xwayland|sh) ;; *) kill -9 $p;; esac; done'); time.sleep(2)
print(res); d.stop(); srv.kill(); d.sheet('m14.jpg',3,800)
