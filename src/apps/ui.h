// A window with drawing, mouse, keys, text fields, menus, questions and running programs. Everything Vatra's own programs need, in one small file.
// A frame function draws the whole window and answers the input at the same place: if (button(...)) do_it();
#define _GNU_SOURCE
#include <cairo.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input-event-codes.h>
#include <math.h>
#include <pango/pangocairo.h>
#include <poll.h>
#include <pthread.h>
#include <setjmp.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <jpeglib.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/timerfd.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client.h>
#include <wayland-cursor.h>
#include <xkbcommon/xkbcommon.h>
#include "xdg-shell-client.h"
#include "xdg-decoration-client.h"
#include "../desk/options.h"
#include "../desk/pictures.h"
#include "../desk/draw.h"
enum { CTRL = 1, SHIFT = 2, ALT = 4, LOGO = 8 };
struct field { char t[4096]; int at, from; bool secret, all; double shift; const char *hint; };
struct job { pid_t pid; int out, in; char buf[8192]; size_t have; void (*line)(char *); void (*done)(int); bool on; };
static struct {
	struct wl_display *dpy; struct wl_registry *reg; struct wl_compositor *comp; struct wl_shm *shm; struct wl_seat *seat; struct wl_pointer *ptr; struct wl_keyboard *kbd; struct xdg_wm_base *base; struct zxdg_decoration_manager_v1 *deco; struct wl_data_device_manager *ddm; struct wl_data_device *dd; struct wl_data_offer *offer, *sel;
	struct wl_surface *surf, *csurf; struct xdg_surface *xs; struct xdg_toplevel *top; struct wl_cursor_theme *cur; struct wl_callback *cb; uint32_t serial, enter; const char *cursor, *cursor_now;
	struct { struct wl_buffer *b; void *p; int w, h; size_t n; bool busy; } buf[3];
	int w, h; double W, H; bool ready, quit, dirty; void (*frame)(void); void (*tick)(void); double tick_every, tick_at; bool (*leave)(void);
	struct xkb_context *xc; struct xkb_keymap *xm; struct xkb_state *xst; int rate, delay, rfd; uint32_t rkey;
	cairo_t *cr; double mx, my, rx, ry; bool down, press, release, rpress, dbl, blank; uint32_t t_click; double wheel; xkb_keysym_t sym; char utf[16]; int mods; bool again; void *hold; struct field *focus; char *clip;
	double sx_press, sy_press; char title[200]; int drag_from;
} u;
static struct job jobs[4];
static double now_s(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static void again(void) { u.dirty = true; }
static void set_title(const char *t) { if (!strcmp(t, u.title)) return; snprintf(u.title, sizeof u.title, "%s", t); if (u.top) xdg_toplevel_set_title(u.top, u.title); }
static void tell_desk(const char *t) { char p[300]; const char *r = getenv("XDG_RUNTIME_DIR"); if (!r) return; snprintf(p, 300, "%s/orbit-say", r); int f = open(p, O_WRONLY | O_NONBLOCK | O_CLOEXEC); if (f < 0) return; ssize_t n = write(f, t, strlen(t)); (void)n; close(f); }
static void run_free(const char *cmd) { char own_[6000]; if (!strncmp(cmd, "foot", 4) && (cmd[4] == ' ' || !cmd[4])) { char t[400]; terminal(t, 400); snprintf(own_, 6000, "%s%s", t, cmd + 4); cmd = own_; } if (fork() == 0) { setsid(); if (fork() == 0) { execl("/bin/sh", "sh", "-c", cmd, (char *)NULL); _exit(1); } _exit(0); } wait(NULL); }
static char *quoted(const char *s) { static char b[4][4300]; static int k; k = (k + 1) % 4; char *o_ = b[k]; *o_++ = '\''; for (; *s && o_ < b[k] + 4290; s++) if (*s == '\'') { memcpy(o_, "'\\''", 4); o_ += 4; } else *o_++ = *s; *o_++ = '\''; *o_ = 0; return b[k]; }
static const char *size_text(double n) { static char b[4][32]; static int k; k = (k + 1) % 4; const char *un[] = {"bytes", "KB", "MB", "GB", "TB"}; int i = 0; while (n >= 1000 && i < 4) { n /= 1024; i++; } snprintf(b[k], 32, i && n < 10 ? "%.1f %s" : "%.0f %s", n, un[i]); return b[k]; }

static char *slurp_all(const char *p) { FILE *f = fopen(p, "r"); struct stat s; if (!f || fstat(fileno(f), &s)) { if (f) fclose(f); return NULL; } char *b = malloc(s.st_size + 1); size_t n = fread(b, 1, s.st_size, f); b[n] = 0; fclose(f); return b; }
/* ---------- widgets ---------- */
static bool inside(double x, double y, double w, double h) { return !u.blank && u.mx >= x && u.mx < x + w && u.my >= y && u.my < y + h; }
static bool clicked(double x, double y, double w, double h) { return u.press && inside(x, y, w, h); }
static bool key(xkb_keysym_t k, int mods) { if (u.blank || !u.sym || xkb_keysym_to_lower(u.sym) != xkb_keysym_to_lower(k) || (u.mods & (CTRL | ALT | SHIFT)) != mods) return false; u.sym = 0; u.utf[0] = 0; return true; }
static void word_(const char *t, double x, double y, double size, int weight, color c) { text(u.cr, t, x, y, size, weight, 0, 0, c, 1); }
enum { PLAIN, STRONG, DANGER, FLAT, OFF };
static bool button(const char *sg, const char *t, double x, double y, double *w_, int kind) { // y is the middle. *w_ 0 finds the width, and leaves it there
	double w = *w_ ? *w_ : (*t ? width_of(t, 15, 620) + 28 : 36) + (*sg && *t ? 24 : 0), h = 36; *w_ = w; bool on = kind != OFF && inside(x, y - h / 2, w, h); color k = ink;
	if (kind == STRONG || kind == DANGER) { box(u.cr, x, y - h / 2, w, h, kind == DANGER ? hex("c2352a") : hot, 1); k = kind == DANGER ? white : over_hot; if (on) box(u.cr, x, y + h / 2 - 3, w, 3, ink, 1); } else if (kind == FLAT) { if (on) box(u.cr, x, y - h / 2, w, h, line, 1); } else if (kind != OFF || *t) { if (on) box(u.cr, x, y - h / 2, w, h, shade, 1); rim(u.cr, x, y - h / 2, w, h, line, 1.5); } if (kind == OFF) k = soft;
	if (*sg) sign(u.cr, sg, *t ? x + 21 : x + w / 2, y, 19, k, 1.7); if (*t) text(u.cr, t, *sg ? x + 37 : x + w / 2, y, 15, 620, *sg ? 0 : 1, 0, k, kind == OFF ? .6 : 1); if (on) u.cursor = "pointer"; return on && u.press;
}
static bool push(const char *sg, const char *t, double x, double y, int kind) { double w = 0; return button(sg, t, x, y, &w, kind); }
static double push_wide(const char *sg, const char *t) { return (*t ? width_of(t, 15, 620) + 28 : 36) + (*sg && *t ? 24 : 0); }
static bool push_right(const char *sg, const char *t, double *right, double y, int kind) { double w = push_wide(sg, t); *right -= w; bool r = button(sg, t, *right, y, &w, kind); *right -= 8; return r; }
static void progress(double x, double y, double w, double f) { box(u.cr, x, y - 3, w, 6, line, 1); box(u.cr, x, y - 3, w * fmin(1, fmax(0, f)), 6, hot, 1); }
static int chars_before(const char *s, int at) { do at--; while (at > 0 && (s[at] & 0xC0) == 0x80); return at < 0 ? 0 : at; }
static int chars_after(const char *s, int at) { if (!s[at]) return at; do at++; while ((s[at] & 0xC0) == 0x80); return at; }
static void field_set(struct field *f, const char *t) { snprintf(f->t, sizeof f->t, "%s", t); f->at = f->from = strlen(f->t); }
static void field_cut(struct field *f) { int a = f->at < f->from ? f->at : f->from, b = f->at < f->from ? f->from : f->at; memmove(f->t + a, f->t + b, strlen(f->t + b) + 1); f->at = f->from = a; }
static void field_put(struct field *f, const char *t) { field_cut(f); size_t n = 0; while (t[n] && (unsigned char)t[n] >= 32) n++; if (strlen(f->t) + n + 1 >= sizeof f->t) return; memmove(f->t + f->at + n, f->t + f->at, strlen(f->t + f->at) + 1); memcpy(f->t + f->at, t, n); f->at += n; f->from = f->at; }
static void clip_set(const char *t); static char *clip_get(void);
static double field_x(struct field *f, int at, double size) { char b[4096]; if (f->secret) { int n = 0; for (int i = 0; i < at; i++) n += (f->t[i] & 0xC0) != 0x80; return n * 12; } snprintf(b, sizeof b, "%.*s", at, f->t); size_t n = strlen(b); bool sp = n && b[n - 1] == ' '; double w = 0; if (sp) { b[n] = '.'; b[n + 1] = 0; w = -width_of(".", size, 520); } return n ? width_of(b, size, 520) + w : 0; }
static bool field(struct field *f, double x, double y, double w) { // y is the middle. True when Enter was pressed
	const double size = 16; bool on = u.focus == f, enter = false, ch = false; if (clicked(x, y - 19, w, 38)) { u.focus = f; on = true; int best = 0; double bd = 1e9; for (int i = 0;; i = chars_after(f->t, i)) { double q = fabs(field_x(f, i, size) - f->shift - (u.mx - x - 12)); if (q < bd) { bd = q; best = i; } if (!f->t[i]) break; } f->at = best; if (!(u.mods & SHIFT)) f->from = best; if (u.dbl) { f->from = 0; f->at = strlen(f->t); } } if (inside(x, y - 19, w, 38)) u.cursor = "text";
	if (on && u.sym && !u.blank) { bool c = u.mods & CTRL, s = u.mods & SHIFT; ch = true; int n = strlen(f->t);
		switch (u.sym) { case XKB_KEY_Return: case XKB_KEY_KP_Enter: enter = true; break; case XKB_KEY_Left: f->at = c ? 0 : f->at != f->from && !s ? (f->at < f->from ? f->at : f->from) : chars_before(f->t, f->at); if (!s) f->from = f->at; break; case XKB_KEY_Right: f->at = c ? n : f->at != f->from && !s ? (f->at > f->from ? f->at : f->from) : chars_after(f->t, f->at); if (!s) f->from = f->at; break; case XKB_KEY_Home: f->at = 0; if (!s) f->from = 0; break; case XKB_KEY_End: f->at = n; if (!s) f->from = n; break;
			case XKB_KEY_BackSpace: if (f->at == f->from) f->from = c ? 0 : chars_before(f->t, f->at); field_cut(f); break; case XKB_KEY_Delete: if (f->at == f->from) f->from = chars_after(f->t, f->at); field_cut(f); break;
			default: { xkb_keysym_t l = xkb_keysym_to_lower(u.sym); if (c && l == XKB_KEY_a) { f->from = 0; f->at = n; } else if (c && (l == XKB_KEY_c || l == XKB_KEY_x) && f->at != f->from && !f->secret) { char b[4096]; int a = f->at < f->from ? f->at : f->from, e = f->at < f->from ? f->from : f->at; snprintf(b, sizeof b, "%.*s", e - a, f->t + a); clip_set(b); if (l == XKB_KEY_x) field_cut(f); } else if (c && l == XKB_KEY_v) { char *t = clip_get(); if (t) field_put(f, t); free(t); } else if (!(u.mods & (CTRL | ALT | LOGO)) && (unsigned char)u.utf[0] >= 32 && u.utf[0] != 127) field_put(f, u.utf); else ch = false; } }
		if (ch) { u.sym = 0; u.utf[0] = 0; } }
	box(u.cr, x, y - 19, w, 38, paper, 1); rim(u.cr, x, y - 19, w, 38, on ? ink : line, on ? 2 : 1.5); cairo_save(u.cr); cairo_rectangle(u.cr, x + 8, y - 17, w - 16, 34); cairo_clip(u.cr); double cx = field_x(f, f->at, size); if (cx - f->shift > w - 26) f->shift = cx - w + 26; if (cx - f->shift < 0) f->shift = cx; double x0 = x + 12 - f->shift;
	if (on && f->at != f->from) { double a = field_x(f, f->from, size); box(u.cr, x0 + fmin(a, cx), y - 12, fabs(a - cx), 24, hot, .35); } if (!f->t[0] && f->hint) text(u.cr, f->hint, x + 12, y, size, 480, 0, (int)w - 20, soft, 1); else if (f->secret) { int n = 0; for (char *p = f->t; *p; p++) n += (*p & 0xC0) != 0x80; for (int i = 0; i < n; i++) box(u.cr, x0 + i * 12, y - 4, 8, 8, ink, 1); } else text(u.cr, f->t, x0, y, size, 520, 0, 0, ink, 1); if (on) box(u.cr, x0 + cx, y - 11, 2, 22, hot, 1); cairo_restore(u.cr); return enter;
}
// A part of the window that scrolls. Between the two calls everything is drawn moved by -*at
static struct { double x, y, w, h, tall, *at; } area;
static double scroll_begin(double x, double y, double w, double h, double tall, double *at) { if (inside(x, y, w, h) && u.wheel) { *at += u.wheel; u.wheel = 0; } if (*at > tall - h) *at = tall - h; if (*at < 0) *at = 0; area.x = x; area.y = y; area.w = w; area.h = h; area.tall = tall; area.at = at; cairo_save(u.cr); cairo_rectangle(u.cr, x, y, w, h); cairo_clip(u.cr); return y - *at; }
static bool in_area(double y, double h) { return y + h > area.y && y < area.y + area.h; }
static bool area_mouse(void) { return u.my >= area.y && u.my < area.y + area.h; }
static void scroll_end(void) {
	cairo_restore(u.cr); if (area.tall <= area.h) return; double h = fmax(30, area.h * area.h / area.tall), y = area.y + (area.h - h) * *area.at / (area.tall - area.h); bool on = u.hold == area.at || inside(area.x + area.w - 14, area.y, 14, area.h); box(u.cr, area.x + area.w - (on ? 9 : 6), y, on ? 7 : 4, h, soft, on ? .9 : .5);
	if (clicked(area.x + area.w - 14, area.y, 14, area.h)) u.hold = area.at; if (u.hold == area.at && u.down) { *area.at = fmin(area.tall - area.h, fmax(0, (u.my - area.y - h / 2) / (area.h - h) * (area.tall - area.h))); again(); }
}

/* ---------- menus and questions above the window ---------- */
struct choice { char t[90], sg[14]; int id; bool off, on, line; }; static struct choice pop[30]; static int pop_n, pop_pick = -1; static double pop_x, pop_y; static void (*pop_go)(int);
static void pop_begin(void (*go)(int)) { pop_n = 0; pop_go = go; pop_pick = -1; } static struct choice *pop_add(const char *sg, const char *t, int id) { struct choice *c = &pop[pop_n < 29 ? pop_n++ : 29]; memset(c, 0, sizeof *c); snprintf(c->t, 90, "%s", t); snprintf(c->sg, 14, "%s", sg); c->id = id; return c; } static bool pop_on; static void pop_show(double x, double y) { pop_x = x; pop_y = y; pop_on = pop_n > 0; again(); }
static struct { bool on, has; char title[120], note[600]; struct field f; struct { char t[40]; int kind; } b[3]; int n; void (*go)(int, const char *); } dlg;
static void ask(const char *t, const char *note, void (*go)(int, const char *)) { memset(&dlg, 0, sizeof dlg); snprintf(dlg.title, 120, "%s", t); snprintf(dlg.note, 600, "%s", note); dlg.go = go; dlg.on = true; again(); }
static void ask_button(const char *t, int kind) { snprintf(dlg.b[dlg.n].t, 40, "%s", t); dlg.b[dlg.n++].kind = kind; }
static void ask_field(const char *t, bool secret, const char *hint) { dlg.has = true; field_set(&dlg.f, t); dlg.f.from = 0; dlg.f.secret = secret; dlg.f.hint = hint; u.focus = &dlg.f; }
static void say_ok(int i, const char *t) {} static void tell(const char *t, const char *note) { char b[600]; snprintf(b, 600, "%s", note); if (*b >= 'a' && *b <= 'z') *b -= 32; ask(t, b, say_ok); ask_button("OK", STRONG); }
static struct { char t[200]; double until; } hint_; static void hint(const char *t) { snprintf(hint_.t, 200, "%s", t); hint_.until = now_s() + 4; again(); }
static void overlays(void) {
	if (*hint_.t) { double w = width_of(hint_.t, 15.5, 600) + 44; box(u.cr, (u.W - w) / 2, u.H - 62, w, 42, ink, 1); box(u.cr, (u.W - w) / 2, u.H - 62, 4, 42, hot, 1); text(u.cr, hint_.t, u.W / 2, u.H - 41, 15.5, 600, 1, 0, paper, 1); if (now_s() > hint_.until) hint_.t[0] = 0; }
	if (pop_on) { double w = 180; for (int i = 0; i < pop_n; i++) w = fmax(w, width_of(pop[i].t, 15, 560) + 70); double h = pop_n * 34 + 10, x = fmax(4, fmin(pop_x, u.W - w - 4)), y = fmax(4, fmin(pop_y, u.H - h - 4)); box(u.cr, x, y, w, h, paper, 1); rim(u.cr, x, y, w, h, soft, 1); box(u.cr, x, y, 3, h, hot, 1);
		int go = -1; if (u.sym == XKB_KEY_Down) pop_pick = (pop_pick + 1) % pop_n; if (u.sym == XKB_KEY_Up) pop_pick = (pop_pick + pop_n - 1 + (pop_pick < 0)) % pop_n; if (u.sym == XKB_KEY_Return && pop_pick >= 0) go = pop_pick; if (u.sym == XKB_KEY_Escape) pop_on = false;
		for (int i = 0; i < pop_n; i++) { double yy = y + 5 + i * 34; if (inside(x, yy, w, 34)) { pop_pick = i; if (u.press || (u.release && fabs(u.mx - u.sx_press) + fabs(u.my - u.sy_press) > 8)) go = i; } bool p = i == pop_pick && !pop[i].off; if (p) box(u.cr, x + 3, yy, w - 3, 34, ink, 1); if (pop[i].line) box(u.cr, x + 14, yy, w - 24, 1, line, 1); color k = pop[i].off ? soft : p ? paper : ink; sign(u.cr, pop[i].on ? "check" : pop[i].sg, x + 25, yy + 17, 17, k, 1.6); text(u.cr, pop[i].t, x + 46, yy + 17, 15, 560, 0, 0, k, pop[i].off ? .6 : 1); }
		if (go >= 0 && !pop[go].off) { pop_on = false; void (*f)(int) = pop_go; f(pop[go].id); again(); } else if ((u.press || u.rpress) && !inside(x, y, w, h)) { pop_on = false; again(); } return; }
	if (dlg.on) { fill(u.cr, shade, .72); cairo_paint(u.cr); double w = fmin(520, u.W - 30), nh = *dlg.note ? lines(u.cr, dlg.note, 0, -4000, 15.5, 480, (int)w - 60, 12, soft) + 10 : 0, h = 74 + nh + (dlg.has ? 56 : 0) + 66, x = (u.W - w) / 2, y = fmax(10, (u.H - h) / 2 - 20); box(u.cr, x, y, w, h, paper, 1); rim(u.cr, x, y, w, h, line, 1); box(u.cr, x, y, w, 4, hot, 1); text(u.cr, dlg.title, x + 30, y + 42, 22, 700, 0, (int)w - 60, ink, 1); if (*dlg.note) lines(u.cr, dlg.note, x + 30, y + 68, 15.5, 480, (int)w - 60, 12, soft);
		int go = -1; if (dlg.has) { u.focus = &dlg.f; if (field(&dlg.f, x + 30, y + 70 + nh + 22, w - 60)) go = dlg.n - 1; } double r = x + w - 30; for (int i = dlg.n - 1; i >= 0; i--) if (push_right("", dlg.b[i].t, &r, y + h - 40, dlg.b[i].kind)) go = i; if (u.sym == XKB_KEY_Escape) go = 0; else if (u.sym == XKB_KEY_Return && !dlg.has && dlg.b[dlg.n - 1].kind != DANGER) go = dlg.n - 1;
		if (go >= 0) { dlg.on = false; u.focus = NULL; char t[4096]; snprintf(t, sizeof t, "%s", dlg.f.t); explicit_bzero(dlg.f.t, sizeof dlg.f.t); void (*f)(int, const char *) = dlg.go; f(dlg.n == 1 ? 0 : go, t); explicit_bzero(t, sizeof t); again(); } }
}

/* ---------- drawing a frame ---------- */
static void buf_free(void *q, struct wl_buffer *b) { *(bool *)q = false; } static const struct wl_buffer_listener buf_l = {buf_free};
static void ui_theme(void) { theme(); }
static void frame_done(void *q, struct wl_callback *c, uint32_t t) { wl_callback_destroy(c); u.cb = NULL; } static const struct wl_callback_listener frame_l = {frame_done};
static void clear_input(void) { u.press = u.release = u.rpress = u.dbl = false; u.wheel = 0; u.sym = 0; u.utf[0] = 0; }
static void one_frame(void) { u.cursor = "default"; bool top = pop_on || dlg.on; u.blank = top; cairo_save(u.cr); fill(u.cr, paper, 1); cairo_paint(u.cr); cairo_scale(u.cr, K, K); u.frame(); u.blank = false; if (top) u.cursor = "default"; if (top || pop_on || dlg.on) { if (!top) clear_input(); overlays(); } else overlays(); cairo_restore(u.cr); }
static void present(void) {
	if (!u.ready) return; int i = 0; while (i < 3 && (u.buf[i].busy)) i++; u.W = u.w / K; u.H = u.h / K;
	if (i == 3) { // no free picture yet. What was pressed must not get lost, so the frame runs without being seen
		if (u.sym || u.press || u.release || u.rpress || u.wheel) { cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 1, 1); u.cr = cairo_create(s); one_frame(); clear_input(); cairo_destroy(u.cr); u.cr = NULL; cairo_surface_destroy(s); } u.dirty = true; return; }
	 int st = u.w * 4; size_t n = (size_t)st * u.h;
	if (u.buf[i].w != u.w || u.buf[i].h != u.h) { if (u.buf[i].b) { wl_buffer_destroy(u.buf[i].b); munmap(u.buf[i].p, u.buf[i].n); } int f = memfd_create("vatra", MFD_CLOEXEC); if (f < 0 || ftruncate(f, n)) exit(1); u.buf[i].p = mmap(NULL, n, PROT_READ | PROT_WRITE, MAP_SHARED, f, 0); struct wl_shm_pool *p = wl_shm_create_pool(u.shm, f, n); u.buf[i].b = wl_shm_pool_create_buffer(p, 0, u.w, u.h, st, WL_SHM_FORMAT_XRGB8888); wl_shm_pool_destroy(p); close(f); u.buf[i].w = u.w; u.buf[i].h = u.h; u.buf[i].n = n; wl_buffer_add_listener(u.buf[i].b, &buf_l, &u.buf[i].busy); }
	cairo_surface_t *s = cairo_image_surface_create_for_data(u.buf[i].p, CAIRO_FORMAT_RGB24, u.w, u.h, st); u.cr = cairo_create(s); u.dirty = false; one_frame(); clear_input(); for (int k = 0; u.dirty && k < 3 && !u.hold; k++) { u.dirty = false; one_frame(); } cairo_destroy(u.cr); u.cr = NULL; cairo_surface_destroy(s);
	u.buf[i].busy = true; wl_surface_attach(u.surf, u.buf[i].b, 0, 0); wl_surface_damage_buffer(u.surf, 0, 0, u.w, u.h); if (!u.cb) { u.cb = wl_surface_frame(u.surf); wl_callback_add_listener(u.cb, &frame_l, NULL); } wl_surface_commit(u.surf);
	if (u.cursor != u.cursor_now && u.ptr) { struct wl_cursor *c = wl_cursor_theme_get_cursor(u.cur, u.cursor); if (!c) c = wl_cursor_theme_get_cursor(u.cur, "default"); if (c) { struct wl_cursor_image *m = c->images[0]; wl_surface_attach(u.csurf, wl_cursor_image_get_buffer(m), 0, 0); wl_surface_damage(u.csurf, 0, 0, m->width, m->height); wl_surface_commit(u.csurf); wl_pointer_set_cursor(u.ptr, u.enter, u.csurf, m->hotspot_x, m->hotspot_y); } u.cursor_now = u.cursor; }
}

