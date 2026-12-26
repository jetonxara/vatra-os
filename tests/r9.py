from g import *
d=D(); print(d.sh('sleep 0; date; date -s "+100 minutes"; date; sh /usr/lib/orbit/hardware; date; date -s "+60 minutes"; sh /usr/lib/orbit/hardware; date; orb set clock 2026-12-26 10:00; cat /sys/class/rtc/rtc0/time')); d.stop()
