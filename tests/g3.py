from g import *
d=D(); d.go('WAYLAND_DEBUG=1 vatra files',3); print(d.sh('tail -c 3500 /run/user/*/log; p=$(pgrep -f "vatra files"|tail -1); cat /proc/$p/wchan; ls -l /proc/$p/fd; cat /proc/$p/status | grep -E "State|ctxt"; cat /proc/$p/stat')); d.stop()
