from g import *
import wave, numpy as np, os
if os.path.exists('/tmp/o.wav'): os.unlink('/tmp/o.wav')
d=D(['-audiodev','wav,id=w,path=/tmp/o.wav',*(['-device','AC97,audiodev=w'] if len(sys.argv)>1 else ['-device','intel-hda','-device','hda-duplex,audiodev=w'])],mem='3G'); d.key('esc'); time.sleep(1)
print(d.user('pactl list short sinks; amixer 2>/dev/null | head -3')); d.say('settings 6',1.5); d.pic('au'); d.click(785,186); time.sleep(3); 
d.user('paplay /usr/share/orbit/tone.wav'); time.sleep(2); d.key('esc'); d.move(1090,20); d.key('meta_l','a'); time.sleep(1); d.click(1030,384); time.sleep(.8); d.pic('au2'); print(d.user('pactl get-sink-volume @DEFAULT_SINK@')); d.key('esc'); d.key('audiomute'); time.sleep(1); print(d.user('pactl get-sink-mute @DEFAULT_SINK@')); d.pic('au3')
d.stop(); d.sheet('a.jpg',3,640)
b=open('/tmp/o.wav','rb').read()[44:]; x=np.frombuffer(b[:len(b)//4*4],'<i2').astype(float); print('recorded seconds',len(x)/2/44100,'peak',abs(x).max()); check('sound comes out of the card', abs(x).max()>2000)