/* ---------- clipboard ---------- */
static void src_target(void *q, struct wl_data_source *s, const char *m) {} static void src_send(void *q, struct wl_data_source *s, const char *m, int fd) { if (u.clip) { size_t n = strlen(u.clip), k = 0; while (k < n) { ssize_t w = write(fd, u.clip + k, n - k); if (w <= 0) break; k += w; } } close(fd); } static void src_gone(void *q, struct wl_data_source *s) { wl_data_source_destroy(s); } static void src_a(void *q, struct wl_data_source *s) {} static void src_b(void *q, struct wl_data_source *s, uint32_t a) {}
static const struct wl_data_source_listener src_l = {src_target, src_send, src_gone, src_a, src_a, src_b}; static struct wl_data_source *my_src;
static void clip_set(const char *t) { free(u.clip); u.clip = strdup(t); if (!u.ddm || !u.dd) return; my_src = wl_data_device_manager_create_data_source(u.ddm); wl_data_source_add_listener(my_src, &src_l, NULL); wl_data_source_offer(my_src, "text/plain;charset=utf-8"); wl_data_source_offer(my_src, "UTF8_STRING"); wl_data_source_offer(my_src, "text/plain"); wl_data_device_set_selection(u.dd, my_src, u.serial); }
static void off_offer(void *q, struct wl_data_offer *o_, const char *m) { if (strstr(m, "text/plain") || !strcmp(m, "UTF8_STRING")) wl_data_offer_set_user_data(o_, (void *)(strstr(m, "utf-8") || wl_data_offer_get_user_data(o_) == (void *)2 ? 2L : 1L)); } static void off_a(void *q, struct wl_data_offer *o_, uint32_t a) {} static const struct wl_data_offer_listener off_l = {off_offer, off_a, off_a};
static void dd_offer(void *q, struct wl_data_device *a, struct wl_data_offer *o_) { wl_data_offer_add_listener(o_, &off_l, NULL); } static void dd_enter(void *q, struct wl_data_device *a, uint32_t s, struct wl_surface *f, wl_fixed_t x, wl_fixed_t y, struct wl_data_offer *o_) { u.offer = o_; } static void dd_leave(void *q, struct wl_data_device *a) { if (u.offer) wl_data_offer_destroy(u.offer); u.offer = NULL; } static void dd_motion(void *q, struct wl_data_device *a, uint32_t t, wl_fixed_t x, wl_fixed_t y) {} static void dd_drop(void *q, struct wl_data_device *a) {} static void dd_sel(void *q, struct wl_data_device *a, struct wl_data_offer *o_) { if (u.sel) wl_data_offer_destroy(u.sel); u.sel = o_; } static const struct wl_data_device_listener dd_l = {dd_offer, dd_enter, dd_leave, dd_motion, dd_drop, dd_sel};
static char *clip_get(void) { if (!u.sel) return NULL; int p[2]; if (pipe2(p, O_CLOEXEC)) return NULL; wl_data_offer_receive(u.sel, wl_data_offer_get_user_data(u.sel) == (void *)2 ? "text/plain;charset=utf-8" : "text/plain", p[1]); close(p[1]); wl_display_flush(u.dpy); size_t n = 0, cap = 4096; char *b = malloc(cap + 1); double end = now_s() + 2;
	fcntl(p[0], F_SETFL, O_NONBLOCK); while (now_s() < end && n < 32 << 20) { struct pollfd f[2] = {{p[0], POLLIN, 0}, {wl_display_get_fd(u.dpy), POLLIN, 0}}; poll(f, 2, 200); if (f[1].revents) { if (wl_display_dispatch(u.dpy) < 0) break; wl_display_flush(u.dpy); } if (!f[0].revents) continue; if (n == cap) b = realloc(b, (cap *= 2) + 1); ssize_t r = read(p[0], b + n, cap - n); if (r == 0) break; if (r > 0) n += r; else if (errno != EAGAIN) break; } close(p[0]); b[n] = 0; return b; }

