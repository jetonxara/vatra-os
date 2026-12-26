// Inside VirtualBox: folders that Windows shares appear in Files, and what is copied there can be pasted here and the other way round.
// It speaks with the host through /dev/vboxguest. Outside VirtualBox it only waits
#define _GNU_SOURCE
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <linux/vbox_vmmdev_types.h>
#include <linux/vboxguest.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#define MOST (4u << 20) // more text than this is not passed on
static int dev;
static void say(const char *t, int n) { printf("%s %d\n", t, n); fflush(stdout); }

/* ---------- talking to a service of the host ---------- */
static uint32_t meet(const char *name) {
	struct vbg_ioctl_hgcm_connect c; memset(&c, 0, sizeof c); c.hdr = (struct vbg_ioctl_hdr){.size_in = sizeof c, .version = VBG_IOCTL_HDR_VERSION, .type = VBG_IOCTL_HDR_TYPE_DEFAULT, .size_out = sizeof c.hdr + sizeof c.u.out};
	c.u.in.loc.type = VMMDEV_HGCM_LOC_LOCALHOST_EXISTING; snprintf((char *)c.u.in.loc.u.localhost.service_name, sizeof c.u.in.loc.u.localhost.service_name, "%s", name); if (ioctl(dev, VBG_IOCTL_HGCM_CONNECT, &c) || c.hdr.rc < 0) return 0; return c.u.out.client_id;
}
struct arg { int kind; uint32_t n; void *p; }; enum { NUM, IN, OUT, BOTH };
static int call(uint32_t who, uint32_t what, uint32_t wait, struct arg *a, int n) {
	char b[sizeof(struct vbg_ioctl_hgcm_call) + 8 * sizeof(struct vmmdev_hgcm_function_parameter)]; memset(b, 0, sizeof b); struct vbg_ioctl_hgcm_call *c = (void *)b; struct vmmdev_hgcm_function_parameter *p = (void *)(c + 1); size_t z = sizeof *c + n * sizeof *p;
	c->hdr = (struct vbg_ioctl_hdr){.size_in = z, .version = VBG_IOCTL_HDR_VERSION, .type = VBG_IOCTL_HDR_TYPE_DEFAULT, .size_out = z}; c->client_id = who; c->function = what; c->timeout_ms = wait; c->parm_count = n;
	for (int i = 0; i < n; i++) if (a[i].kind == NUM) { p[i].type = VMMDEV_HGCM_PARM_TYPE_32BIT; p[i].u.value32 = a[i].n; } else { p[i].type = a[i].kind == IN ? VMMDEV_HGCM_PARM_TYPE_LINADDR_IN : a[i].kind == OUT ? VMMDEV_HGCM_PARM_TYPE_LINADDR_OUT : VMMDEV_HGCM_PARM_TYPE_LINADDR; p[i].u.pointer.size = a[i].n; p[i].u.pointer.u.linear_addr = (uintptr_t)a[i].p; }
	if (ioctl(dev, VBG_IOCTL_HGCM_CALL(z), c)) return -1000 - errno; for (int i = 0; i < n; i++) if (a[i].kind == NUM) a[i].n = p[i].u.value32; return c->hdr.rc;
}

