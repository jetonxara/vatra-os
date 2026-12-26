from g import *
d=D(); d.pic('w0'); d.click(640,552); time.sleep(1); d.pic('w1'); d.key('ret'); time.sleep(1); d.pic('w2'); d.key('ret'); time.sleep(1);d.pic('w3'); d.key('ret'); time.sleep(1); d.pic('w4'); d.key('esc'); time.sleep(.7); d.user('pkill -f "vatra welcome"')
for i in range(11): d.say(f'settings {i}',1.4); d.pic(f'set{i}')
d.key('esc'); time.sleep(.5); d.stop(); d.sheet('m12.jpg',4,960)
