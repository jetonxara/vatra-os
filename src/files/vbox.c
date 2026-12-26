// Asks VirtualBox how large its window is and tells the desktop, and what time it is. This does what the Guest Additions do for the screen and the clock, and nothing else.
// The clocks inside VirtualBox go wrong when the machine is restarted from inside or when the computer around it was asleep.
#define _GNU_SOURCE
#include <fcntl.h>
#include <linux/vbox_vmmdev_types.h>
#include <linux/vboxguest.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#define DISPLAY_EVENT 4u // VMMDEV_EVENT_DISPLAY_CHANGE_REQUEST
#define GRAPHICS 4u      // VMMDEV_GUEST_SUPPORTS_GRAPHICS
struct display { struct vbg_ioctl_hdr hdr; __u32 w, h, bits, ack; };
static void head(struct vbg_ioctl_hdr *h, __u32 type, __u32 in, __u32 out) { memset(h, 0, sizeof *h); h->size_in = in; h->version = VBG_IOCTL_HDR_VERSION; h->type = type; h->size_out = out; }
static int tell(unsigned w, unsigned h) {
	int f = open("/run/user/1000/orbit-say", O_WRONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC); struct stat s; if (f < 0) return 0; int ok = !fstat(f, &s) && S_ISFIFO(s.st_mode) && dprintf(f, "fit %u %u\n", w, h) > 0; close(f); return ok;
}
struct now { struct vbg_ioctl_hdr hdr; __u64 ms; };
static void clock_(int f) {
	static time_t last; struct timespec up; clock_gettime(CLOCK_BOOTTIME, &up); if (last && up.tv_sec - last < 20) return; last = up.tv_sec + 1; struct now q; head(&q.hdr, VMMDEVREQ_GET_HOST_TIME, sizeof q, sizeof q); q.ms = 0; if (ioctl(f, VBG_IOCTL_VMMDEV_REQUEST(sizeof q), &q) || q.hdr.rc < 0 || q.ms < 1700000000000ull) { static int said; if (!said++) { printf("no time from VirtualBox: %d\n", q.hdr.rc); fflush(stdout); } return; }
	struct timespec t; clock_gettime(CLOCK_REALTIME, &t); long long by = (long long)q.ms - (t.tv_sec * 1000ll + t.tv_nsec / 1000000); if (llabs(by) < 1500) return; t.tv_sec = q.ms / 1000; t.tv_nsec = q.ms % 1000 * 1000000; if (!clock_settime(CLOCK_REALTIME, &t) && llabs(by) > 30000) { printf("the clock was wrong by %lld seconds\n", by / 1000); fflush(stdout); }
}
int main(void) {
	int f = open("/dev/vboxguest", O_RDWR | O_CLOEXEC); if (f < 0) { puts("not inside VirtualBox"); fflush(stdout); for (;;) pause(); }
	struct vbg_ioctl_change_filter m; head(&m.hdr, VBG_IOCTL_HDR_TYPE_DEFAULT, sizeof m, sizeof m.hdr); m.u.in.or_mask = DISPLAY_EVENT; m.u.in.not_mask = 0; if (ioctl(f, VBG_IOCTL_CHANGE_FILTER_MASK, &m) || m.hdr.rc < 0) printf("the events cannot be chosen: %d\n", m.hdr.rc);
	struct vbg_ioctl_set_guest_caps c; head(&c.hdr, VBG_IOCTL_HDR_TYPE_DEFAULT, sizeof c.hdr + 8, sizeof c); c.u.in.or_mask = GRAPHICS; c.u.in.not_mask = 0; if (ioctl(f, VBG_IOCTL_CHANGE_GUEST_CAPABILITIES, &c) || c.hdr.rc < 0) printf("VirtualBox does not take our word: %d\n", c.hdr.rc);
	clock_(f); puts("following the window"); fflush(stdout); unsigned lw = 0, lh = 0; int told = 1;
	for (int first = 1;; first = 0) {
		struct vbg_ioctl_wait_for_events e; head(&e.hdr, VBG_IOCTL_HDR_TYPE_DEFAULT, sizeof e.hdr + sizeof e.u.in, sizeof e.hdr + sizeof e.u.out); e.u.in.timeout_ms = told ? 60000 : 500; e.u.in.events = DISPLAY_EVENT; int r = first ? 0 : ioctl(f, VBG_IOCTL_WAIT_FOR_EVENTS, &e);
		int news = first || (!r && e.hdr.rc >= 0 && (e.u.out.events & DISPLAY_EVENT));
		if (news) { struct display q; head(&q.hdr, VMMDEVREQ_GET_DISPLAY_CHANGE_REQ, sizeof q, sizeof q); q.w = q.h = q.bits = 0; q.ack = DISPLAY_EVENT; if (!ioctl(f, VBG_IOCTL_VMMDEV_REQUEST(sizeof q), &q) && q.hdr.rc >= 0 && q.w >= 640 && q.h >= 480) { if (q.w != lw || q.h != lh) { lw = q.w; lh = q.h; told = 0; printf("%u x %u\n", lw, lh); fflush(stdout); } } else if (first) usleep(100000); }
		clock_(f); if (!told) told = tell(lw, lh); if (r && told) usleep(300000);
	}
}
