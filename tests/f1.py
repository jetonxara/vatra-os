from g import *
P='design/screens/'
def shot(d,n): d.shot(P+n+'.png')
import os; os.makedirs(P,exist_ok=True)
d=D(mem='3G',size=(1920,1080)); d.user('mkdir -p ~/.config/orbit; pkill -f "vatra welcome"; for i in 1 2 3; do echo "Notes, page $i" > ~/Documents/notes-$i.txt; done; cp /usr/share/orbit/walls/*.png ~/Pictures/; cp /usr/share/orbit/licences/common/GPL-3 ~/Documents/licence.txt'); d.key('esc'); time.sleep(6); d.user('pkill -f "vatra welcome"'); time.sleep(2); shot(d,'01-desktop')
d.go('vatra files ~/Pictures',3); d.go('vatra monitor',3); d.go('foot',2); d.type('orb list\n'); time.sleep(2); w=d.wins(); print(w); shot(d,'02-tiled')
d.user('pkill -f "vatra monitor"; pkill foot'); time.sleep(1); d.key('meta_l','v'); d.go('vatra calc',2.5); d.key('meta_l','v'); time.sleep(.5); d.go('vatra edit ~/Documents/licence.txt',3); d.key('meta_l','v'); time.sleep(.6)
w=d.wins(); c=w['vatra-calc']; d.drag(c['x']+100,c['y']+16,1500,140); e=d.wins()['vatra-edit']; d.drag(e['x']+100,e['y']+16,700,330); time.sleep(.6); shot(d,'03-floating')
d.cmd('input-send-event',events=[{'type':'key','data':{'down':True,'key':{'type':'qcode','data':'alt'}}}]); d.key('tab'); time.sleep(.5); shot(d,'04-alt-tab'); d.cmd('input-send-event',events=[{'type':'key','data':{'down':False,'key':{'type':'qcode','data':'alt'}}}]); time.sleep(.5)
d.key('meta_l','shift','2'); time.sleep(.6); d.key('meta_l','tab'); time.sleep(1); shot(d,'05-workspaces'); d.key('esc'); time.sleep(.5); d.key('meta_l'); time.sleep(1); shot(d,'06-launcher'); d.key('esc'); time.sleep(.5)
d.say('area'); d.drag(100,100,900,600); time.sleep(1.2); d.key('meta_l','a'); time.sleep(1.5); shot(d,'07-side-panel'); d.key('esc'); time.sleep(.5)
d.say('settings 0',1.5); shot(d,'08-settings-look'); d.key('esc'); time.sleep(.5); d.user('echo "theme 1" >> ~/.config/orbit/settings'); time.sleep(1.5); shot(d,'09-dark')
d.key('meta_l','3'); time.sleep(.6); d.go('vatra about',2.5); shot(d,'10-about'); d.user('pkill -f "vatra about"'); d.go('vatra install',2.5); shot(d,'11-installer'); d.user('pkill -f "vatra install"'); d.go('vatra help',2.5); shot(d,'12-help'); d.user('pkill -f "vatra help"')
print(d.sh('orb update 2>&1 | tail -1; orb add htop git mousepad 2>&1 | grep -c ready; orb remove htop | tail -1',300)); d.go('vatra store history',3); shot(d,'13-store-timeline'); d.user('pkill -f "vatra store"'); d.go('vatra store',3); shot(d,'14-store'); 
d.key('meta_l','l'); time.sleep(1.5); shot(d,'15-lock'); d.stop()
from vm import VM
v=VM(['-cdrom','out/vatra-os-0.7.iso','-boot','d'],mem='2G'); time.sleep(2.2); v.shot(P+'16-start-menu.png'); v.key('ret')
for i in range(40):
    time.sleep(.35); v.shot('/tmp/x.png'); m=float(subprocess.run(['convert','/tmp/x.png','-crop','300x300+490+250','-format','%[mean]','info:'],capture_output=True,text=True).stdout)
    if 7000<m<20000: subprocess.run(['cp','/tmp/x.png',P+'17-splash.png']); print('splash',i,m); break
v.stop()
