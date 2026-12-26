# puts freshly made programs into the running machine without a new ISO
from g import *
import http.server, threading, socketserver, os, functools
class Q(http.server.SimpleHTTPRequestHandler):
    def log_message(s,*a): pass
def serve(p=8099):
    socketserver.TCPServer.allow_reuse_address=True; h=socketserver.ThreadingTCPServer(('127.0.0.1',p),functools.partial(Q,directory='/home/claude/orbit/src')); threading.Thread(target=h.serve_forever,daemon=True).start()
def fresh(**k):
    try: serve()
    except OSError: pass
    d=D(**k); d.sh('cd /tmp; for i in 1 2 3 4 5; do curl -sf http://10.0.2.2:8099/desk/orbit-desk -o od && break; sleep 2; done; curl -sf http://10.0.2.2:8099/apps/vatra -o va; for f in handbook commands signs; do curl -sf http://10.0.2.2:8099/files/ask/$f -o ask-$f; done; chmod 755 od va; ls -la od va; mount --bind od /usr/bin/orbit-desk; mount --bind va /usr/bin/vatra; for f in handbook commands signs; do mount --bind ask-$f /usr/share/orbit/ask/$f; done; for l in copies checkup safety box vault firewall; do curl -sf http://10.0.2.2:8099/files/lib/$l -o l-$l && chmod 755 l-$l && mount --bind l-$l /usr/lib/orbit/$l; done; curl -sf http://10.0.2.2:8099/files/etc/bash.bashrc -o brc && mount --bind brc /etc/bash.bashrc',90); d.sh('orb restart desktop'); time.sleep(9); d.key('esc'); time.sleep(1); 
    if 'vatra-welcome' in d.wins(): d.key('esc'); time.sleep(1)
    return d
