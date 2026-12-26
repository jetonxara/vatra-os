// Every choice a person can make about the desktop. They live in ~/.config/orbit/settings, one per line, and count as soon as the file changes.
enum { WIDE, COLUMNS, GRID, ONE, FREE, LAYOUTS };
static const char *layout_names[] = {"Wide", "Columns", "Grid", "One", "Free"};
static struct {
	int size, cursor, small, power, caps, numlock, left, wheel, fit, warm, warm_late, clips, quiet_from, quiet_to, quiet_until, cmdkeys, previews, style, btn_left, dots, round, shadow, solid, hide, launch, dock_size, grow, bar_h, title_h, bar_spaces, clock_mid, tone, vault_shut; // size is what was chosen, scale what counts: 0 goes by the screen
	int theme, scale, gap, head, motion, layout, follow, spaces, line;
	int updates, tasks, titles, quiet, day, bar_low, bar_cpu, bar_mem, bar_net, bar_sound, bar_title, bar_layout, clock24, seconds, date;
	int term, term_size, term_alpha;
	int repeat, delay, speed, natural, tap, lock;
	char corner[4][16], pins[300], accent[16], wall[256], font[64], mono[64], keyboard[24], keyboard2[24], screen[24];
} o = {.scale = 100, .cursor = 24, .small = 1, .wheel = 100, .clips = 1, .previews = 1, .solid = 100, .dock_size = 46, .grow = 1, .bar_h = 40, .title_h = 34, .bar_spaces = 1, .vault_shut = 1, .warm_late = 1, .updates = 1, .gap = 10, .motion = 2, .spaces = 6, .line = 1, .tasks = 1, .bar_net = 1, .bar_sound = 1, .bar_layout = 1, .clock24 = 1, .date = 1, .term_size = 10, .term_alpha = 100, .repeat = 32, .delay = 420, .tap = 1,
	.pins = "vatra-files,firefox,foot,vatra-store,vatra-edit,vatra-ask", .accent = "e8582d", .wall = "Hearth.png", .font = "Familjen Grotesk", .mono = "JetBrains Mono", .keyboard = "", .screen = ""};
