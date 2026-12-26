from g import *
from vm import VM
A=['-cdrom','out/vatra-os-0.7.iso','-boot','d']
v=VM(A,mem='3G',card=None if len(sys.argv)<2 else sys.argv[1]); t0=time.time(); import hashlib; last=''
for i in range(60):
    v.shot('/tmp/x.png'); h=open('/tmp/s.ppm','rb').read(); m=hashlib.md5(h).hexdigest()
    if m!=last: subprocess.run(['cp','/tmp/x.png',S+f'o{i:02d}.png']); print(i,round(time.time()-t0,1),h[:15]); v and None
    last=m
v.stop()
