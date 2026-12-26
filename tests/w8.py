from g import *
d=D(mem='3G',size=(1920,1080)); d.key('esc'); print(d.sh('orb add mousepad 2>&1 | tail -1',200)); d.user('mkdir -p ~/.config/orbit; echo "interface-size 150" >> ~/.config/orbit/settings'); time.sleep(2)
d.key('meta_l'); time.sleep(1); d.type('mousep'); time.sleep(1); d.key('ret'); time.sleep(6); d.key('meta_l','e'); time.sleep(3); d.pic('sc'); d.stop()