struct option { const char *key; int *num, lo, hi; char *str; size_t len; };
#include <time.h>
#include <unistd.h>
#define N(k, f, a, b) {k, &o.f, a, b, NULL, 0}
#define S(k, f) {k, NULL, 0, 0, o.f, sizeof o.f}
static const struct option options[] = {
	N("theme", theme, 0, 1), S("accent", accent), S("wallpaper", wall), S("font", font), N("interface-size", size, 0, 300), N("cursor-size", cursor, 16, 96), N("wallpaper-fit", fit, 0, 4), N("warm", warm, 0, 60), N("warm-evening-only", warm_late, 0, 1), N("clipboard-history", clips, 0, 1), N("motion", motion, 0, 2),
	N("gap", gap, 0, 60), N("title-bars", head, 0, 1), N("accent-line", line, 0, 1), N("layout", layout, 0, LAYOUTS - 1), N("focus-follows-mouse", follow, 0, 1), N("workspaces", spaces, 1, 9), N("small-tools-float", small, 0, 1), N("power-button", power, 0, 3),
	N("bar-at-bottom", bar_low, 0, 1), N("bar-tasks", tasks, 0, 1), N("task-titles", titles, 0, 1), S("pinned", pins), N("quiet", quiet, 0, 1), N("quiet-from", quiet_from, 0, 23), N("quiet-to", quiet_to, 0, 23), N("quiet-until", quiet_until, 0, 2147483647), N("command-keys", cmdkeys, 0, 1), N("window-previews", previews, 0, 1), N("bar-style", style, 0, 3), N("buttons-left", btn_left, 0, 1), N("buttons-dots", dots, 0, 1), N("round-corners", round, 0, 18), N("shadows", shadow, 0, 1), N("bar-solid", solid, 40, 100), N("dock-hides", hide, 0, 1), N("launcher-middle", launch, 0, 1), N("dock-size", dock_size, 30, 80), N("dock-grows", grow, 0, 1), N("bar-size", bar_h, 28, 64), N("title-size", title_h, 26, 48), N("bar-spaces", bar_spaces, 0, 1), N("clock-middle", clock_mid, 0, 1), N("tone", tone, 0, 3), N("private-closes", vault_shut, 0, 1), S("corner-top-left", corner[0]), S("corner-top-right", corner[1]), S("corner-bottom-left", corner[2]), S("corner-bottom-right", corner[3]), N("updates", updates, 0, 1), N("week-starts-sunday", day, 0, 1), N("bar-processor", bar_cpu, 0, 1), N("bar-memory", bar_mem, 0, 1), N("bar-network", bar_net, 0, 1), N("bar-sound", bar_sound, 0, 1), N("bar-title", bar_title, 0, 1), N("bar-layout", bar_layout, 0, 1), N("clock-24", clock24, 0, 1), N("clock-seconds", seconds, 0, 1), N("clock-date", date, 0, 1),
	N("terminal", term, 0, 3), S("terminal-font", mono), N("terminal-size", term_size, 6, 28), N("terminal-solid", term_alpha, 40, 100),
	S("keyboard", keyboard), S("keyboard-second", keyboard2), N("key-repeat", repeat, 5, 80), N("key-delay", delay, 150, 1000), N("mouse-speed", speed, -10, 10), N("mouse-natural", natural, 0, 1), N("mouse-left-handed", left, 0, 1), N("wheel-speed", wheel, 25, 400), N("caps-lock", caps, 0, 3), N("num-lock", numlock, 0, 1), N("touchpad-tap", tap, 0, 1),
	S("screen", screen), N("lock-after", lock, 0, 240),
};
#undef N
#undef S
#define OPTIONS (int)(sizeof options / sizeof *options)