/* ---------- folders ---------- */
static int mounted(const char *at) { FILE *f = fopen("/proc/self/mounts", "r"); char l[1200], w[1100]; int ok = 0; snprintf(w, sizeof w, " %s vboxsf ", at); while (f && fgets(l, sizeof l, f)) ok |= strstr(l, w) != NULL; if (f) fclose(f); return ok; }
static void *folders(void *q) {
	uint32_t me = 0; int told = -99; for (;; sleep(5)) {
		if (!me) { if (!(me = meet("VBoxSharedFolders"))) continue; call(me, 16, 5000, NULL, 0); } // names in UTF-8
		struct { uint32_t state, root; } m[32]; memset(m, 0, sizeof m); struct arg a[] = {{NUM, 0x01 | 0x10, 0}, {NUM, 32, 0}, {OUT, sizeof m, m}}; int r = call(me, 1, 5000, a, 3); if (r < 0) { if (r != told) say("the list of folders:", told = r); continue; }
		for (uint32_t i = 0; i < a[1].n && i < 32; i++) {
			struct { uint16_t size, len; char t[512]; } s; memset(&s, 0, sizeof s); s.size = sizeof s.t; struct arg b[] = {{NUM, m[i].root, 0}, {BOTH, sizeof s, &s}}; if (call(me, 2, 5000, b, 2) < 0 || !s.t[0] || !memchr(s.t, 0, sizeof s.t)) continue;
			char at[300], nice[200]; int k = 0; for (char *c = s.t; *c && k < 190; c++) nice[k++] = *c == '/' || (unsigned char)*c < 33 ? '_' : *c; nice[k] = 0; if (nice[0] == '.') nice[0] = '_'; snprintf(at, sizeof at, "/run/media/orbit/%s", nice); if (mounted(at)) continue;
			mkdir("/run/media", 0755); mkdir("/run/media/orbit", 0755); mkdir(at, 0755); if (mount(s.t, at, "vboxsf", MS_NOSUID | MS_NODEV, "uid=1000,gid=1000,dmode=0755,fmode=0644")) { static char bad[200]; if (strcmp(bad, nice)) { snprintf(bad, 200, "%s", nice); printf("%s: %s\n", nice, strerror(errno)); fflush(stdout); } rmdir(at); } else { printf("%s is there\n", nice); fflush(stdout); } } }
	return q;
}

