from g import *
d=D(mem='3G',size=(1600,900)); time.sleep(1); d.key('esc'); time.sleep(.6); d.key('meta_l','q') if d.wins() else 0; time.sleep(.6)
rd=lambda p: d.user('cat '+p); ls=lambda p: d.user(f'QUOTING_STYLE=literal ls -A1 {p}').splitlines(); cfg='~/.config/orbit/settings'
# a floating window stays above a tiled one that comes later
d.go('vatra calc',2); d.go('foot',2.5); a=d.wins()['vatra-calc']; d.shot(S+'t.png'); px=subprocess.run(['convert',S+'t.png','-format','%%[pixel:p{%d,%d}]'%(a['x']+60,a['y']+90),'info:'],capture_output=True,text=True).stdout; check('floating above tiled', '244' in px or '24' in px and '(2' in px, px); d.pic('D-above'); d.user('pkill -f "vatra calc"; pkill foot'); time.sleep(.8)
# archives
d.user('cd ~/Documents; mkdir -p in/deep; echo one > in/a.txt; echo two > "in/deep/b c.txt"; zip -qr "my pack.zip" in; tar czf t.tar.gz in; rm -r in'); d.go('vatra files ~/Documents',2.5); d.key('esc'); d.type('my'); time.sleep(.4); d.key('ret'); time.sleep(2); l=ls('~/Documents'); print(l); check('a zip unpacks into its own folder', 'my pack' in l and 'two' in d.user('cat "$HOME/Documents/my pack/in/deep/b c.txt"')); d.key('esc'); d.type('t.t'); time.sleep(.4); d.key('ret'); time.sleep(2); check('tar.gz too','t' in ls('~/Documents'),ls('~/Documents')); d.pic('D-files')
d.key('esc'); d.type('my'); time.sleep(.3); w=d.wins(); d.user('pkill -f "vatra files"'); time.sleep(.6)
# what was copied before
d.user('echo -n first text | wl-copy; sleep .6; printf "second\\nwith two lines" | wl-copy; sleep .8'); print(ls('/run/user/1000/clips')); check('two are remembered',len(ls('/run/user/1000/clips'))==2); d.key('meta_l','shift','v'); time.sleep(2); d.pic('D-clips'); d.type('first'); time.sleep(.4); d.key('ret'); time.sleep(1.2); check('the older one is back', d.user('wl-paste')=='first text', d.user('wl-paste'))
# launcher: files, question
d.user('echo x > "$HOME/Documents/Tax letter 2026.txt"'); time.sleep(.3); d.key('meta_l'); time.sleep(1); d.type('tax l'); time.sleep(1); d.pic('D-find'); d.key('ret'); time.sleep(2.5); check('a file opens from the launcher',any('edit' in k for k in d.wins()),d.wins()); d.key('meta_l','q'); time.sleep(.6)
# own shortcut from start to end
d.go('vatra bind',2.5); d.type('calc'); time.sleep(.4); d.key('ret'); time.sleep(1.5); d.pic('D-bind'); t=rd(cfg); check('the new shortcut waits for keys','bind none vatra calc' in t,t)
W=840; 
import re
d.shot(S+'t.png'); d.key('down'); 
for i in range(75): d.key("down")
d.pic('D-bind2')
# the row before the last one is ours: go up from Add
d.key('up'); d.key('up'); d.key('ret'); time.sleep(.3); d.key('meta_l','b'); time.sleep(.6); t=rd(cfg); check('and gets them','bind Super+b vatra calc' in t,t); d.pic('D-bind3'); d.key('esc'); time.sleep(.4); d.key('meta_l','b'); time.sleep(2); check('and they work','vatra-calc' in d.wins(),d.wins()); d.key('meta_l','q'); time.sleep(.5)
# a file of the system, saved from the Editor
d.go('vatra edit /etc/hostname',2.5); d.key('ctrl','a'); d.type('hearth'); d.key('ctrl','s'); time.sleep(.8); d.pic('D-root'); d.key('ret'); time.sleep(2.5); check('system file saved with rights','hearth' in rd('/etc/hostname'),rd('/etc/hostname')); d.pic('D-root2'); d.key('meta_l','q'); time.sleep(.6)
# assistant does things
print(d.user('ask turn on dark mode; ask set volume to 35; ask timer 6 seconds; ask open calculator')); time.sleep(3); check('dark now','theme 1' in rd(cfg)); check('calculator opened','vatra-calc' in d.wins(),d.wins()); d.pic('D-dark'); time.sleep(6); d.pic('D-timer'); d.user('pkill -f "vatra calc"')
# volume key shows, warm light, a line in the terminal
d.user('echo "warm 40" >> ~/.config/orbit/settings; echo "warm-evening-only 0" >> ~/.config/orbit/settings'); time.sleep(1); d.key('volumeup'); time.sleep(.9); d.pic('D-warm'); d.click(700,500); d.user('sed -i /warm/d ~/.config/orbit/settings'); time.sleep(.8)
d.go('vatra terminal /usr/lib/orbit/typed "echo it runs > /tmp/ran"',3); d.pic('D-typed'); check('not run by itself','it runs' not in d.sh('cat /tmp/ran 2>&1')); d.key('ret'); time.sleep(1); check('runs after Enter','it runs' in d.sh('cat /tmp/ran 2>&1')); d.type('nosuchthing\n'); time.sleep(.6); d.pic('D-notfound'); d.key('meta_l','q'); time.sleep(.5)
# all settings: copy, anew, back
d.go('vatra settings',2.5); d.user('echo "gap 24" >> ~/.config/orbit/settings'); w=d.wins()['vatra-tool']; d.click(w['x']+90,w['y']+36+126); time.sleep(1); check('a copy in Documents',any(f.startswith('Vatra settings') for f in ls('~/Documents'))); d.click(w['x']+300,w['y']+36+126); time.sleep(.6); d.key('ret'); time.sleep(1); check('begins anew','gap 24' not in rd(cfg) and 'theme 1' not in rd(cfg),rd(cfg)); d.pic('D-anew'); d.click(w['x']+w['w']-80,w['y']+36+158+23+46); time.sleep(.6); d.key('ret'); time.sleep(1); check('comes back','gap 24' in rd(cfg),rd(cfg)); d.pic('D-back')
print(OK, d.sh('orb log desktop | tail -4')); d.stop(); d.sheet('D.jpg',4,800)