#ifdef WITH_KEYS
#include "keys.h"
#endif
static bool is_quiet(void) { time_t t = time(NULL); struct tm m; localtime_r(&t, &m); int a = o.quiet_from, b = o.quiet_to, h = m.tm_hour; return o.quiet || o.quiet_until > t || (a != b && (a < b ? h >= a && h < b : h >= a || h < b)); }
/* ---------- the file ---------- */
static const char *settings_dir(void) { static char p[300]; const char *h = getenv("HOME"); snprintf(p, sizeof p, "%s/.config/orbit", h ? h : "/tmp"); return p; }
static char *slurp(const char *path) { FILE *f = fopen(path, "r"); if (!f) return NULL; char *b = malloc(65537); size_t n = fread(b, 1, 65536, f); b[n] = 0; fclose(f); return b; }
static void take_line(char *l) {
	l[strcspn(l, "\r\n")] = 0; while (*l == ' ') l++; if (!*l || *l == '#') return;
	char *v = strchr(l, ' '); if (!v) return; *v++ = 0; while (*v == ' ') v++;
	for (int i = 0; i < OPTIONS; i++) if (!strcmp(options[i].key, l)) { const struct option *p = &options[i]; if (p->str) snprintf(p->str, p->len, "%s", strcmp(v, "-") ? v : ""); else { int n = atoi(v); *p->num = n < p->lo ? p->lo : n > p->hi ? p->hi : n; } return; }
#ifdef WITH_KEYS
	if (!strncmp(l, "key.", 4)) { for (int i = 0; i < ACTIONS; i++) if (!strcmp(keys[i].key, l + 4)) snprintf(keys[i].now, sizeof keys[i].now, "%s", strcmp(v, "-") ? v : ""); return; }
	if (!strcmp(l, "bind") && owns < 48) { char *r = strchr(v, ' '); if (!r) return; *r++ = 0; snprintf(own[owns].key, 48, "%s", v); snprintf(own[owns].run, 256, "%s", r); if (!read_combo(v, &own[owns].mods, &own[owns].sym) || !strcmp(v, "none")) own[owns].sym = own[owns].mods = 0; owns++; }
#endif
}
// What the desktop decided when the size is automatic. Its programs read it, so that all of it has one size
static int scale_file(int set) { char p[340]; snprintf(p, sizeof p, "%s/.scale", settings_dir()); if (set) { FILE *f = fopen(p, "w"); if (f) { fprintf(f, "%d\n", set); fclose(f); } return set; } char *b = slurp(p); int n = b ? atoi(b) : 0; free(b); return n >= 80 && n <= 300 ? n : 100; }
static void load_settings(void) {
	static __typeof__(o) first; static bool have; if (!have) { first = o; have = true; } int was = o.scale; o = first; o.scale = was; // a line that is gone means the usual again
#ifdef WITH_KEYS
	for (int i = 0; i < ACTIONS; i++) snprintf(keys[i].now, sizeof keys[i].now, "%s", keys[i].first);
	owns = 0;
#endif
	char p[340]; const char *from[] = {"/etc/orbit/settings", p}; snprintf(p, sizeof p, "%s/settings", settings_dir());
	for (int i = 0; i < 2; i++) { char *b = slurp(from[i]), *s = b, *l; while (s && (l = strsep(&s, "\n"))) take_line(l); free(b); }
	if (o.size && o.size < 80) o.size = 80;
#ifndef WITH_KEYS
	o.scale = o.size ? o.size : scale_file(0);
#endif
#ifdef WITH_KEYS
	for (int i = 0; i < ACTIONS; i++) read_combo(keys[i].now, &keys[i].mods, &keys[i].sym);
#endif
}
// Changes one line and leaves everything else in the file as the person wrote it
static void store(const char *key, const char *value) {
	char p[340], q[340]; snprintf(p, sizeof p, "%s/settings", settings_dir()); snprintf(q, sizeof q, "%s/.settings", settings_dir());
	char *b = slurp(p), *s = b, *l; FILE *f = fopen(q, "w"); if (!f) { free(b); return; } bool done = false; size_t n = strlen(key);
	if (!*value) value = "-";
	if (!b) fprintf(f, "# The desktop of Vatra OS. Change it here or in Settings, both count at once.\n# Own shortcuts: bind Super+b firefox\n");
	while (s && (l = strsep(&s, "\n"))) { if (!s && !*l) break; if (!strncmp(l, key, n) && l[n] == ' ') { if (!done) fprintf(f, "%s %s\n", key, value); done = true; } else fprintf(f, "%s\n", l); }
	if (!done) fprintf(f, "%s %s\n", key, value);
	fflush(f); fsync(fileno(f)); fclose(f); rename(q, p); free(b);
}
// The nth line that begins with this word becomes another one, or goes. Used for shortcuts of one's own
static void store_nth(const char *word, int nth, const char *line) {
	char p[340], q[340]; snprintf(p, sizeof p, "%s/settings", settings_dir()); snprintf(q, sizeof q, "%s/.settings", settings_dir()); char *b = slurp(p), *s = b, *l; FILE *f = fopen(q, "w"); if (!f) { free(b); return; } size_t n = strlen(word); int k = 0; bool done = false;
	while (s && (l = strsep(&s, "\n"))) { if (!s && !*l) break; if (!strncmp(l, word, n) && l[n] == ' ' && k++ == nth) { if (*line) fprintf(f, "%s\n", line); done = true; } else fprintf(f, "%s\n", l); }
	if (!done && *line) fprintf(f, "%s\n", line); fflush(f); fsync(fileno(f)); fclose(f); rename(q, p); free(b);
}
static void store_num(const char *key, int v) { char t[16]; snprintf(t, 16, "%d", v); store(key, t); }
static void keep(void *at) { for (int i = 0; i < OPTIONS; i++) if (at == (void *)options[i].num) store_num(options[i].key, *options[i].num); else if (at == options[i].str) store(options[i].key, options[i].str); }
#include <sys/stat.h>
#include "looks.h"
