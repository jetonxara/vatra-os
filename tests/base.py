"""Speed of an ISO in the same virtual machine: python3 base.py ISO BOOTDIR"""
from vm import VM
import time,sys,re
iso,boot=sys.argv[1:3]; rs=[]
for i in range(3):
    v=VM(['-kernel',boot+'/orbit','-initrd',boot+'/first','-cdrom',iso,'-append','console=ttyS0 loglevel=4 orbit.serial']); v.until('›',60); time.sleep(20)
    log=v.shell('orb log'); up=float(re.search(r'\[ *([\d.]+)\] \w+: desktop is up',log)[1])
    m=v.shell("free -m | awk '/Mem/{print $3}'; A=$(awk '/^cpu /{print $5+$6, $2+$3+$4+$5+$6+$7+$8}' /proc/stat); sleep 10; B=$(awk '/^cpu /{print $5+$6, $2+$3+$4+$5+$6+$7+$8}' /proc/stat); echo $A $B | awk '{print 100-100*($3-$1)/($4-$2)}'; ps -o rss= -C orbit-desk").split()
    rs.append((up,*map(float,m[:3]))); v.stop()
print(iso.split('/')[-1],'desktop up s, memory MB, idle cpu %, orbit-desk kB'); [print('  ',r) for r in rs]; print('   middle', [sorted(x)[1] for x in zip(*rs)])
