from g import *
d=D(size=(1600,900)); d.key('esc'); cfg='~/.config/orbit/settings'
d.user('mkdir -p ~/.config/orbit; echo "interface-size 150" >> '+cfg); time.sleep(2)
d.go('vatra files',2.5); d.go('foot',3); d.user('vatra style use Dock'); time.sleep(1.5); d.pic('f-dock150'); d.key('meta_l'); time.sleep(1.2); d.pic('f-l150'); d.key('esc'); time.sleep(.5)
d.say('settings 11',1.5); d.pic('f-set150'); d.key('esc')
d.user('sed -i "s/^interface-size.*/interface-size 100/" '+cfg); time.sleep(1.5)
d.user('echo "dock-hides 1" >> '+cfg); time.sleep(1.5); d.move(800,400); time.sleep(1.5); d.pic('f-hidden'); d.move(800,899); time.sleep(1.5); d.pic('f-shown'); d.user('sed -i /dock-hides/d '+cfg)
# corner, quiet, command keys, shortcuts
d.user('echo "corner-top-left overview" >> '+cfg); time.sleep(1); d.move(400,400); d.move(0,0); time.sleep(1.2); d.pic('f-corner'); d.key('esc'); d.move(500,500)
d.user('echo "command-keys 1" >> '+cfg); time.sleep(1); d.go('vatra edit ~/k.txt',2.5); d.type('kopie '); d.key('meta_l','a'); time.sleep(.3); d.key('meta_l','c'); time.sleep(.3); d.key('right') ; d.key('end'); d.key('meta_l','v'); d.key('meta_l','v'); time.sleep(.5); d.key('meta_l','s'); time.sleep(.8); r=d.user('cat ~/k.txt'); check('Super like Ctrl', r.count('kopie')>=2, r); d.user('sed -i /command-keys/d '+cfg); d.user('pkill -x vatra')
# reminder
d.user('vatra days add "tea in 1 minute"'); d.go('vatra files',1); time.sleep(75); d.pic('f-remind'); r=d.user('cat ~/.config/orbit/.days-told'); check('reminder looked at the clock', r.strip().isdigit(), r)
# switching with pictures: hold alt
d.go('vatra calc',2); d.cmd('input-send-event',events=[{'type':'key','data':{'down':True,'key':{'type':'qcode','data':'alt'}}}]); d.key('tab'); time.sleep(.8); d.pic('f-alt'); d.cmd('input-send-event',events=[{'type':'key','data':{'down':False,'key':{'type':'qcode','data':'alt'}}}])
# own style
d.user('vatra style keep Mine; vatra style out Mine; vatra style use Vatra; vatra style in ~/Documents/Mine.vatra-style; vatra style use Mine'); time.sleep(1); check('own style comes back','bar-style 1' in d.user('cat '+cfg))
# terminal
d.user('pkill -x vatra; mkdir -p ~/g/.git; echo "ref: refs/heads/main" > ~/g/.git/HEAD'); d.go('foot',3); d.type('cd g\necho first\n'); d.key('ctrl','r'); time.sleep(1.5); d.pic('f-term')
print(OK, d.sh('ps -o rss,args -C orbit-desk')); d.stop(); d.sheet('u5.jpg',3,1000)