/* ---------- what comes from the desktop ---------- */
static void p_enter(void *q, struct wl_pointer *p, uint32_t s, struct wl_surface *f, wl_fixed_t x, wl_fixed_t y) { u.enter = s; u.cursor_now = NULL; u.mx = wl_fixed_to_double(x) / K; u.my = wl_fixed_to_double(y) / K; u.dirty = true; } static void p_leave(void *q, struct wl_pointer *p, uint32_t s, struct wl_surface *f) { if (!u.down) { u.mx = u.my = -100; } u.dirty = true; } static void p_motion(void *q, struct wl_pointer *p, uint32_t t, wl_fixed_t x, wl_fixed_t y) { u.mx = wl_fixed_to_double(x) / K; u.my = wl_fixed_to_double(y) / K; u.dirty = true; }
static void p_button(void *q, struct wl_pointer *p, uint32_t s, uint32_t t, uint32_t b, uint32_t st) { u.serial = s; if (b == BTN_LEFT) { u.down = st; if (st) { u.press = true; u.dbl = t - u.t_click < 380 && fabs(u.mx - u.sx_press) < 5 && fabs(u.my - u.sy_press) < 5; u.t_click = u.dbl ? 0 : t; u.sx_press = u.mx; u.sy_press = u.my; } else u.release = true; } else if (b == BTN_RIGHT && st) u.rpress = true; else if (b == BTN_SIDE && st) { u.sym = XKB_KEY_Left; u.mods = ALT; } present(); if (!u.down && u.hold) { u.hold = NULL; u.dirty = true; } }
static void p_axis(void *q, struct wl_pointer *p, uint32_t t, uint32_t a, wl_fixed_t v) { if (a == 0) { u.wheel += wl_fixed_to_double(v) * 4; u.dirty = true; } } static void p_x(void *q, struct wl_pointer *p) {} static void p_y(void *q, struct wl_pointer *p, uint32_t a) {} static void p_z(void *q, struct wl_pointer *p, uint32_t a, uint32_t b) {} static void p_d(void *q, struct wl_pointer *p, uint32_t a, int32_t b) {}
static const struct wl_pointer_listener ptr_l = {p_enter, p_leave, p_motion, p_button, p_axis, p_x, p_y, p_z, p_d};
static void k_map(void *q, struct wl_keyboard *k, uint32_t f, int fd, uint32_t n) { char *m = mmap(NULL, n, PROT_READ, MAP_PRIVATE, fd, 0); if (m != MAP_FAILED) { if (u.xst) xkb_state_unref(u.xst); if (u.xm) xkb_keymap_unref(u.xm); u.xm = xkb_keymap_new_from_string(u.xc, m, XKB_KEYMAP_FORMAT_TEXT_V1, 0); u.xst = u.xm ? xkb_state_new(u.xm) : NULL; munmap(m, n); } close(fd); }
static void repeat(double first, double each) { struct itimerspec t = {{(long)each, (long)(fmod(each, 1) * 1e9)}, {(long)first, (long)(fmod(first, 1) * 1e9)}}; timerfd_settime(u.rfd, 0, &t, NULL); }
static void k_enter(void *q, struct wl_keyboard *k, uint32_t s, struct wl_surface *f, struct wl_array *a) { u.serial = s; u.dirty = true; } static void k_leave(void *q, struct wl_keyboard *k, uint32_t s, struct wl_surface *f) { repeat(0, 0); u.dirty = true; }
static void type_(uint32_t c) { if (!u.xst) return; u.sym = xkb_state_key_get_one_sym(u.xst, c + 8); xkb_state_key_get_utf8(u.xst, c + 8, u.utf, sizeof u.utf); present(); }
static void k_key(void *q, struct wl_keyboard *k, uint32_t s, uint32_t t, uint32_t c, uint32_t st) { u.serial = s; if (st) { type_(c); if (u.xm && xkb_keymap_key_repeats(u.xm, c + 8) && u.rate > 0) { u.rkey = c; repeat(u.delay / 1000.0, 1.0 / u.rate); } } else if (c == u.rkey) repeat(0, 0); }
static void k_mods(void *q, struct wl_keyboard *k, uint32_t s, uint32_t a, uint32_t b, uint32_t c, uint32_t g) { if (!u.xst) return; xkb_state_update_mask(u.xst, a, b, c, 0, 0, g); u.mods = (xkb_state_mod_name_is_active(u.xst, XKB_MOD_NAME_CTRL, XKB_STATE_MODS_EFFECTIVE) > 0 ? CTRL : 0) | (xkb_state_mod_name_is_active(u.xst, XKB_MOD_NAME_SHIFT, XKB_STATE_MODS_EFFECTIVE) > 0 ? SHIFT : 0) | (xkb_state_mod_name_is_active(u.xst, XKB_MOD_NAME_ALT, XKB_STATE_MODS_EFFECTIVE) > 0 ? ALT : 0) | (xkb_state_mod_name_is_active(u.xst, XKB_MOD_NAME_LOGO, XKB_STATE_MODS_EFFECTIVE) > 0 ? LOGO : 0); }
static void k_rep(void *q, struct wl_keyboard *k, int32_t r, int32_t d_) { u.rate = r; u.delay = d_; } static const struct wl_keyboard_listener kbd_l = {k_map, k_enter, k_leave, k_key, k_mods, k_rep};
static void seat_caps(void *q, struct wl_seat *s, uint32_t c) { if ((c & WL_SEAT_CAPABILITY_POINTER) && !u.ptr) { u.ptr = wl_seat_get_pointer(s); wl_pointer_add_listener(u.ptr, &ptr_l, NULL); } if ((c & WL_SEAT_CAPABILITY_KEYBOARD) && !u.kbd) { u.kbd = wl_seat_get_keyboard(s); wl_keyboard_add_listener(u.kbd, &kbd_l, NULL); } } static void seat_name(void *q, struct wl_seat *s, const char *n) {} static const struct wl_seat_listener seat_l = {seat_caps, seat_name};
static void base_ping(void *q, struct xdg_wm_base *b, uint32_t s) { xdg_wm_base_pong(b, s); } static const struct xdg_wm_base_listener base_l = {base_ping};
static void reg_add(void *q, struct wl_registry *r, uint32_t n, const char *i, uint32_t v) {
#define BIND(ifc, field_, ver) else if (!strcmp(i, ifc##_interface.name)) u.field_ = wl_registry_bind(r, n, &ifc##_interface, v < ver ? v : ver)
	if (0) {} BIND(wl_compositor, comp, 4); BIND(wl_shm, shm, 1); BIND(wl_seat, seat, 5); BIND(xdg_wm_base, base, 2); BIND(zxdg_decoration_manager_v1, deco, 1); BIND(wl_data_device_manager, ddm, 3);
}
static void reg_del(void *q, struct wl_registry *r, uint32_t n) {} static const struct wl_registry_listener reg_l = {reg_add, reg_del};
static int next_w, next_h, fixed_w, fixed_h; static void xs_conf(void *q, struct xdg_surface *x, uint32_t s) { xdg_surface_ack_configure(x, s); if (next_w > 0 && next_h > 0 && !fixed_w) { u.w = next_w; u.h = next_h; } u.ready = true; present(); } static const struct xdg_surface_listener xs_l = {xs_conf};
static void t_conf(void *q, struct xdg_toplevel *t, int32_t w, int32_t h, struct wl_array *a) { next_w = w; next_h = h; } static void t_close(void *q, struct xdg_toplevel *t) { if (!u.leave || u.leave()) u.quit = true; u.dirty = true; } static const struct xdg_toplevel_listener top_l = {t_conf, t_close};

