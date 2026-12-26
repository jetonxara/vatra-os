from base3 import *
d=fresh(); d.say('layouts 4')
def q(): d.user('pkill -x vatra; true'); time.sleep(.6)
# firewall
d.sh('/usr/lib/orbit/firewall allow tcp 8000 Test page; /usr/lib/orbit/firewall allow udp 5000-5010 Range'); r=d.sh('iptables-legacy -S; cat /etc/vatra/firewall'); check('firewall opens ports','--dport 8000' in r and '5000:5010' in r, r)
r=d.sh('/usr/lib/orbit/firewall allow tcp "22; reboot" x; /usr/lib/orbit/firewall allow tcp 99999 x; cat /etc/vatra/firewall'); check('firewall refuses nonsense','reboot' not in r.split('allow udp')[-1] and '99999 x' not in r, r)
d.sh('/usr/lib/orbit/firewall forget tcp 8000'); check('firewall closes','8000' not in d.sh('iptables-legacy -S'))
r=d.user('/usr/lib/orbit/firewall off'); check('firewall needs rights','Try' in r, r)
# box
d.user('mkdir -p ~/.ssh; echo geheim > ~/Documents/s.txt; mkdir -p ~/Downloads; echo dl > ~/Downloads/d.txt')
r=d.user('box sh -c "ls -a ~; cat ~/Documents/s.txt; ls /run; ls /run/orbit; id; cat /proc/net/dev | wc -l; curl -sm 3 http://10.0.2.2:8099/ | head -1; touch /usr/x; echo end"'); print(r); check('box hides files','geheim' not in r and 'end' in r, r); check('box has no network','DOCTYPE' not in r)
r=d.user('box --net --downloads sh -c "cat ~/Downloads/d.txt; curl -sm 5 http://10.0.2.2:8099/ | head -1"'); check('box with net and downloads','dl' in r and 'DOCTYPE' in r, r)
r=d.user('box grim /tmp/x.png; box sh -c "echo x | wl-copy"; box --name t sh -c "echo secret | wl-paste"; true'); print('screen from a box:', r); check('box cannot take pictures of the screen','screencopy' in r or 'support' in r, r)
d.go('box foot',3); w=d.wins(); check('window from a box', any(k.startswith('foot') for k in w), str(w)); d.pic('c-box'); d.user('pkill foot')
# vault
r=d.user('printf "lange geheime worte\\n" | /usr/lib/orbit/vault make; echo plain > ~/Private/a.txt; /usr/lib/orbit/vault state; /usr/lib/orbit/vault close; /usr/lib/orbit/vault state; ls ~/Private; grep -r plain ~/.local/share/vatra/private; printf "falsch falsch\\n" | /usr/lib/orbit/vault open; printf "lange geheime worte\\n" | /usr/lib/orbit/vault open; cat ~/Private/a.txt',90); print(r); check('private folder', 'open' in r and 'closed' in r and 'not the password' in r and r.strip().endswith('plain'), r)
r=d.user('printf "lange geheime worte\\nneue geheime worte\\n" | /usr/lib/orbit/vault password; /usr/lib/orbit/vault close; printf "lange geheime worte\\nneue geheime worte\\n" | /usr/lib/orbit/vault password; printf "neue geheime worte\\n" | /usr/lib/orbit/vault open',90); check('password of the vault changes', 'Changed' in r and r.strip().endswith('Open'), r)
# waits
d.sh('printf "abcdef\\n" | orbit-password --from-input'); t=time.time(); r=d.user('for i in 1 2 3 4 5 6; do s=$(date +%s); printf "falsch" | orbit-check; echo $? $(($(date +%s)-s)); done; s=$(date +%s); printf abcdef | orbit-check; echo right $? $(($(date +%s)-s)); printf falsch | orbit-check; cat /run/orbit/guess-log | wc -l',120); print(r); check('waits grow','right 0 0' in r or 'right 0 1' in r, r)
d.key('meta_l','l'); time.sleep(1.5); check('locking closes the vault','closed' in d.user('/usr/lib/orbit/vault state')); d.type('abcdef\n'); time.sleep(2); d.sh('printf "\\n" | orbit-password --from-input')
r=d.user('vatra checkup safety --text',120); print(r)
# learning in the window
d.go('vatra ask',3); d.type('where are my stickers\n'); time.sleep(1); d.type('remember that my server is 192.168.1.20\n'); time.sleep(1); d.type('what is the address of my server\n'); time.sleep(1); d.type('what does jq do\n'); time.sleep(3); d.pic('c-ask'); q()
d.go('vatra ask how do i make everything louder',3); w=d.wins()['vatra-ask']; d.pic('c-ask2'); d.click(w['x']+w['w']-58,w['y']+0+230); time.sleep(1); d.pic('c-wrong'); q(); print(d.user('ask --learned; ask --study tree; ask how do i limit depth with tree'))
d.go('vatra ask --learned',3); d.pic('c-known'); q()
d.go('vatra firewall',2.5); d.pic('c-fw'); q(); d.go('vatra vault',2.5); d.pic('c-va'); q(); d.go('vatra view --draw /usr/share/orbit/walls/Hearth.png',3); d.pic('c-draw'); q()
print(OK, d.sh('cat /run/user/1000/log')); d.stop(); d.sheet('u4.jpg',3,800)
