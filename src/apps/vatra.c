// vatra: all small programs of Vatra OS in one file. vatra files, vatra edit, vatra store and so on
#include "ui.h"
#include "open.h"
#include "files.h"
#include "small.h"
#include "edit.h"
#include "view.h"
#include "tool.h"
#include "store.h"
#include "install.h"
#include "bus.h"
#include "../desk/units.h"
#include "days.h"
#include "more.h"
#include "safe.h"
#include <sys/ioctl.h>
#include <sys/sysinfo.h>
#include <sys/utsname.h>
#include "ask.h"
#include <pwd.h>
int main(int n, char **a) {
	{ const char *me = strrchr(a[0], '/'); if (!strcmp(me ? me + 1 : a[0], "ask")) return ask_text(n - 1, a + 1); } // the same program under another name answers in the terminal
	const char *w = n > 1 ? a[1] : ""; int m = n > 2 ? n - 2 : 0; char **b = a + 2;
#define IS(x) if (!strcmp(w, x))
	IS("look") { if (fork() == 0) { sleep(150); for (int i = 0; i < 3; i++) nice(19); a_study_all(NULL); _exit(0); } // the help of programs that are new is read quietly, for the assistant
		 // once after the start: is there an update of Vatra? Says it once for each
		char c[400] = "", t[200] = "", w[40] = ""; struct passwd *pw = getpwuid(getuid()); const char *h = getenv("HOME") ? getenv("HOME") : pw ? pw->pw_dir : "/"; snprintf(c, 400, "%s/.config/orbit/settings", h); FILE *f = fopen(c, "r"); while (f && fgets(t, 200, f)) if (!strcmp(t, "updates 0\n")) return 0; if (f) fclose(f);
		sleep(60); int neu = 0; char l[400], note[300] = ""; f = popen("orb system --plain 2>/dev/null", "r"); while (f && fgets(l, 400, f)) { l[strcspn(l, "\n")] = 0; if (!strncmp(l, "newer\t", 6)) neu = atoi(l + 6); else if (!strncmp(l, "note\t", 5) && !*note) snprintf(note, 300, "%.299s", l + 5); } if (f) pclose(f); if (!neu) return 0;
		snprintf(c, 400, "%s/.config/orbit/told-update", h); f = fopen(c, "r"); if (f) { if (fgets(w, 40, f) && atoi(w) >= neu) return 0; fclose(f); } snprintf(t, 200, "Update %d of Vatra is ready", neu); to_bus(t, note, "store=Show it", "x"); { char m[400]; snprintf(m, 400, "%s/.config", h); mkdir(m, 0755); snprintf(m, 400, "%s/.config/orbit", h); mkdir(m, 0755); } if ((f = fopen(c, "w"))) { fprintf(f, "%d\n", neu); fclose(f); } return 0; }
	IS("files") return files_main(m, b); IS("edit") return edit_main(m, b); IS("view") return view_main(m, b); IS("calc") return calc_main(); IS("monitor") return monitor_main(m, b); IS("about") return about_main(); IS("help") return help_main(); IS("welcome") return welcome_main(); IS("store") return store_main(m, b); IS("install") return install_main(); IS("password") return pass_main(); IS("name") return name_main(); IS("zone") return zone_main(); IS("do") return do_main(m, b); IS("ask") return ask_main(m, b); IS("clips") { if (m && !strcmp(b[0], "forget")) { int r = system("rm -rf \"$XDG_RUNTIME_DIR/clips\"; wl-copy --clear; wl-copy -p --clear"); tell_desk("say Forgotten\n"); return r != 0; } return clips_main(); } IS("firewall") { if (m) { char c[600] = "exec /usr/lib/orbit/firewall"; for (int i = 0; i < m; i++) { strncat(c, " ", 599 - strlen(c)); strncat(c, quoted(b[i]), 599 - strlen(c)); } return execl("/bin/sh", "sh", "-c", c, (char *)NULL); } return fire_main(); } IS("boxes") return boxes_main(); IS("vault") return vault_main(); IS("style") return style_main(m, b); IS("bind") return bind_main(); IS("start") return start_main(); IS("kinds") return kinds_main(); IS("network") return net_main(); IS("services") return serv_main(); IS("mixer") return mix_main(); IS("font") return font_main(m && !strcmp(b[0], "terminal")); IS("colour") return colour_main(); IS("clock") return clock_main(); IS("updates-from") return from_main(); IS("settings") return keepset_main(); IS("bus") return bus_main(); IS("days") return days_main(m, b); IS("signs") return signs_main(); IS("notes") return notes_main(m, b); IS("checkup") return checkup_main(m, b); IS("copies") return copies_main();
	IS("open") { if (!m) return 1; struct stat s; char un[4096]; if (!strncmp(b[0], "file://", 7)) { char *o_ = un; for (char *q = strchr(b[0] + 7, '/') ? strchr(b[0] + 7, '/') : b[0] + 7; *q && o_ < un + 4090; q++) if (*q == '%' && isxdigit((unsigned char)q[1]) && isxdigit((unsigned char)q[2])) { char h[3] = {q[1], q[2], 0}; *o_++ = strtol(h, NULL, 16); q += 2; } else *o_++ = *q; *o_ = 0; b[0] = un; } else if (is_link(b[0])) return open_link(b[0]) ? 0 : (to_bus("No program opens this link", b[0], "store=Look in the Store", "x"), 1); if (!stat(b[0], &s) && S_ISDIR(s.st_mode)) { open_ours("files", b[0]); return 0; } char p[4096]; if (!realpath(b[0], p)) snprintf(p, 4096, "%s", b[0]); return !open_file(p); }
	IS("terminal") { load_settings(); theme(); char c[6000], t[400]; terminal(t, 400); snprintf(c, 6000, "exec %s", t); for (int i = 0; i < m; i++) { strncat(c, " ", 5990 - strlen(c)); strncat(c, quoted(b[i]), 5990 - strlen(c)); } return execl("/bin/sh", "sh", "-c", c, (char *)NULL); }
	IS("notify") { to_bus(m > 0 ? b[0] : "", m > 1 ? b[1] : "", m > 2 ? b[2] : "", m > 3 ? b[3] : ""); return 0; }
	puts("The programs of Vatra\n\n  vatra files [FOLDER]     vatra edit [FILE]      vatra view [PICTURE]\n  vatra notes              vatra days, vatra days add TEXT\n  vatra checkup [--text]   vatra copies           vatra signs\n  vatra calc               vatra monitor          vatra store [show NAME | updates | history]\n  vatra install            vatra help             vatra about\n  vatra welcome            vatra password         vatra zone, vatra name\n\n  vatra open FILE          with whatever fits\n  vatra notify TITLE TEXT  a message on the desktop\n\nPackages: orb help"); return *w && strcmp(w, "help") ? 1 : 0;
}
