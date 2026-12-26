from base3 import *
d=fresh(); d.go('vatra welcome',3); d.key('ret'); time.sleep(.5); d.key('ret'); time.sleep(.5); d.key('ret'); time.sleep(.8); d.pic('w1'); w=d.wins()['vatra-welcome']; d.click(w['x']+430,w['y']+34+150); time.sleep(2); d.pic('w2'); d.stop(); d.sheet('u8.jpg',2,800)