/* ---------- programs in the background ---------- */
static struct job *job_start(const char *cmd, void (*ln)(char *), void (*done)(int)) { // one shell line. Every line it says comes to ln, its end to done
	struct job *j = NULL; for (int i = 0; i < 4; i++) if (!jobs[i].on) { j = &jobs[i]; break; } if (!j) return NULL; int a[2], b[2]; if (pipe2(a, O_CLOEXEC) || pipe2(b, O_CLOEXEC)) return NULL; memset(j, 0, sizeof *j);
	if ((j->pid = fork()) == 0) { setsid(); dup2(b[0], 0); dup2(a[1], 1); dup2(a[1], 2); execl("/bin/sh", "sh", "-c", cmd, (char *)NULL); _exit(127); } close(a[1]); close(b[0]); j->out = a[0]; j->in = b[1]; fcntl(j->out, F_SETFL, O_NONBLOCK); j->line = ln; j->done = done; j->on = true; return j;
}
static void job_read(struct job *j) { for (;;) { ssize_t n = read(j->out, j->buf + j->have, sizeof j->buf - 1 - j->have); if (n < 0 && errno == EAGAIN) return; if (n > 0) { j->have += n; j->buf[j->have] = 0; char *s = j->buf, *e; while ((e = strpbrk(s, "\n\r"))) { *e = 0; if (j->line && *s) j->line(s); s = e + 1; } j->have -= s - j->buf; memmove(j->buf, s, j->have + 1); if (j->have >= sizeof j->buf - 1) j->have = 0; u.dirty = true; continue; } if (j->have && j->line) { j->buf[j->have] = 0; j->line(j->buf); } int st = 0; waitpid(j->pid, &st, 0); close(j->out); close(j->in); j->on = false; u.dirty = true; if (j->done) j->done(WIFEXITED(st) ? WEXITSTATUS(st) : 1); return; } }
// The same as root. If there is a password it is asked for in a window of ours and goes only to the program that checks it
static struct { char cmd[1200], why[200]; void (*line)(char *); void (*done)(int); struct job *j; } root_; static void root_ask(const char *note);
static void root_done(int r) { if (r == 77) { root_ask("That was not it. Try again."); return; } root_.j = NULL; if (root_.done) root_.done(r); }
static void root_go(const char *pw) { char c[1400]; snprintf(c, sizeof c, "exec sudo -S %s", root_.cmd); signal(SIGPIPE, SIG_IGN); root_.j = job_start(c, root_.line, root_done); if (root_.j && pw) { ssize_t n = write(root_.j->in, pw, strlen(pw)); n = write(root_.j->in, "\n", 1); (void)n; } }
static void root_answer(int i, const char *t) { if (i == 1) root_go(t); else if (root_.done) root_.done(130); }
static void root_ask(const char *note) { char t[400]; snprintf(t, 400, "%s%s%s", root_.why, *note ? "\n" : "", note); ask("Your password", t, root_answer); ask_field("", true, "Password"); ask_button("Cancel", PLAIN); ask_button("Go on", STRONG); }
static void root_run(const char *why, const char *cmd, void (*ln)(char *), void (*done)(int)) { snprintf(root_.cmd, sizeof root_.cmd, "%s", cmd); snprintf(root_.why, 200, "%s", why); root_.line = ln; root_.done = done; if (system("/usr/bin/orbit-check any") == 0) root_ask(""); else root_go(NULL); }

