from g import *
d=D(mem='3G'); d.key('esc'); time.sleep(1); print(d.sh('orb add libnotify-bin 2>&1 | tail -1',200))
d.user('(notify-send -a Backup -A open=Open -A later=Later "Backup is ready" "All 214 files were copied." > ~/answer 2>&1 &)'); time.sleep(1.5); d.pic('q-note'); 
d.click(973,137); time.sleep(1); print('answer:', d.user('cat ~/answer')); d.pic('q-note2')
for i in range(3): d.user(f'notify-send -a Test "Message {i}" "Some words to read, long enough to need a second line in the box."')
time.sleep(.5); d.pic('q-three'); d.key('meta_l','a'); time.sleep(1.5); d.pic('q-panel'); d.key('esc'); time.sleep(.5)
d.key('meta_l'); time.sleep(.8); d.type('wall'); time.sleep(.8); d.pic('q-find'); d.key('esc'); time.sleep(.3); d.key('esc'); time.sleep(.5)
d.go('vatra password',2.5); d.type('secret1'); d.key('tab'); d.type('secret1'); time.sleep(.5); d.pic('q-pass'); d.key('ret'); time.sleep(3); d.pic('q-pass2'); print(d.sh('grep orbit /etc/shadow | cut -c1-12')); d.key('esc'); d.user('pkill -f "vatra password"')
d.key('meta_l','l'); time.sleep(1.5); d.type('wrong\n'); time.sleep(3); d.pic('q-wrong'); d.key('meta_l','ret'); time.sleep(1); print(list(d.wins())); d.type('secret1\n'); time.sleep(2.5); d.pic('q-open'); d.key('meta_l','ret'); time.sleep(2); check('unlocked with the password', 'foot' in d.wins(), d.wins())
d.type('sudo id\n'); time.sleep(2.5); d.type('secret1\n'); time.sleep(3); d.pic('q-sudo')
print(d.sh('orb log desktop | grep -v foot | tail -5'))
d.stop(); d.sheet('m13.jpg',3,960)
