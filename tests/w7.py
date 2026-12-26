from g import *
d=D(); d.key('esc'); time.sleep(1); d.go('WAYLAND_DEBUG=1 vatra calc',3); d.type('10%3+\n'); d.type('1/0\n'); time.sleep(3); d.pic('k1'); print(d.user('tail -30 $XDG_RUNTIME_DIR/log')); d.stop()