/* ---------- copy and paste ---------- */
enum { GET = 1, HAVE = 2, READ = 3, WRITE = 4, TEXT = 1, QUIT = 1, WANTED = 2, NEWS = 3 };
static uint32_t cb; static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER; static char *ours, *theirs; // the last text of this side and of the other
static pid_t as_user(char *const v[], int in, int out) {
	pid_t p = fork(); if (p) return p; if (in >= 0) dup2(in, 0); if (out >= 0) dup2(out, 1); gid_t g = 1000; if (setgroups(1, &g) || setgid(1000) || setuid(1000)) _exit(1); setenv("XDG_RUNTIME_DIR", "/run/user/1000", 1); setenv("WAYLAND_DISPLAY", "wayland-0", 1); setenv("HOME", "/home/orbit", 1); for (int i = 3; i < 64; i++) close(i); execv(v[0], v); _exit(127);
}
static uint16_t *wide(const char *s, uint32_t *bytes) { // UTF-8 to what Windows wants, with its line ends
	size_t n = strlen(s), k = 0; uint16_t *o = malloc((2 * n + 2) * 2); for (size_t i = 0; i < n;) { unsigned char c = s[i]; uint32_t v; int l = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; if (i + l > n) break; v = l == 1 ? c : l == 2 ? c & 31 : l == 3 ? c & 15 : c & 7; for (int j = 1; j < l; j++) v = v << 6 | (s[i + j] & 63); if (v == '\n' && !(i && s[i - 1] == '\r')) o[k++] = '\r'; if (v > 0xFFFF) { v -= 0x10000; o[k++] = 0xD800 | v >> 10; o[k++] = 0xDC00 | (v & 0x3FF); } else o[k++] = v; i += l; } o[k++] = 0; *bytes = k * 2; return o;
}
static char *narrow(const uint16_t *w, size_t n) { char *o = malloc(n * 3 + 1); size_t k = 0; for (size_t i = 0; i < n && w[i]; i++) { uint32_t v = w[i]; if (v == '\r' && i + 1 < n && w[i + 1] == '\n') continue; if (v >= 0xD800 && v < 0xDC00 && i + 1 < n && w[i + 1] >= 0xDC00 && w[i + 1] < 0xE000) v = 0x10000 + ((v & 0x3FF) << 10) + (w[++i] & 0x3FF); if (v < 0x80) o[k++] = v; else if (v < 0x800) { o[k++] = 0xC0 | v >> 6; o[k++] = 0x80 | (v & 63); } else if (v < 0x10000) { o[k++] = 0xE0 | v >> 12; o[k++] = 0x80 | (v >> 6 & 63); o[k++] = 0x80 | (v & 63); } else { o[k++] = 0xF0 | v >> 18; o[k++] = 0x80 | (v >> 12 & 63); o[k++] = 0x80 | (v >> 6 & 63); o[k++] = 0x80 | (v & 63); } } o[k] = 0; return o; }
static void put_here(char *t) { // their text goes into the clipboard of the desktop
	pthread_mutex_lock(&lock); free(theirs); theirs = strdup(t); pthread_mutex_unlock(&lock); int p[2]; if (pipe2(p, O_CLOEXEC)) return; char *v[] = {"/usr/bin/wl-copy", "--type", "text/plain;charset=utf-8", NULL}; pid_t c = as_user(v, p[0], -1); close(p[0]); size_t n = strlen(t), k = 0; while (k < n) { ssize_t w = write(p[1], t + k, n - k); if (w <= 0) break; k += w; } close(p[1]); if (c > 0) waitpid(c, NULL, 0);
}
static void *host_side(void *q) {
	uint16_t *buf = malloc(MOST); int bad = 0; for (;;) {
		struct arg a[] = {{NUM, 0, 0}, {NUM, 0, 0}}; int r = call(cb, GET, ~0u, a, 2); if (r < 0) { if (bad++ < 3) say("the clipboard of the host:", r); sleep(bad > 5 ? 30 : 1); continue; } bad = 0;
		if (a[0].n == NEWS && (a[1].n & TEXT)) { memset(buf, 0, 4); struct arg b[] = {{NUM, TEXT, 0}, {OUT, MOST, buf}, {NUM, 0, 0}}; if (call(cb, READ, 10000, b, 3) >= 0 && b[2].n && b[2].n <= MOST) { char *t = narrow(buf, b[2].n / 2); if (*t) put_here(t); free(t); } }
		else if (a[0].n == WANTED && (a[1].n & TEXT)) { pthread_mutex_lock(&lock); char *t = strdup(ours ? ours : ""); pthread_mutex_unlock(&lock); uint32_t z; uint16_t *w = wide(t, &z); struct arg b[] = {{NUM, TEXT, 0}, {IN, z, w}}; r = call(cb, WRITE, 10000, b, 2); if (r < 0) say("giving text:", r); free(w); free(t); }
		else if (a[0].n == QUIT) sleep(1); }
	return q;
}
static void *our_side(void *q) { // wl-paste tells whenever something was copied here
	for (;; sleep(3)) { if (access("/run/user/1000/wayland-0", F_OK)) continue; int p[2]; if (pipe2(p, O_CLOEXEC)) continue; char *v[] = {"/usr/bin/wl-paste", "--type", "text", "--watch", "sh", "-c", "head -c 2000000 | tr -d '\\000\\001'; printf '\\001'", NULL}; pid_t c = as_user(v, -1, p[1]); close(p[1]); FILE *f = fdopen(p[0], "r"); char *t = NULL; size_t have = 0, cap = 0; int ch;
		while ((ch = fgetc(f)) != EOF) { if (have + 1 >= cap) t = realloc(t, cap = cap ? cap * 2 : 4096); if (ch != 1) { t[have++] = ch; continue; } t[have] = 0; have = 0; pthread_mutex_lock(&lock); int echo = theirs && !strcmp(t, theirs), same = ours && !strcmp(t, ours); if (!echo && !same && *t) { free(ours); ours = strdup(t); } pthread_mutex_unlock(&lock); if (!echo && *t) { struct arg a[] = {{NUM, TEXT, 0}}; int r = call(cb, HAVE, 5000, a, 1); if (r < 0) say("telling the host about a text:", r); } }
		free(t); fclose(f); if (c > 0) { kill(c, SIGTERM); waitpid(c, NULL, 0); } }
	return q;
}
int main(void) {
	signal(SIGPIPE, SIG_IGN); dev = open("/dev/vboxguest", O_RDWR | O_CLOEXEC); if (dev < 0) { puts("not inside VirtualBox"); fflush(stdout); for (;;) pause(); }
	pthread_t a, b, c; pthread_create(&a, NULL, folders, NULL); while (!(cb = meet("VBoxSharedClipboard"))) sleep(10); puts("folders and clipboard"); fflush(stdout); pthread_create(&b, NULL, host_side, NULL); pthread_create(&c, NULL, our_side, NULL); for (;;) pause();
}