/* ---------- the window lives ---------- */
static bool ui_open(const char *id, const char *title_, int w, int h, void (*frame)(void)) {
	load_settings(); theme(); if (!(u.dpy = wl_display_connect(NULL))) { fprintf(stderr, "vatra: no desktop is running\n"); return false; } u.reg = wl_display_get_registry(u.dpy); wl_registry_add_listener(u.reg, &reg_l, NULL); wl_display_roundtrip(u.dpy); if (!u.comp || !u.shm || !u.base || !u.seat) return false; u.xc = xkb_context_new(0); u.rfd = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC | TFD_NONBLOCK); u.rate = 30; u.delay = 400; u.mx = u.my = -100;
	wl_seat_add_listener(u.seat, &seat_l, NULL); xdg_wm_base_add_listener(u.base, &base_l, NULL); if (u.ddm) { u.dd = wl_data_device_manager_get_data_device(u.ddm, u.seat); wl_data_device_add_listener(u.dd, &dd_l, NULL); } u.cur = wl_cursor_theme_load("Adwaita", px(o.cursor), u.shm); u.csurf = wl_compositor_create_surface(u.comp);
	u.surf = wl_compositor_create_surface(u.comp); u.xs = xdg_wm_base_get_xdg_surface(u.base, u.surf); xdg_surface_add_listener(u.xs, &xs_l, NULL); u.top = xdg_surface_get_toplevel(u.xs); xdg_toplevel_add_listener(u.top, &top_l, NULL); xdg_toplevel_set_app_id(u.top, id); set_title(title_); u.w = px(w); u.h = px(h); xdg_toplevel_set_min_size(u.top, px(320), px(240)); if (u.deco) zxdg_toplevel_decoration_v1_set_mode(zxdg_decoration_manager_v1_get_toplevel_decoration(u.deco, u.top), ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
	u.frame = frame; wl_surface_commit(u.surf); return true;
}
static void ui_fixed(int w, int h) { fixed_w = w; fixed_h = h; u.w = px(w); u.h = px(h); xdg_toplevel_set_min_size(u.top, u.w, u.h); xdg_toplevel_set_max_size(u.top, u.w, u.h); }
static int ui_loop(void) {
	int ino = inotify_init1(IN_NONBLOCK | IN_CLOEXEC); if (ino >= 0) inotify_add_watch(ino, settings_dir(), IN_CLOSE_WRITE | IN_MOVED_TO);
	while (!u.quit) {
		while (wl_display_prepare_read(u.dpy)) if (wl_display_dispatch_pending(u.dpy) < 0) return 1; if (u.dirty && !u.cb && u.ready && !(u.buf[0].busy && u.buf[1].busy && u.buf[2].busy)) { wl_display_cancel_read(u.dpy); present(); wl_display_flush(u.dpy); if (u.quit) break; continue; } if (wl_display_flush(u.dpy) < 0 && errno != EAGAIN) { wl_display_cancel_read(u.dpy); return 1; }
		struct pollfd f[7] = {{wl_display_get_fd(u.dpy), POLLIN, 0}, {u.rfd, POLLIN, 0}, {ino, POLLIN, 0}}; for (int i = 0; i < 4; i++) f[3 + i] = (struct pollfd){jobs[i].on ? jobs[i].out : -1, POLLIN, 0}; int wait_ = -1; if (u.tick) wait_ = (int)fmax(0, (u.tick_at - now_s()) * 1000); if (*hint_.t) wait_ = wait_ < 0 || wait_ > 1000 ? 1000 : wait_;
		if (poll(f, 7, wait_) < 0 && errno != EINTR) { wl_display_cancel_read(u.dpy); return 1; } if (f[0].revents) { if (wl_display_read_events(u.dpy) < 0) return 1; } else wl_display_cancel_read(u.dpy); if (wl_display_dispatch_pending(u.dpy) < 0) return 1;
		if (f[1].revents) { uint64_t n; if (read(u.rfd, &n, 8) == 8) type_(u.rkey); } if (f[2].revents) { char b[2048]; while (read(ino, b, sizeof b) > 0) {} double k = K; load_settings(); theme(); if (k != K) { if (fixed_w) ui_fixed(fixed_w, fixed_h); else { if (!next_w) { u.w = (int)(u.w * K / k); u.h = (int)(u.h * K / k); } xdg_toplevel_set_min_size(u.top, px(320), px(240)); } u.cur = wl_cursor_theme_load("Adwaita", px(o.cursor), u.shm); u.cursor_now = NULL; } u.dirty = true; } for (int i = 0; i < 4; i++) if (f[3 + i].revents && jobs[i].on) job_read(&jobs[i]);
		if (*hint_.t && now_s() > hint_.until) u.dirty = true; if (u.tick && now_s() >= u.tick_at) { u.tick_at = now_s() + u.tick_every; u.tick(); u.dirty = true; }
	} for (int i = 0; i < 4; i++) if (jobs[i].on) close(jobs[i].in); return 0;
}
