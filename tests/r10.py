from g import *
import time as T
d=D(); d.sh('(sleep 0; exec 3<>/dev/null) ; true'); print(d.sh('orb history; date'))
t=T.time(); d.p.stdin.write(b'orb restart-machine\n') if hasattr(d,'p') else d.sh('orb restart-machine',3); 
