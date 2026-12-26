import re,sys,time
src=open('vmb.py').read()
for card in ('vmware','std'):
    ns={}; exec(src.replace("'-vga', 'vmware'",f"'-vga', '{card}'").replace("'pc'","'q35'" if card=='std' else "'pc'"),ns)
    v=ns['VM'](['-cdrom','out/vatra-os-0.7.iso','-boot','d']); time.sleep(3.2)
    v.key('down');v.key('down');v.shot(f'/home/claude/shots/sg-{card}.png');v.key('ret'); time.sleep(30); v.key('meta_l','ret'); time.sleep(4); v.type('orb services\n'); time.sleep(2); v.shot(f'/home/claude/shots/s-{card}.png'); v.stop()
    if card=='std':
        v=ns['VM'](['-cdrom','out/vatra-os-0.7.iso','-boot','d']); time.sleep(36); v.shot('/home/claude/shots/s-std-normal.png'); v.stop()
