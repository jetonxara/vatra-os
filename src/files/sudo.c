// Everything that has to do with who may do what. One program with several names:
//   sudo COMMAND     members of the group wheel do one thing as root. Asks for the password, if there is one
//   orbit-check      reads a password from its input and says with its exit code whether it is right. For the lock screen
//   orbit-login      asks for the password before it opens a terminal
//   orbit-light N    the brightness of the screen in percent
//   orbit-mount DEV  opens a USB disk or a disc for the person at the desktop, orbit-unmount DEV lets it go. Only things that can be taken out
//   orbit-password   sets, changes or removes the password. For root
#define _GNU_SOURCE
#include <crypt.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <pwd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/mount.h>
#include <sys/random.h>
#include <sys/stat.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#define FILE_ "/run/orbit/data/orbit/password"

static int stored(char *h, size_t n) { FILE *f = fopen(FILE_, "r"); if (!f) return errno == ENOENT ? 0 : -1; int ok = fgets(h, n, f) != 0; fclose(f); h[strcspn(h, "\n")] = 0; return ok && *h ? 1 : -1; }
static int right(const char *p) {
	char h[256]; int s = stored(h, sizeof h); if (s <= 0) return s == 0;
	const char *c = crypt(p, h); if (!c || *c == '*' || strlen(c) != strlen(h)) return 0;
	unsigned char d = 0; for (size_t i = 0; h[i]; i++) d |= c[i] ^ h[i]; return !d;
}
// Guesses wait for each other, so starting many at once does not help. Every wrong one makes the next wait longer, up to a minute; the right one ends it
static int guard(const char *p, const char *where) {
	int f = open("/run/orbit/guess", O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600), n = 0; char b[16] = ""; if (f >= 0) { flock(f, LOCK_EX); if (pread(f, b, 15, 0) > 0) n = atoi(b); } int ok = right(p);
	if (ok) { if (f >= 0 && n && ftruncate(f, 0)) {} } else { n = n < 0 || n > 99 ? 99 : n + 1; if (f >= 0) { snprintf(b, 16, "%-6d", n); if (pwrite(f, b, 6, 0)) {} }
		int l = open("/run/orbit/guess-log", O_CREAT | O_WRONLY | O_APPEND | O_CLOEXEC | O_NOFOLLOW, 0644); if (l >= 0) { char t[80]; time_t q = time(NULL); struct tm m; localtime_r(&q, &m); size_t z = strftime(t, 60, "%H:%M:%S, ", &m); z += snprintf(t + z, 80 - z, "%s\n", where); if (lseek(l, 0, SEEK_END) < 65536 && write(l, t, z)) {} close(l); }
		sleep(n < 4 ? 1 : n > 9 ? 60 : 1 << (n - 3)); }
	if (f >= 0) close(f); return ok;
}
static struct termios was; static int asking = -1;
static void again(int s) { if (asking >= 0) tcsetattr(asking, TCSAFLUSH, &was); _exit(130); }
static int ask(const char *what, char *p, size_t n) {
	int t = open("/dev/tty", O_RDWR | O_CLOEXEC); if (t < 0 || tcgetattr(t, &was)) return 0;
	asking = t; signal(SIGINT, again); signal(SIGTERM, again);
	struct termios q = was; q.c_lflag &= ~ECHO; tcsetattr(t, TCSAFLUSH, &q); dprintf(t, "%s", what);
	ssize_t r = read(t, p, n - 1); tcsetattr(t, TCSAFLUSH, &was); dprintf(t, "\n"); close(t); asking = -1; signal(SIGINT, SIG_DFL); signal(SIGTERM, SIG_DFL);
	if (r <= 0) return 0; p[r] = 0; p[strcspn(p, "\n")] = 0; return 1;
}
static int prove(void) {
	char p[256], h[256]; if (stored(h, sizeof h) == 0) return 1;
	for (int i = 0; i < 3; i++) { if (!ask("Password: ", p, sizeof p)) { fputs("a password is needed, and there is no terminal to ask in\n", stderr); return 0; } int ok = guard(p, "in a terminal"); explicit_bzero(p, sizeof p); if (ok) return 1; fputs("That is not it.\n", stderr); }
	return 0;
}
static int in_wheel(void) { if (!getuid()) return 1; struct passwd *p = getpwuid(getuid()); struct group *g = getgrnam("wheel"); int ok = 0; for (char **m = g ? g->gr_mem : 0; p && m && *m; m++) ok |= !strcmp(*m, p->pw_name); return ok; }
// One line from the input, letter by letter, so that nothing meant for the next program is swallowed
static int line_in(char *b, size_t n) { size_t i = 0; char c; while (i + 1 < n) { ssize_t r = read(0, &c, 1); if (r <= 0) { b[i] = 0; return i > 0; } if (c == '\n') break; b[i++] = c; } b[i] = 0; return 1; }
static int light_(const char *t) {
	int v = atoi(t); if (v < 1 || v > 100) return 1; DIR *d = opendir("/sys/class/backlight"); struct dirent *e; int r = 1; while (d && (e = readdir(d))) { if (*e->d_name == '.') continue; char p[400]; int max = 0; snprintf(p, 400, "/sys/class/backlight/%s/max_brightness", e->d_name); FILE *f = fopen(p, "r"); if (!f) continue; if (fscanf(f, "%d", &max) != 1) max = 0; fclose(f); snprintf(p, 400, "/sys/class/backlight/%s/brightness", e->d_name); if (max > 0 && (f = fopen(p, "w"))) { fprintf(f, "%ld", (long)max * v / 100); r = fclose(f) != 0; } } if (d) closedir(d); return r;
}
static int can_go(const char *n) { // the kernel says it can be taken out, or it hangs on USB, and nothing of Vatra lies on it
	for (const char *p = n; *p; p++) if (!isalnum((unsigned char)*p)) return 0; if (!*n || strlen(n) > 20) return 0; char p[200], l[1024]; snprintf(p, 200, "/sys/class/block/%s", n); ssize_t z = readlink(p, l, 1023); if (z <= 0) return 0; l[z] = 0; int ok = strstr(l, "/usb") != 0; const char *at[] = {"removable", "../removable"}; for (int i = 0; i < 2; i++) { snprintf(p, 200, "/sys/class/block/%s/%s", n, at[i]); FILE *f = fopen(p, "r"); if (f) { ok |= fgetc(f) == '1'; fclose(f); } } return ok;
}
static int mount_(const char *a, int out) {
	const char *n = strncmp(a, "/dev/", 5) ? a : a + 5; if (!in_wheel()) { puts("only members of wheel may do this"); return 1; } if (!can_go(n)) { puts("This is not a disk that can be taken out."); return 1; } char dev[60], to[80]; snprintf(dev, 60, "/dev/%s", n); snprintf(to, 80, "/run/media/orbit/%s", n);
	if (out) { if (umount2(to, UMOUNT_NOFOLLOW)) { puts(errno == EBUSY ? "A program still uses it. Close what is open there first." : strerror(errno)); return 1; } rmdir(to); return 0; }
	if (setuid(0)) return 1; mkdir("/run/media", 0755); mkdir("/run/media/orbit", 0755); if (mkdir(to, 0755) && errno != EEXIST) { puts(strerror(errno)); return 1; } char own[80]; snprintf(own, 80, "uid=%u,gid=%u,umask=022", getuid() ? getuid() : 1000, 1000); snprintf(own, 80, "uid=1000,gid=1000,umask=022"); unsigned long fl = MS_NOSUID | MS_NODEV | MS_NOEXEC; int er = 0;
	const struct { const char *t, *o; unsigned long f; } k[] = {{"vfat", "uid=1000,gid=1000,umask=022,utf8", 0}, {"exfat", own, 0}, {"ntfs3", own, 0}, {"iso9660", "uid=1000,gid=1000", MS_RDONLY}, {"ext4", "", 0}, {"ext4", "", MS_RDONLY}}; for (int i = 0; i < 6; i++) { if (!mount(dev, to, k[i].t, fl | k[i].f, k[i].o)) { puts(to); return 0; } if (errno != EINVAL && errno != ENODEV) er = errno; }
	rmdir(to); puts(er == ENOMEDIUM ? "There is no disc in it." : er == EBUSY ? "It is open already." : "Vatra does not know how this disk is written. It reads FAT, exFAT, NTFS, ext4 and discs."); return 1;
}
static int set_from_input(void) { char a[256], salt[CRYPT_GENSALT_OUTPUT_SIZE]; if (getuid()) return 1; if (!line_in(a, sizeof a)) a[0] = 0; if (!*a) { unlink(FILE_); puts("There is no password now."); return 0; } if (strlen(a) < 6) { puts("Six characters at least."); return 1; } if (!crypt_gensalt_rn("$y$", 0, NULL, 0, salt, sizeof salt)) return 1; const char *h = crypt(a, salt); explicit_bzero(a, sizeof a); if (!h || *h == '*') return 1; int f = open(FILE_ ".new", O_CREAT | O_WRONLY | O_TRUNC, 0600); if (f < 0) { perror(FILE_); return 1; } fchmod(f, 0600); int ok = dprintf(f, "%s\n", h) > 0 && !fsync(f); close(f); if (!ok || rename(FILE_ ".new", FILE_)) { perror(FILE_); return 1; } puts("Done."); return 0; }
static int set(void) {
	if (getuid()) { fputs("Try: sudo orbit-password\n", stderr); return 1; }
	char a[256], b[256], salt[CRYPT_GENSALT_OUTPUT_SIZE];
	puts("This password locks the screen and is asked for before the system is changed.\nIt does not encrypt the disk. Leave it empty to have none.");
	if (!ask("New password: ", a, sizeof a) || !ask("Once more: ", b, sizeof b)) return 1;
	if (strcmp(a, b)) { puts("They are different. Nothing was changed."); return 1; }
	if (!*a) { unlink(FILE_); puts("There is no password now."); return 0; }
	if (strlen(a) < 6) { puts("Six characters at least. Nothing was changed."); return 1; }
	if (!crypt_gensalt_rn("$y$", 0, NULL, 0, salt, sizeof salt)) return 1;
	const char *h = crypt(a, salt); if (!h || *h == '*') return 1;
	int f = open(FILE_ ".new", O_CREAT | O_WRONLY | O_TRUNC, 0600); if (f < 0) { perror(FILE_); return 1; }
	fchmod(f, 0600); int ok = dprintf(f, "%s\n", h) > 0 && !fsync(f); close(f); if (!ok || rename(FILE_ ".new", FILE_)) { perror(FILE_); return 1; }
	explicit_bzero(a, sizeof a); explicit_bzero(b, sizeof b); puts("Done."); return 0;
}
int main(int n, char **a) {
	const char *me = strrchr(a[0], '/'); me = me ? me + 1 : a[0];
	if (!strcmp(me, "orbit-check")) { char p[256]; if (n > 1 && !strcmp(a[1], "any")) { char h[256]; return stored(h, sizeof h) == 0; } ssize_t r = read(0, p, sizeof p - 1); if (r < 0) return 1; p[r] = 0; p[strcspn(p, "\n")] = 0; int ok = guard(p, "at the lock screen"); explicit_bzero(p, sizeof p); return !ok; }
	if (!strcmp(me, "orbit-password")) return n > 1 && !strcmp(a[1], "--from-input") ? set_from_input() : set();
	if (!strcmp(me, "orbit-light")) return n > 1 && in_wheel() ? light_(a[1]) : 1;
	if (!strcmp(me, "orbit-mount") || !strcmp(me, "orbit-unmount")) return n > 1 ? mount_(a[1], me[6] == 'u') : 1;
	if (!strcmp(me, "orbit-login")) { while (!prove()) sleep(2); if (setgid(getgid()) || setuid(getuid())) return 1; execl("/bin/bash", "-bash", (char *)0); return 1; }
	if (n < 2) { fputs("sudo COMMAND\n", stderr); return 1; }
	struct passwd *p = getpwuid(getuid()); struct group *g = getgrnam("wheel"); int ok = getuid() == 0;
	for (char **m = g ? g->gr_mem : 0; p && m && *m; m++) ok |= !strcmp(*m, p->pw_name);
	if (!ok) { fputs("sudo: only members of wheel may do this\n", stderr); return 1; }
	// -S: a window of ours asked for the password and hands it over as the first line. 77 means that it was wrong
	int quiet = n > 2 && !strcmp(a[1], "-S"); if (quiet) { a++; n--; char p[256], h[256]; if (getuid() && stored(h, sizeof h) != 0) { int r = line_in(p, sizeof p) && guard(p, "in a window"); explicit_bzero(p, sizeof p); if (!r) return 77; } }
	if (getuid() && !quiet) {
		// Who has just given the password in this terminal is not asked again for five minutes
		struct stat t, s; char f[128] = ""; mkdir("/run/orbit/asked", 0700);
		if (!fstat(0, &t) && isatty(0)) snprintf(f, sizeof f, "/run/orbit/asked/%u-%lx-%d", getuid(), (long)t.st_rdev, getsid(0));
		if (!*f || stat(f, &s) || time(0) - s.st_mtime > 300) { if (!prove()) return 1; }
		if (*f) { int h = open(f, O_CREAT | O_WRONLY | O_TRUNC | O_CLOEXEC, 0600); if (h >= 0) { futimens(h, 0); close(h); } }
	}
	char *term = getenv("TERM"), t[64] = ""; if (term) snprintf(t, sizeof t, "%s", term);
	clearenv(); setenv("PATH", "/usr/local/bin:/usr/bin:/usr/sbin:/bin:/sbin", 1); setenv("HOME", "/root", 1); setenv("LANG", "C.UTF-8", 1); if (*t) setenv("TERM", t, 1);
	gid_t zero = 0; if (setgroups(1, &zero) || setgid(0) || setuid(0)) { perror("sudo"); return 1; }
	execvp(a[1], a + 1); perror(a[1]); return 127;
}
