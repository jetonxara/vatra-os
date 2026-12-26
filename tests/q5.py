from g import *
# quick search for faults: windows, mouse, files, terminal, store without network list, restart, VirtualBox button
d=D(mem='3G',size=(1600,900)); d.key('esc'); w=d.wins(); check('Esc leaves Welcome','vatra-welcome' not in w,list(w))
w and d.click(w['vatra-welcome']['x']+w['vatra-welcome']['w']-18,w['vatra-welcome']['y']+14) if 'vatra-welcome' in w else 0; time.sleep(1)
for n in ('calc','monitor','help','zone'): d.go('vatra '+n,2); w=d.wins(); v=w.get('vatra-'+n) or {}; check(n+' floats','floating' in v.get('is_',[]),v); d.key('meta_l','q'); time.sleep(.6)
d.user('mkdir -p ~/.config/orbit; echo "bind Super+b vatra calc" >> ~/.config/orbit/settings'); time.sleep(1); d.key('meta_l','b'); time.sleep(2); check('own shortcut',any('calc' in k for k in d.wins()),d.wins()); d.key('meta_l','q')
print(d.user('xdg-open --version; which xdg-open xdg-mime xdg-settings gsettings; echo hi | wl-copy; wl-paste; ls ~; locale; echo $LANG $EDITOR $BROWSER; nano --version|head -1; man ls | head -2; curl --version | head -1; wget --version | head -1; unzip -v | head -1; zip -v | head -1; ping -c1 -W2 10.0.2.2 | tail -2; ssh -V; lsusb | head -2; file /bin/ls | cut -c1-60; 7z 2>&1| head -2; tar --version | head -1; python3 -V; gcc --version | head -1'))
print(d.sh('mount | grep -v "loop\|proc\|sys\|cgroup" | head; modinfo vboxsf 2>&1 | head -1; ls /media /mnt; cat /proc/filesystems | grep -i vbox'))
d.go('foot',2); f=d.p.poll(); d.cmd('system_powerdown'); time.sleep(3); d.pic('s-power'); d.cmd('system_powerdown'); time.sleep(12); check('power button twice turns off', d.p.poll() is not None)
try: d.stop()
except Exception as e: print('off')
print(OK)
