// orbit-desk: the desktop of Vatra OS. One program arranges the windows and draws the bar, the launcher, the settings, the frames and the lock.
// Built on wlroots 0.17.
#define _GNU_SOURCE
#include <cairo.h>
#include <ctype.h>
#include <dirent.h>
#include <drm_fourcc.h>
#include <fcntl.h>
#include <libinput.h>
#include <linux/input-event-codes.h>
#include <math.h>
#include <pango/pangocairo.h>
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <jpeglib.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <wayland-server-core.h>
#include <xf86drmMode.h>
#include <wlr/backend/drm.h>
#include <wlr/backend.h>
#include <wlr/backend/libinput.h>
#include <wlr/backend/session.h>
#include <wlr/interfaces/wlr_buffer.h>
#include <wlr/interfaces/wlr_keyboard.h>
#include <wlr/render/allocator.h>
#include <wlr/render/wlr_renderer.h>
#include <wlr/types/wlr_compositor.h>
#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_data_control_v1.h>
#include <wlr/types/wlr_data_device.h>
#include <wlr/types/wlr_input_device.h>
#include <wlr/types/wlr_keyboard.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_output_layout.h>
#include <wlr/types/wlr_pointer.h>
#include <wlr/types/wlr_primary_selection_v1.h>
#include <wlr/types/wlr_primary_selection.h>
#include <wlr/types/wlr_scene.h>
#include <wlr/types/wlr_screencopy_v1.h>
#include <wlr/types/wlr_seat.h>
#include <wlr/types/wlr_server_decoration.h>
#include <wlr/types/wlr_subcompositor.h>
#include <wlr/types/wlr_viewporter.h>
#include <wlr/types/wlr_xcursor_manager.h>
#include <wlr/types/wlr_xdg_decoration_v1.h>
#include <wlr/types/wlr_xdg_output_v1.h>
#include <wlr/types/wlr_xdg_shell.h>
#include <wlr/util/log.h>
#include <wlr/xwayland.h>
#include <xkbcommon/xkbcommon.h>
#define WITH_KEYS
#include "options.h"
#include "pictures.h"

#define LBAR o.bar_h
#define BLOW (o.bar_low && o.style != S_DOCK_)
#define LHEAD o.title_h
#define LPANEL 470
#define LROW 52
#define LTOP 142
// The styles of the bar: over the whole width, a slim bar with a dock below, everything in the middle, or a floating one
enum { S_WIDE_, S_DOCK_, S_MIDDLE_, S_ISLAND_ };
#define ISLE (o.style == S_ISLAND_ ? 8 : 0)
#define BAR px(LBAR + ISLE)
#define DOCKH (o.style == S_DOCK_ ? px(o.dock_size + 26) : 0)
#define LOW (o.hide ? 0 : DOCKH)
#define HEAD px(LHEAD)
#define PANEL px(LPANEL)
#define TOP (BLOW ? 0 : BAR)
#define SPACES 9
#define SHARE "/usr/share/orbit"

#include "draw.h"
#include "days.h"
#include "units.h"

/* ---------- pictures we draw ourselves ---------- */
struct canvas { struct wlr_buffer base; cairo_surface_t *img; };
static void canvas_free(struct wlr_buffer *b) { struct canvas *c = wl_container_of(b, c, base); cairo_surface_destroy(c->img); free(c); }
static bool canvas_open(struct wlr_buffer *b, uint32_t flags, void **data, uint32_t *format, size_t *stride) {
	struct canvas *c = wl_container_of(b, c, base);
	if (flags & WLR_BUFFER_DATA_PTR_ACCESS_WRITE) return false;
	*data = cairo_image_surface_get_data(c->img); *format = DRM_FORMAT_ARGB8888; *stride = cairo_image_surface_get_stride(c->img);
	return true;
}
static void canvas_close(struct wlr_buffer *b) {}
static const struct wlr_buffer_impl canvas_impl = {.destroy = canvas_free, .begin_data_ptr_access = canvas_open, .end_data_ptr_access = canvas_close};
static struct canvas *canvas_new(int w, int h) {
	struct canvas *c = calloc(1, sizeof *c);
	c->img = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w > 0 ? w : 1, h > 0 ? h : 1);
	wlr_buffer_init(&c->base, &canvas_impl, w > 0 ? w : 1, h > 0 ? h : 1);
	return c;
}
// Hands the finished picture to the screen and lets go of the old one
static void canvas_show(struct canvas *c, cairo_t *cr, struct wlr_scene_buffer *at) { cairo_destroy(cr); cairo_surface_flush(c->img); wlr_scene_buffer_set_buffer(at, &c->base); wlr_buffer_drop(&c->base); }
static cairo_t *pen(struct canvas *c) { cairo_t *cr = cairo_create(c->img); cairo_scale(cr, K, K); return cr; }
/* ---------- everything we know ---------- */
enum { ON_NOTHING, ON_WINDOW, ON_HEAD, ON_CLOSE, ON_BAR, ON_PANEL, ON_SHEET, ON_LOCK, ON_MIN, ON_MAX, ON_MENU, ON_ASK, ON_OVER, ON_SIDE, ON_NOTE, ON_PREV, ON_BOARD, ON_DOCK };
enum { BAR_MARK, BAR_SPACE, BAR_LAYOUT, BAR_SOUND, BAR_LOAD, BAR_CLOCK, BAR_TASK, BAR_NET, BAR_NOTES };
enum { HOLD_NOT, HOLD_MOVE, HOLD_SIZE, HOLD_DIVIDER, HOLD_SLIDER, HOLD_SIDE, HOLD_AREA };
struct entry { char name[64], note[96], run[256], id[64], wm[64], icon[128], cats[96]; bool ask, hidden, get; };
struct window {
	struct wl_list link;
	struct wlr_xdg_toplevel *top; struct wlr_xwayland_surface *xw; // one of the two
	struct wlr_scene_tree *tree, *body, *pops;
	struct wlr_scene_buffer *head, *sh[8]; // sh: its shadow, four edges and four corners
	int space, x, y, w, h, gw; // the wanted place, and the width the head was drawn for
	double cx, cy;             // where it is right now
	struct wlr_box f, before;  // its place when it floats, and the one before it was made large
	bool mapped, floating, full, active, drawn_active, own, sized, small, large, hid; // own: it draws its own title bar. hid: made small by "show the desktop"
	double used; int hot, drawn_hot; // when it was used last, and the button under the pointer
	char drawn[128];
	struct wl_listener map, unmap, commit, destroy, title, fullscreen, maximize, minimize, move, resize, associate, dissociate, configure, activate;
};
struct keyboard { struct wl_list link; struct wlr_keyboard *kb; struct wl_listener mods, key, destroy; };
struct mouse { struct wl_list link; struct wlr_input_device *dev; struct wl_listener destroy; };
struct output { struct wl_list link; struct wlr_output *out; struct wl_listener frame, state, destroy; };
struct kde { struct wlr_server_decoration *deco; struct wl_listener mode, destroy; };

static struct {
	struct wl_display *display; struct wlr_backend *backend; struct wlr_renderer *renderer; struct wlr_allocator *allocator; struct wlr_compositor *compositor;
	struct wlr_scene *scene; struct wlr_scene_output_layout *scene_layout; struct wlr_output_layout *layout;
	struct wlr_scene_rect *glow; double osd; struct wlr_scene_tree *back, *stage, *space[SPACES], *loose, *ui, *over;
	struct wlr_scene_buffer *wall, *empty, *bar, *panel, *sheet, *toast, *lock, *menu, *ask, *swit, *over_, *side, *pops, *prev, *board, *dock; struct wlr_scene_rect *hint;
	struct wlr_xdg_shell *xdg; struct wlr_xwayland *x; struct wlr_cursor *cursor; struct wlr_xcursor_manager *cursors; struct wlr_seat *seat; struct wlr_server_decoration_manager *kde;
	struct wl_list windows, keyboards, mice, outputs;
	int now, w, h, how[SPACES]; double ratio[SPACES];
	struct window *focus[SPACES];
	int hold; struct window *held; double gx, gy; struct wlr_box start; uint32_t edges; int snap; uint32_t clicked;
	bool open; double shown; char query[128]; int pick, count, top; struct entry *all, *hits[64]; int n; struct entry sum, found[8], *asking; char *archive; size_t archive_len; time_t archive_time;
	bool settings; double sheet_shown; bool side_open; double side_shown; int fit_w, fit_h; char trial[24], before_trial[24]; struct window *warm; int warm_part; bool picking; int cat; double gather;
	bool lonely; // Super was pressed and nothing else since
	double cpu, mem; bool net; char clock[64]; int sound; bool mute;
	struct { double a, b; int what, i; } zone[32]; int zones;
	double toast_until, touched; char wall_now[300]; bool wall_dark; char *text;
	bool locked, wrong, empty_lock; char secret[128]; pid_t check;
	double last; bool moving; int group; uint32_t ate; bool dock_up; double dock_shown;
	struct wl_event_source *second; struct wlr_session *session;
	struct wl_listener new_output, new_xdg, new_x, x_ready, motion, motion_abs, button, axis, cframe, new_input, req_cursor, req_sel, req_psel, new_deco, new_kde;
} d;
#define ON(sig, field, fn) do { (field).notify = fn; wl_signal_add(sig, &(field)); } while (0)

static double seconds(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static void redraw(void) { struct output *q; wl_list_for_each(q, &d.outputs, link) wlr_output_schedule_frame(q->out); }
static void spawn(const char *cmd) {
	char b[900], t[300]; if (!strncmp(cmd, "foot", 4) && (cmd[4] == ' ' || !cmd[4])) { terminal(t, sizeof t); snprintf(b, sizeof b, "exec %s%s", t, cmd + 4); cmd = b; }
	pid_t first = fork(); if (first == 0) { setsid(); sigset_t s; sigemptyset(&s); sigprocmask(SIG_SETMASK, &s, NULL); signal(SIGCHLD, SIG_DFL); if (fork() == 0) { execl("/bin/sh", "sh", "-c", cmd, (char *)NULL); _exit(1); } _exit(0); }
	if (first > 0) waitpid(first, NULL, 0); // it ends at once, the program itself belongs to the init
}

/* ---------- windows of both kinds ---------- */
static struct wlr_surface *surface(struct window *v) { return v->xw ? v->xw->surface : v->top->base->surface; }
static const char *title(struct window *v) { const char *t = v->xw ? (v->xw->title ? v->xw->title : v->xw->class) : v->top->title ? v->top->title : v->top->app_id; return t ? t : ""; }
static void be_active(struct window *v, bool on) { if (v->xw) { wlr_xwayland_surface_activate(v->xw, on); if (on) wlr_xwayland_surface_restack(v->xw, NULL, XCB_STACK_MODE_ABOVE); } else wlr_xdg_toplevel_set_activated(v->top, on); }
static void ask_close(struct window *v) { if (v->xw) wlr_xwayland_surface_close(v->xw); else wlr_xdg_toplevel_send_close(v->top); }
static void size_of(struct window *v, struct wlr_box *g) { if (v->xw) *g = (struct wlr_box){0, 0, v->xw->width, v->xw->height}; else wlr_xdg_surface_get_geometry(v->top->base, g); }
static bool floats(struct window *v) { return v->floating || d.how[v->space] == FREE; }
static struct wlr_box room(void); static struct wlr_box snap_box(int s);
static int head_of(struct window *v) { return v->full ? 0 : o.head == 1 || v->own ? (o.line ? px(3) : 0) : HEAD; }

/* ---------- drawing ---------- */
static void draw_head(struct window *v) {
	const char *t = title(v); int h = head_of(v); if (!h) return; int warm = d.warm == v ? d.warm_part : 0;
	if (v->gw == v->w && v->drawn_active == v->active && v->drawn_hot == warm && !strncmp(v->drawn, t, sizeof v->drawn - 1)) return;
	v->gw = v->w; v->drawn_active = v->active; v->drawn_hot = warm; snprintf(v->drawn, sizeof v->drawn, "%s", t);
	struct canvas *c = canvas_new(v->w, h); cairo_t *cr = pen(c); double w = v->w / K, R = v->large || v->full ? 0 : fmin(o.round, h / K);
	if (R > 0) { cairo_move_to(cr, 0, h / K); cairo_arc(cr, R, R, R, M_PI, 1.5 * M_PI); cairo_arc(cr, w - R, R, R, 1.5 * M_PI, 2 * M_PI); cairo_line_to(cr, w, h / K); cairo_close_path(cr); cairo_clip(cr); }
	fill(cr, v->active ? paper : shade, 1); cairo_paint(cr);
	if (v->active && o.line) box(cr, 0, 0, w, 3, hot, 1);
	if (h > px(3)) {
		if (o.btn_left) text(cr, t, w / 2, LHEAD / 2.0 + 1, 14.5, 640, 1, (int)w - 260 > 40 ? (int)w - 260 : 40, v->active ? ink : soft, 1); else text(cr, t, 14, LHEAD / 2.0 + 1, 14.5, 640, 0, w - 136, v->active ? ink : soft, 1);
		const double y = LHEAD / 2.0 + 1.5; const int part[] = {ON_MIN, ON_MAX, ON_CLOSE}; for (int i = 0; i < 3; i++) { double x = (o.btn_left ? (i == 2 ? 0 : i + 1) * 38 : w - (3 - i) * 38) + 19; if (o.btn_left && o.dots) x = 20 + (i == 2 ? 0 : i + 1) * 22; bool on = warm == part[i]; double lw = 1.7;
			if (o.dots) { static const char *const dot[] = {"f2a33c", "3f9b6c", ""}; color k = hex(i == 2 ? "e0432b" : dot[i]); cairo_new_path(cr); cairo_arc(cr, x, y, 6.8, 0, 7); fill(cr, v->active || warm ? k : line, 1); cairo_fill(cr); if (!on) continue; lw = 1.5; fill(cr, light(k) > .3 ? (color){.09, .105, .12} : white, 1); }
			else { if (on) box(cr, x - 19, 3, 38, LHEAD - 3, i == 2 ? hot : line, 1); fill(cr, on && i == 2 ? over_hot : v->active || on ? ink : soft, 1); } cairo_set_line_width(cr, lw); double z = o.dots ? .62 : 1; cairo_save(cr); cairo_translate(cr, x, y); cairo_scale(cr, z, z);
			if (i == 0) { double q = o.dots ? 0 : 4; cairo_move_to(cr, -5, q); cairo_line_to(cr, 5, q); } else if (i == 1) { if (v->large) { cairo_rectangle(cr, -5, -1.5, 7, 6); cairo_move_to(cr, -2, -4.5); cairo_line_to(cr, 5, -4.5); cairo_line_to(cr, 5, 1.5); } else cairo_rectangle(cr, -4.5, -4.5, 9, 9); } else { cairo_move_to(cr, -4.5, -4.5); cairo_line_to(cr, 4.5, 4.5); cairo_move_to(cr, 4.5, -4.5); cairo_line_to(cr, -4.5, 4.5); }
			cairo_restore(cr); cairo_stroke(cr); }
	}
	canvas_show(c, cr, v->head);
}
// A small picture of how the windows are arranged
static void glyph(cairo_t *cr, double x, double y, int how, color c) {
	double w = 20, h = 14; y -= h / 2; fill(cr, c, 1); cairo_set_line_width(cr, 1.6);
#define R(a, b, e, f) cairo_rectangle(cr, x + (a) * w + .8, y + (b) * h + .8, (e) * w - 1.6, (f) * h - 1.6)
	if (how == WIDE) { R(0, 0, .6, 1); R(.6, 0, .4, .5); R(.6, .5, .4, .5); } else if (how == COLUMNS) { R(0, 0, .34, 1); R(.33, 0, .34, 1); R(.66, 0, .34, 1); } else if (how == GRID) { R(0, 0, .5, .5); R(.5, 0, .5, .5); R(0, .5, .5, .5); R(.5, .5, .5, .5); }
	else if (how == ONE) R(0, 0, 1, 1); else { R(0, 0, .66, .66); R(.36, .36, .64, .64); }
#undef R
	cairo_stroke(cr);
}
static double bar_dx; // the floating bar begins a little further in
static void zone(double a, double b, int what, int i) { if (d.zones < 32) { d.zone[d.zones].a = a + bar_dx; d.zone[d.zones].b = b + bar_dx; d.zone[d.zones].what = what; d.zone[d.zones++].i = i; } }
static void round_box(cairo_t *cr, double x, double y, double w, double h, double r) { cairo_new_sub_path(cr); cairo_arc(cr, x + r, y + r, r, M_PI, 1.5 * M_PI); cairo_arc(cr, x + w - r, y + r, r, 1.5 * M_PI, 2 * M_PI); cairo_arc(cr, x + w - r, y + h - r, r, 0, .5 * M_PI); cairo_arc(cr, x + r, y + h - r, r, .5 * M_PI, M_PI); cairo_close_path(cr); }
static void find_tasks(void); static int task_count(void); static void draw_task(cairo_t *cr, int i, double x, double w); static double task_wide(int i); static int unread_now(void); static int day_list(time_t t, struct day **at, int max); static void dock_draw(void); static struct entry *app_of(struct window *v);
static void draw_bar(void) {
	if (!d.w) return;
	struct canvas *c = canvas_new(d.w, BAR); cairo_t *cr = pen(c); struct window *v; const double M = LBAR / 2.0; double W = d.w / K, A = o.solid / 100.0; d.zones = 0; bar_dx = 0;
	if (o.style == S_ISLAND_) { bar_dx = 10; W -= 20; cairo_translate(cr, 10, BLOW ? 0 : 8); double R = fmin(o.round, LBAR / 2.0); if (R > 0) round_box(cr, 0, 0, W, LBAR, R); else cairo_rectangle(cr, 0, 0, W, LBAR); cairo_clip_preserve(cr); fill(cr, paper, A); cairo_fill(cr); if (R > 0) round_box(cr, .5, .5, W - 1, LBAR - 1, R); else cairo_rectangle(cr, .5, .5, W - 1, LBAR - 1); fill(cr, line, 1); cairo_set_line_width(cr, 1); cairo_stroke(cr); }
	else { cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE); fill(cr, paper, A); cairo_paint(cr); cairo_set_operator(cr, CAIRO_OPERATOR_OVER); box(cr, 0, BLOW ? 0 : LBAR - 1, W, 1, line, 1); }
	bool mid = o.style == S_MIDDLE_, dock = o.style == S_DOCK_; double x = 58, want = 0; int n_ = 0; if (o.tasks && !dock) { find_tasks(); n_ = task_count(); for (int i = 0; i < n_; i++) want += task_wide(i); } double mx = 0;
	if (mid) x = 14; else { if (d.open || d.settings) box(cr, 0, 0, 50, LBAR, shade, 1); mark(cr, 25, M, dock ? 23 : 27, ink, false); zone(0, 50, BAR_MARK, 0); }
	// The workspaces lean like the two sides of the mark. The one you are in is wide, a window is an ember
	double hh = fmin(12, LBAR / 2.0 - 5); for (int i = 0; o.bar_spaces && i < o.spaces; i++) {
		int n = 0; wl_list_for_each(v, &d.windows, link) n += v->mapped && v->space == i; bool on = i == d.now; double w = on ? 46 : 25, l = 6; zone(x, x + w, BAR_SPACE, i); char s[12]; snprintf(s, 12, "%d", i + 1);
		cairo_move_to(cr, x, M - hh); cairo_line_to(cr, x + w - l, M - hh); cairo_line_to(cr, x + w, M + hh); cairo_line_to(cr, x + l, M + hh); cairo_close_path(cr); if (on) fill(cr, ink, 1); else if (n) fill(cr, line, 1); else fill(cr, shade, 1); cairo_fill(cr);
		text(cr, s, on && n ? x + 17 : x + w / 2, M, dock ? 13 : 14, on ? 720 : 600, 1, 0, on ? paper : n ? ink : soft, 1);
		if (on && n) { double r = 4.2, cx = x + 31, cy = M; cairo_move_to(cr, cx, cy - r * 1.4); cairo_line_to(cr, cx + r, cy); cairo_line_to(cr, cx, cy + r * 1.4); cairo_line_to(cr, cx - r, cy); cairo_close_path(cr); fill(cr, hot, 1); cairo_fill(cr); }
		x += w + 1; }
	if (o.bar_spaces) x += 6; if (o.bar_layout) { glyph(cr, x + 8, M, d.how[d.now], soft); zone(x, x + 36, BAR_LAYOUT, 0); x += 40; }
	double r = W - 16; char s[64]; int u = unread_now(); if (d.side_open) box(cr, r - 40 - (o.clock_mid && dock ? 0 : width_of(d.clock, 15, 660)), 0, W, LBAR - 1, shade, 1);
	double a = r + 16; sign(cr, is_quiet() ? "belloff" : "bell", r - 9, M, 19, u ? ink : soft, 1.6); if (u) { cairo_arc(cr, r - 2, M - 7, 4, 0, 7); fill(cr, hot, 1); cairo_fill(cr); } r -= 32; bool cm = o.clock_mid && dock; if (cm) { double w = text(cr, d.clock, W / 2, M, 15, 660, 1, 0, ink, 1); zone(W / 2 - w / 2 - 12, W / 2 + w / 2 + 12, BAR_CLOCK, 0); } else r -= text(cr, d.clock, r, M, 15, 660, 2, 0, ink, 1) + 16; zone(r + 8, a, BAR_CLOCK, 0);
	if (o.bar_sound && d.sound >= 0) { a = r; sign(cr, d.mute || !d.sound ? "soundoff" : "sound", r - 10, M, 19, soft, 1.6); r -= 32; zone(r + 4, a + 4, BAR_SOUND, 0); }
	if (o.bar_net) { a = r; sign(cr, d.net ? "net" : "netoff", r - 10, M, 18, d.net ? soft : hot, 1.6); r -= 32; zone(r + 4, a + 4, BAR_NET, 0); }
	if (o.bar_mem) { snprintf(s, 64, "Memory %.0f%%", d.mem * 100); a = r; r -= text(cr, s, r, M, 14, 540, 2, 0, d.mem > .85 ? hot : soft, 1) + 16; zone(r + 8, a, BAR_LOAD, 0); }
	if (o.bar_cpu) { snprintf(s, 64, "Processor %.0f%%", d.cpu * 100); a = r; r -= text(cr, s, r, M, 14, 540, 2, 0, d.cpu > .9 ? hot : soft, 1) + 16; zone(r + 8, a, BAR_LOAD, 0); }
	if (dock) { struct window *f = d.focus[d.now]; if (f && f->mapped && !f->small) { struct entry *e = app_of(f); const char *nm = e ? e->name : ""; if (*nm) x += text(cr, nm, x + 8, M, 15, 720, 0, 220, ink, 1) + 14; if (o.bar_title && r - x > 80 && strcmp(title(f), nm)) text(cr, title(f), x + 10, M, 14, 520, 0, (int)(r - x - 24), soft, 1); } dock_draw(); }
	else { if (mid) { double all = want + 50; mx = fmax(x + 8, fmin(W / 2 - all / 2, r - all - 10)); if (d.open || d.settings) box(cr, mx, 0, 48, LBAR, shade, 1); mark(cr, mx + 24, M, 27, ink, false); zone(mx, mx + 48, BAR_MARK, 0); x = mx + 50; }
		if (o.tasks) { double f = want > r - x - 10 ? (r - x - 10) / want : 1; if (!mid) x += 4; for (int i = 0; i < n_; i++) { double w = task_wide(i) * f; if (w < 18) break; draw_task(cr, i, x, w); zone(x, x + w, BAR_TASK, i); x += w; } }
		if (o.bar_title && d.focus[d.now] && r - x > 100) text(cr, title(d.focus[d.now]), x + 14, M, 14.5, 600, 0, r - x - 24, ink, 1); }
	canvas_show(c, cr, d.bar); wlr_scene_node_set_position(&d.bar->node, 0, BLOW ? d.h - BAR : 0); if (!dock) wlr_scene_node_set_enabled(&d.dock->node, false);
}
static const char *pretty(const char *t);
static bool vacant(int s) { struct window *v; wl_list_for_each(v, &d.windows, link) if (v->mapped && !v->small && v->space == s) return false; return true; }
static void clock_text(char *s, size_t n, bool sec) { time_t t = time(NULL); struct tm m; localtime_r(&t, &m); strftime(s, n, o.clock24 ? (sec ? "%H:%M:%S" : "%H:%M") : (sec ? "%l:%M:%S %p" : "%l:%M %p"), &m); if (*s == ' ') memmove(s, s + 1, strlen(s)); }
// An empty workspace shows the time and the keys that matter
static void draw_empty(void) {
	bool on = vacant(d.now) && d.w; wlr_scene_node_set_enabled(&d.empty->node, on); if (!on) return;
	int w = 1100, h = 330; struct canvas *c = canvas_new(px(w), px(h)); cairo_t *cr = pen(c); char s[80]; color p = d.wall_dark ? white : hex("1d2226");
	time_t t = time(NULL); struct tm m; localtime_r(&t, &m);
	clock_text(s, 80, false); text(cr, s, 0, 80, o.clock24 ? 150 : 110, 700, 0, 0, p, 1);
	strftime(s, 80, "%A, %e %B", &m); text(cr, s, 6, 176, 25, 600, 0, 0, p, 1);
	char ka[64], kb[64]; snprintf(ka, 64, "%s", pretty(keys[DO_TERMINAL].now)); snprintf(kb, 64, "%s", pretty(keys[DO_SETTINGS].now)); const char *k[] = {"Super", "find and open anything", ka, "terminal", kb, "settings"};
	for (int i = 0; i < 3; i++) { text(cr, k[i * 2], 6, 236 + i * 32, 17, 700, 0, 0, p, 1); text(cr, k[i * 2 + 1], 160, 236 + i * 32, 17, 480, 0, 0, p, .92); }
	{ struct day *l[3]; int n = day_list(t, l, 3); for (int i = 0; i < n; i++) { char hm[20]; if (l[i]->h >= 0) snprintf(hm, 20, "%02d:%02d", l[i]->h, l[i]->min); else snprintf(hm, 20, "today"); text(cr, hm, 420, 236 + i * 32, 17, 700, 0, 0, p, 1); text(cr, l[i]->text, 486, 236 + i * 32, 17, 480, 0, 560, p, .92); } }
	canvas_show(c, cr, d.empty); wlr_scene_node_set_position(&d.empty->node, px(64), d.h - (BLOW ? BAR : 0) - DOCKH - px(h) - px(44));
}
static void wall_path(char *p, size_t n) {
	// Pictures that had another name in 0.6
	const char *old[][2] = {{"6 Ring.png", "Mark.png"}, {"7 Ring, quiet.png", "Mark, quiet.png"}, {"8 Night, empty.png", "Slate.png"}, {"9 Day, empty.png", "Ash.png"}}; for (int i = 0; i < 4; i++) if (!strcmp(o.wall, old[i][0])) snprintf(o.wall, sizeof o.wall, "%s", old[i][1]);
	if (o.wall[0] == '/') snprintf(p, n, "%s", o.wall); else snprintf(p, n, SHARE "/walls/%s", o.wall); }
static void draw_wall(void) {
	char p[300], key[340]; wall_path(p, sizeof p); snprintf(key, sizeof key, "%dx%d %d %.270s", d.w, d.h, o.fit, p); if (!d.w || !strcmp(key, d.wall_now)) return; snprintf(d.wall_now, sizeof d.wall_now, "%.299s", key);
	cairo_surface_t *src = picture(p); struct canvas *c = canvas_new(d.w, d.h); cairo_t *cr = cairo_create(c->img); fill(cr, hex("20262a"), 1); cairo_paint(cr);
	double w = cairo_image_surface_get_width(src), h = cairo_image_surface_get_height(src);
	if (cairo_surface_status(src) == CAIRO_STATUS_SUCCESS && w > 0 && h > 0) { // filled, whole, stretched, as large as it is, or again and again
		double kx = o.fit == 1 ? fmin(d.w / w, d.h / h) : o.fit == 2 ? d.w / w : o.fit > 2 ? 1 : fmax(d.w / w, d.h / h), ky = o.fit == 2 ? d.h / h : kx; cairo_save(cr); if (o.fit < 4) cairo_translate(cr, (d.w - w * kx) / 2, (d.h - h * ky) / 2); cairo_scale(cr, kx, ky); cairo_set_source_surface(cr, src, 0, 0); if (o.fit == 4) cairo_pattern_set_extend(cairo_get_source(cr), CAIRO_EXTEND_REPEAT); cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD); cairo_paint(cr); cairo_restore(cr); }
	cairo_surface_destroy(src); cairo_surface_flush(c->img);
	// The words on the empty desktop are light or dark, whatever can be read there
	unsigned char *q = cairo_image_surface_get_data(c->img); int st = cairo_image_surface_get_stride(c->img); double sum = 0; int n = 0;
	for (int y = d.h * 55 / 100; y < d.h; y += 9) for (int x = d.w * 4 / 100; x < d.w / 2; x += 9, n++) { unsigned char *z = q + y * st + x * 4; sum += light((color){z[2] / 255.0, z[1] / 255.0, z[0] / 255.0}); }
	d.wall_dark = n && sum / n < .26; canvas_show(c, cr, d.wall);
}
static void toast(const char *s) {
	int w = 0; cairo_surface_t *q = cairo_image_surface_create(CAIRO_FORMAT_A8, 1, 1); cairo_t *m = cairo_create(q); w = text(m, s, 0, 0, 16, 600, 0, 0, ink, 1) + 48; cairo_destroy(m); cairo_surface_destroy(q);
	struct canvas *c = canvas_new(px(w), px(46)); cairo_t *cr = pen(c); fill(cr, ink, 1); cairo_paint(cr); box(cr, 0, 0, 4, 46, hot, 1); text(cr, s, 24, 23, 16, 600, 0, 0, paper, 1); canvas_show(c, cr, d.toast);
	wlr_scene_node_set_position(&d.toast->node, d.w - px(w) - px(16), BLOW ? d.h - BAR - px(62) : BAR + px(16)); wlr_scene_node_set_enabled(&d.toast->node, true); d.toast_until = seconds() + 3.5; redraw();
}
static void draw_lock(void) {
	wlr_scene_node_set_enabled(&d.lock->node, d.locked); if (!d.locked || !d.w) return;
	struct canvas *c = canvas_new(d.w, d.h); cairo_t *cr = pen(c); double W = d.w / K, H = d.h / K; char s[80]; time_t t = time(NULL); struct tm m; localtime_r(&t, &m); color bg = hex("161a1d"), fg = hex("f1efec"), dim = hex("a3aaae");
	fill(cr, bg, 1); cairo_paint(cr); double x = W * .12;
	{ double k = H / 64 * 1.15; cairo_save(cr); cairo_translate(cr, W * .60, H * .02); cairo_scale(cr, k, k); shape(cr, mark_hearth, 7); fill(cr, hex("20262a"), 1); cairo_fill(cr); shape(cr, mark_all, 4); fill(cr, hex("262d32"), 1); cairo_fill(cr); cairo_restore(cr); }
	/* large and quiet behind, small and warm in front */ mark(cr, x + 24, H * .16, 56, fg, false); wordmark(cr, x + 66, H * .16 - 9, 24, fg);
	clock_text(s, 80, false); text(cr, s, x - 6, H * .42, fmin(190, W * .15), 700, 0, 0, fg, 1);
	strftime(s, 80, "%A, %e %B", &m); text(cr, s, x, H * .42 + 125, 26, 560, 0, 0, dim, 1);
	double y = H * .42 + 215; int n = 0; for (const char *p = d.secret; *p; p++) n += ((unsigned char)*p & 0xC0) != 0x80;
	if (d.empty_lock) text(cr, "Press Enter", x, y, 20, 600, 0, 0, fg, 1);
	else {
		box(cr, x, y + 22, 360, 2, d.wrong ? hot : fg, 1);
		if (d.check) text(cr, "One moment", x, y, 20, 500, 0, 0, dim, 1); else if (!n) text(cr, d.wrong ? "That is not it. Try again" : "Password", x, y, 20, 500, 0, 0, d.wrong ? hot : dim, 1);
		else for (int i = 0; i < n && i < 25; i++) box(cr, x + i * 14.5, y - 5, 9, 9, fg, 1);
	}
	canvas_show(c, cr, d.lock);
}
static int day_list(time_t, struct day **, int);
#include "shell.h"
#include "more.h"
#include "style.h"

/* ---------- launcher ---------- */
#define MOST 420
static struct entry *add_entry(const char *name, const char *note, const char *run, bool ask, bool hidden) { static struct entry none; if (d.n >= MOST) return &none; struct entry *e = &d.all[d.n++]; snprintf(e->name, 64, "%s", name); snprintf(e->note, 96, "%s", note); snprintf(e->run, 256, "%s", run); e->ask = ask; e->hidden = hidden; return e; }
static const char *const cat_names[] = {"All", "Recent", "Internet", "Office", "Graphics", "Media", "Games", "Making", "System"}; static const char *const cat_keys[] = {"", "", "Network;", "Office;", "Graphics;", "Audio", "Game;", "Development;", "System;"}; static int cat_at[9], cat_n, cat_x[10];
static char recent[8][64]; static int recents;
static void load_recent(void) { char p[340]; snprintf(p, sizeof p, "%s/recent", settings_dir()); char *b = slurp(p), *s = b, *l; recents = 0; while (s && (l = strsep(&s, "\n"))) if (*l && recents < 8) snprintf(recent[recents++], 64, "%s", l); free(b); }
static void remember(const char *id) { char p[340], b[8][64]; int n = 0; if (!*id) return; load_recent(); snprintf(b[n++], 64, "%s", id); for (int i = 0; i < recents && n < 8; i++) if (strcmp(recent[i], id)) snprintf(b[n++], 64, "%s", recent[i]); snprintf(p, sizeof p, "%s/recent", settings_dir()); FILE *f = fopen(p, "w"); if (!f) return; for (int i = 0; i < n; i++) fprintf(f, "%s\n", b[i]); fclose(f); load_recent(); }
static void load_desktop(const char *path) { // the entries that other programs bring along
	char *b = slurp(path), *s = b, *l, name[64] = "", note[96] = "", run[256] = "", pic[128] = "", wm[64] = "", cats[96] = ""; bool in = false, term = false, skip = false; if (!b) return;
	while (s && (l = strsep(&s, "\n"))) {
		if (*l == '[') { in = !strcmp(l, "[Desktop Entry]"); continue; } if (!in) continue;
		if (!strncmp(l, "Name=", 5)) snprintf(name, 64, "%s", l + 5); else if (!strncmp(l, "Comment=", 8)) snprintf(note, 96, "%s", l + 8); else if (!strncmp(l, "Icon=", 5)) snprintf(pic, 128, "%s", l + 5); else if (!strncmp(l, "StartupWMClass=", 15)) snprintf(wm, 64, "%s", l + 15); else if (!strncmp(l, "Categories=", 11)) snprintf(cats, 96, "%s", l + 11);
		else if (!strncmp(l, "Exec=", 5)) { size_t n = 0; for (char *p = l + 5; *p && n < 200; p++) { if (*p == '%' && p[1]) { if (*++p == '%') run[n++] = '%'; continue; } run[n++] = *p; } run[n] = 0; }
		else if (!strcmp(l, "Terminal=true")) term = true; else if (!strcmp(l, "NoDisplay=true") || !strcmp(l, "Hidden=true") || !strncmp(l, "OnlyShowIn=", 11)) skip = true;
	}
	free(b); if (skip || !*name || !*run) return; for (int i = 0; i < d.n; i++) if (!strcasecmp(d.all[i].name, name)) return; const char *base = strrchr(path, '/') + 1; char id[64]; snprintf(id, 64, "%.*s", (int)fmin(63, strlen(base) - 8), base);
	char r[256]; if (term) snprintf(r, sizeof r, "foot -a '%.60s' %.180s", id, run); else snprintf(r, sizeof r, "%.250s", run); struct entry *e = add_entry(name, note, r, false, false); snprintf(e->id, 64, "%s", id); snprintf(e->icon, 128, "%s", pic); snprintf(e->wm, 64, "%s", wm); snprintf(e->cats, 96, "%s;", cats);
}
static void deep_entries(void); static bool any_files(void);
static void load_entries(void) {
	free(d.all); d.all = calloc(MOST, sizeof *d.all); d.n = 0; char p[600]; struct dirent **q;
	int n = scandir(SHARE "/apps", &q, NULL, alphasort);
	for (int i = 0; i < n; i++) {
		snprintf(p, sizeof p, SHARE "/apps/%s", q[i]->d_name); char *b = q[i]->d_name[0] == '.' ? NULL : slurp(p), *s = b, *l, *name = "", *note = "", *run = "", *id = "", *pic = "", *cats = ""; bool ask = false;
		while (s && (l = strsep(&s, "\n"))) { if (!strncmp(l, "name ", 5)) name = l + 5; else if (!strncmp(l, "note ", 5)) note = l + 5; else if (!strncmp(l, "run ", 4)) run = l + 4; else if (!strncmp(l, "id ", 3)) id = l + 3; else if (!strncmp(l, "icon ", 5)) pic = l + 5; else if (!strncmp(l, "cats ", 5)) cats = l + 5; else if (!strcmp(l, "ask")) ask = true; }
		if (*name && *run) { struct entry *e = add_entry(name, note, run, ask, false); snprintf(e->id, 64, "%s", *id ? id : name); snprintf(e->icon, 128, "%s", pic); snprintf(e->cats, 96, "%s", cats); } free(b); free(q[i]);
	}
	if (n >= 0) free(q);
	const char *home = getenv("HOME"); char mine[300]; snprintf(mine, sizeof mine, "%s/.local/share/applications", home ? home : ""); const char *from[] = {mine, "/usr/share/applications"};
	for (int k = 0; k < 2; k++) { n = scandir(from[k], &q, NULL, alphasort); for (int i = 0; i < n; i++) { size_t z = strlen(q[i]->d_name); if (z > 8 && !strcmp(q[i]->d_name + z - 8, ".desktop")) { snprintf(p, sizeof p, "%s/%s", from[k], q[i]->d_name); load_desktop(p); } free(q[i]); } if (n >= 0) free(q); }
	deep_entries(); load_recent();
	cat_n = 0; for (int k = 0; k < 9; k++) { bool any = k == 0 || (k == 1 && (recents > 1 || any_files())); for (int i = 0; k > 1 && i < d.n; i++) any |= !d.all[i].hidden && strstr(d.all[i].cats, cat_keys[k]); if (any) cat_at[cat_n++] = k; } if (d.cat >= cat_n) d.cat = 0;
	// Names and descriptions of everything in the archive
	free(d.archive); d.archive = NULL; FILE *f = fopen("/run/orbit/data/orbit/archive/names", "r");
	if (f) { struct stat t; fstat(fileno(f), &t); d.archive = malloc(t.st_size + 1); d.archive_len = fread(d.archive, 1, t.st_size, f); d.archive[d.archive_len] = 0; fclose(f); }
}
// + - * / ^ and brackets
static const char *cp; static bool cbad;
static double c_sum(void);
static double c_atom(void) { while (*cp == ' ') cp++; if (*cp == '(') { cp++; double v = c_sum(); if (*cp == ')') cp++; else cbad = true; return v; } if (*cp == '-') { cp++; return -c_atom(); } if (!isdigit((unsigned char)*cp) && *cp != '.') { cbad = true; return 0; } char *e; double v = strtod(cp, &e); cp = e; while (*cp == ' ') cp++; return v; }
static double c_pow(void) { double v = c_atom(); while (*cp == ' ') cp++; if (*cp == '^') { cp++; v = pow(v, c_pow()); } return v; }
static double c_mul(void) { double v = c_pow(); for (;;) { while (*cp == ' ') cp++; if (*cp == '*') { cp++; v *= c_pow(); } else if (*cp == '/') { cp++; v /= c_pow(); } else return v; } }
static double c_sum(void) { double v = c_mul(); for (;;) { while (*cp == ' ') cp++; if (*cp == '+') { cp++; v += c_mul(); } else if (*cp == '-') { cp++; v -= c_mul(); } else return v; } }
static int score(const char *name, const char *q) {
	const char *at = strcasestr(name, q); if (at) return at == name ? 100 : at[-1] == ' ' ? 80 : 60;
	const char *n = name; for (const char *p = q; *p; p++) { while (*n && tolower((unsigned char)*n) != tolower((unsigned char)*p)) n++; if (!*n) return 0; n++; } return 20;
}
// Files and folders of the person, by name. Read anew when the list is older than half a minute, and never longer than a blink
static struct { char **p; int n; double at, stop; } fidx;
static void find_names(const char *dir, int deep) { DIR *q = opendir(dir); struct dirent *e; while (q && (e = readdir(q)) && fidx.n < 20000 && seconds() < fidx.stop) { if (*e->d_name == '.' || strlen(dir) + strlen(e->d_name) > 180) continue; char p[400]; snprintf(p, sizeof p, "%s/%s", dir, e->d_name); if (!(fidx.n % 512)) fidx.p = realloc(fidx.p, (fidx.n + 512) * sizeof *fidx.p); fidx.p[fidx.n] = malloc(strlen(p) + 2); bool sub = e->d_type == DT_DIR; sprintf(fidx.p[fidx.n++], "%c%s", sub ? 'd' : 'f', p); if (sub && deep && strcmp(e->d_name, "node_modules")) find_names(p, deep - 1); } if (q) closedir(q); }
static void hit(struct entry *e, int v, int *s);
static void search_files(int *s) {
	const char *h = getenv("HOME"); if (!h || strlen(d.query) < 3) return; if (!fidx.p || seconds() - fidx.at > 30) { while (fidx.n) free(fidx.p[--fidx.n]); fidx.stop = seconds() + .12; find_names(h, 6); fidx.at = seconds(); }
	static struct entry fe[5]; int best[5] = {0}, at[5], n = 0; size_t hl = strlen(h); for (int i = 0; i < fidx.n; i++) { const char *b = strrchr(fidx.p[i], '/') + 1, *m = strcasestr(b, d.query); if (!m) continue; int v = (m == b ? 400 : !isalnum((unsigned char)m[-1]) ? 300 : 200) - (int)strlen(b); if (v < 1) v = 1; int k = n < 5 ? n++ : 5; if (k == 5) { if (v <= best[4]) continue; k = 4; } while (k > 0 && best[k - 1] < v) { best[k] = best[k - 1]; at[k] = at[k - 1]; k--; } best[k] = v; at[k] = i; }
	for (int i = 0; i < n; i++) { char *p = fidx.p[at[i]], *b = strrchr(p, '/'); struct entry *e = &fe[i]; memset(e, 0, sizeof *e); snprintf(e->name, 64, "%.63s", b + 1); snprintf(e->note, 96, "%s%.70s", b - (p + 1) > (ptrdiff_t)hl ? "in " : "in Home", b - (p + 1) > (ptrdiff_t)hl ? p + 1 + hl + 1 : ""); char *cut = b - (p + 1) > (ptrdiff_t)hl ? strrchr(e->note, '/') : NULL; if (cut) *cut = 0; char q[256]; int k = 0; for (char *c = p + 1; *c && k < 235; c++) if (*c == '\'') { memcpy(q + k, "'\\''", 4); k += 4; } else q[k++] = *c; q[k] = 0; snprintf(e->run, 256, "vatra open '%.240s'", q); snprintf(e->icon, 128, "%s", *p == 'd' ? "files" : is_picture(p) ? "image" : "edit"); hit(e, 15 - i, s); }
}
static void hit(struct entry *e, int v, int *s) { if (d.count >= 63) return; int k = d.count++; while (k > 0 && s[k - 1] < v) { s[k] = s[k - 1]; d.hits[k] = d.hits[k - 1]; k--; } s[k] = v; d.hits[k] = e; }
static void search_archive(int *s) {
	size_t ql = strlen(d.query); if (ql < 2) return; int n = 0, best[6] = {0}; char *at[6];
	for (char *l = d.archive, *e; l && *l; l = e + 1) {
		e = strchr(l, '\n'); if (!e) break; char *t = memchr(l, '\t', e - l); if (!t) continue; size_t z = t - l; int v = 0;
		if (z >= ql && !strncasecmp(l, d.query, ql)) v = z == ql ? 1000 : 500 - (int)z; else if (ql > 2) { *t = 0; char *p = strcasestr(l, d.query); *t = '\t'; if (p) v = 300 - (int)z; else if (ql > 3) { *e = 0; p = strcasestr(t, d.query); *e = '\n'; if (p) v = 150 - (int)z; } }
		if (v <= 0) continue; if (!strncmp(l, "lib", 3) || (z > 4 && (!strncmp(t - 4, "-dev", 4) || !strncmp(t - 4, "-doc", 4) || !strncmp(t - 4, "-dbg", 4))) || (z > 5 && !strncmp(t - 5, "-data", 5)) || (z > 7 && !strncmp(t - 7, "-common", 7))) v /= 8;
		int k = n < 6 ? n++ : 6; if (k == 6) { if (v <= best[5]) continue; k = 5; } while (k > 0 && best[k - 1] < v) { best[k] = best[k - 1]; at[k] = at[k - 1]; k--; } best[k] = v; at[k] = l;
	}
	for (int i = 0; i < n; i++) { struct entry *e = &d.found[i]; char *t = strchr(at[i], '\t'), *z = strchr(t, '\n'); snprintf(e->name, 64, "%.*s", (int)(t - at[i]), at[i]); snprintf(e->note, 96, "get   %.*s", (int)fmin(80, z - t - 1), t + 1); snprintf(e->run, 256, "vatra store show '%.60s'", e->name); snprintf(e->icon, 128, "store"); e->id[0] = 0; e->ask = false; e->get = true; hit(e, 9 - i, s); }
}
static bool any_files(void) { char p[340]; snprintf(p, 340, "%s/recent-files", settings_dir()); return !access(p, F_OK); }
static void recent_files(int *s) { // written by everything that opens a file
	static struct entry fe[14]; char p[340]; snprintf(p, 340, "%s/recent-files", settings_dir()); char *b = slurp(p), *q = b, *l; int n = 0; const char *h = getenv("HOME"); size_t hl = h ? strlen(h) : 0; while (q && n < 14 && (l = strsep(&q, "\n"))) { char *e = strrchr(l, '/'); if (!*l || !e || strlen(l) > 230 || strchr(l, '\'') || access(l, F_OK)) continue; struct entry *f = &fe[n]; memset(f, 0, sizeof *f); snprintf(f->name, 64, "%.63s", e + 1); *e = 0; snprintf(f->note, 96, "%s%.80s", !strcmp(l, h ? h : "") ? "in Home" : "in ", !strcmp(l, h ? h : "") ? "" : hl && !strncmp(l, h, hl) ? l + hl + 1 : l); *e = '/'; snprintf(f->run, 256, "vatra open '%s'", l); snprintf(f->icon, 128, "%s", is_picture(l) ? "image" : "edit"); hit(f, 20 - n, s); n++; } free(b);
}
static void search(void) {
	d.count = 0; d.asking = NULL; int s[64]; bool digit = false; for (const char *p = d.query; *p; p++) digit |= isdigit((unsigned char)*p) != 0;
	if (digit && strpbrk(d.query, "+-*/^")) { cp = d.query; cbad = false; double v = c_sum(); if (!cbad && !*cp && isfinite(v)) { snprintf(d.sum.name, 64, "%.12g", v); snprintf(d.sum.note, 96, "the result"); d.sum.run[0] = 0; hit(&d.sum, 1000, s); } }
	if (digit || !strncasecmp(d.query, "time in ", 8)) { static struct entry u_; char t[200]; if (convert(d.query, t, 200)) { memset(&u_, 0, sizeof u_); snprintf(u_.name, 64, "%.63s", t); snprintf(u_.icon, 128, "calc"); snprintf(u_.run, 256, "printf %%s '%.100s' | wl-copy", strchr(t, '\'') ? "" : t); snprintf(u_.note, 96, "Enter copies it"); hit(&u_, 999, s); } }
	for (int i = 0; i < d.n; i++) { struct entry *e = &d.all[i]; if (!d.query[0]) { if (e->hidden) continue; int k = cat_at[d.cat], v = 11; if (k == 1) { v = 0; for (int r = 0; r < recents; r++) if (!strcmp(recent[r], e->id)) v = 40 - r; } else if (k > 1) v = strstr(e->cats, cat_keys[k]) ? 11 : 0; else if (*e->id && pinned(e->id)) v = 30; if (v) hit(e, v, s); continue; } int v = score(e->name, d.query); if (e->hidden && v < 60) continue; if (e->hidden) v -= 5; if (!v && strcasestr(e->note, d.query)) v = 10; if (v) hit(e, v, s); }
	if (d.query[0]) search_files(s); else if (cat_at[d.cat] == 1) recent_files(s);
	if (d.query[0] && d.archive) search_archive(s);
	else if (strlen(d.query) > 2 && !digit) { struct entry *e = &d.found[0]; snprintf(e->name, 64, "Look for more programs"); snprintf(e->note, 96, "fetch the list, 20 MB"); snprintf(e->run, 256, "vatra store update"); snprintf(e->icon, 128, "store"); e->ask = false; hit(e, 1, s); }
	if (strlen(d.query) > 2) { // a question goes to the assistant. First when it looks like one, last otherwise
		static const char *const ask_[] = {"how ", "what ", "why ", "where ", "can ", "who ", "when ", "which ", "explain ", "is ", "do "}; bool q = strchr(d.query, '?') != NULL; for (int i = 0; i < 11; i++) q |= !strncasecmp(d.query, ask_[i], strlen(ask_[i])); static struct entry a; char c[256]; int k = 0; for (const char *p = d.query; *p && k < 200; p++) if (*p == '\'') { memcpy(c + k, "'\\''", 4); k += 4; } else c[k++] = *p; c[k] = 0; snprintf(a.name, 64, "%s", d.query); snprintf(a.note, 96, "ask the assistant"); snprintf(a.run, 256, "vatra ask '%s'", c); snprintf(a.icon, 128, "ask"); if (q || strchr(d.query, ' ') || !d.count) hit(&a, q ? 900 : 0, s); }
	d.pick = d.top = 0;
}
static double panel_h(void) { double h = (d.h - BAR) / K; return o.launch ? fmin(LTOP + 9 * LROW + 12, h - LOW / K - 40) : h; }
static void panel_at(int *x, int *y) { if (!o.launch) { *x = (int)lround(d.shown) - PANEL; *y = TOP; return; } int h = px(panel_h()); double f = d.shown / fmax(1, PANEL); *x = (d.w - PANEL) / 2; *y = o.style == S_MIDDLE_ ? (BLOW ? d.h - BAR - h - px(10) : BAR + px(10)) : TOP + (d.h - BAR - LOW - h) / 3; *y += (int)lround((1 - f) * (o.motion ? px(24) : 0) * (BLOW ? 1 : -1)); }
static int rows(void) { return (int)((panel_h() - LTOP - 12) / LROW); }
static void draw_panel(void) {
	double h = panel_h(); struct canvas *c = canvas_new(PANEL, o.launch ? px(h) : d.h - BAR); cairo_t *cr = pen(c);
	if (o.launch && o.round) { round_box(cr, 0, 0, LPANEL, h, o.round); cairo_clip(cr); } fill(cr, paper, 1); cairo_paint(cr); if (o.launch) { if (o.round) round_box(cr, .5, .5, LPANEL - 1, h - 1, o.round); else cairo_rectangle(cr, .5, .5, LPANEL - 1, h - 1); fill(cr, soft, .7); cairo_set_line_width(cr, 1); cairo_stroke(cr); } else box(cr, LPANEL - 1, 0, 1, h, line, 1);
	if (d.query[0]) { double fs = 36; while (fs > 17 && width_of(d.query, fs, 680) > LPANEL - 60) fs -= 1; int w = text(cr, d.query, 26, 52, fs, 680, 0, 0, ink, 1); box(cr, 26 + w + 4, 34, 3, 37, hot, 1); } else { box(cr, 26, 34, 3, 37, hot, 1); text(cr, "Find, get or calculate", 38, 53, 25, 500, 0, 0, soft, 1); }
	double cx = 20; cat_x[0] = 20; if (!d.query[0]) for (int i = 0; i < cat_n; i++) { const char *t = cat_names[cat_at[i]]; double w = width_of(t, 14, 620) + 18; if (cx + w > LPANEL - 8) { for (int k = i; k < 10; k++) cat_x[k] = LPANEL + 1; break; } if (i == d.cat) box(cr, cx, 92, w, 30, ink, 1); text(cr, t, cx + 9, 107, 14, 620, 0, 0, i == d.cat ? paper : soft, 1); cx += w + 2; cat_x[i + 1] = (int)cx; } else box(cr, 26, 107, LPANEL - 52, 1, line, 1);
	if (!d.count) { text(cr, d.query[0] ? "Nothing has this name." : "Nothing here yet.", 26, 168, 18, 600, 0, 0, ink, 1); }
	for (int i = d.top; i < d.count && i < d.top + rows(); i++) {
		int y = LTOP + (i - d.top) * LROW; bool on = i == d.pick, sure = d.hits[i] == d.asking; color bg = sure ? hot : ink, fg = on ? (sure ? over_hot : paper) : ink; struct entry *e = d.hits[i];
		if (on) box(cr, 0, y, LPANEL, LROW, bg, 1); icon(cr, *e->icon ? e->icon : e->hidden ? "settings" : e == &d.sum ? "calc" : "", e->name, 22, y + 10, 32);
		int w = text(cr, e->name, 68, y + LROW / 2.0, 18.5, 640, 0, 230, fg, 1); text(cr, sure ? "Press Enter again" : e->note, LPANEL - 22, y + LROW / 2.0 + 1, 14.5, 480, 2, LPANEL - 104 - w, on ? fg : soft, on ? .92 : 1);
	}
	canvas_show(c, cr, d.panel);
}
static void pointer_here(void);
static void panel_open(bool on) { if (on == d.open) return; menu_hide(); if (on) { sheet_close(); side_set(false); overview_set(false); } d.open = on; if (on) { d.query[0] = 0; d.cat = 0; load_entries(); search(); draw_panel(); wlr_scene_node_set_enabled(&d.panel->node, true); } else { free(d.archive); d.archive = NULL; } draw_bar(); d.moving = true; redraw(); pointer_here(); }
static void panel_move(int by) { if (!d.count) return; d.pick = (d.pick + by + d.count) % d.count; d.asking = NULL; if (d.pick < d.top) d.top = d.pick; if (d.pick >= d.top + rows()) d.top = d.pick - rows() + 1; draw_panel(); }
// Programs that always run in a box: one line each in ~/.config/orbit/boxes, "NAME on|off net|no none|downloads|home"
static bool boxed(const char *id, char *how, size_t n) {
	char p[340]; snprintf(p, 340, "%s/boxes", settings_dir()); char *b = slurp(p), *s = b, *l; bool r = false; while (*id && s && (l = strsep(&s, "\n"))) { char a[80], on[8], net[8], f[16]; if (sscanf(l, "%79s %7s %7s %15s", a, on, net, f) != 4 || strcmp(a, id)) continue; r = !strcmp(on, "on"); snprintf(how, n, "%s%s", strcmp(net, "net") ? "" : " --net", !strcmp(f, "downloads") ? " --downloads" : !strcmp(f, "home") ? " --home" : ""); } free(b); return r;
}
static void spawn_box(const char *id, const char *how, const char *run) { char q[1100], c[1400]; int k = 0; for (const char *s = run; *s && k < 1080; s++) if (*s == '\'') { memcpy(q + k, "'\\''", 4); k += 4; } else q[k++] = *s; q[k] = 0; snprintf(c, 1400, "/usr/lib/orbit/box --name '%.60s'%s -- sh -c '%s'", id, how, q); spawn(c); }
static void launch(struct entry *e) { char run[256]; snprintf(run, sizeof run, "%s", e->run); if (*e->id) remember(e->id); panel_open(false); if (!strncmp(run, ":settings", 9)) sheet_open(run[9] ? atoi(run + 10) : -1); else if (!strcmp(run, ":lock")) lock_now(); else if (!strcmp(run, ":power")) power_menu(); else if (!strcmp(run, ":area")) act(DO_AREA); else { char how[40]; if (*run != ':' && boxed(e->id, how, 40)) spawn_box(e->id, how, run); else spawn(run); } }
static void panel_run(void) {
	if (d.pick >= d.count) return; struct entry *e = d.hits[d.pick]; if (!e->run[0]) { snprintf(d.query, sizeof d.query, "%s", e->name); search(); draw_panel(); return; }
	if (e->ask && d.asking != e) { d.asking = e; draw_panel(); return; } launch(e);
}

static int task_count(void) { return tasks; }
static int unread_now(void) { return unread; }
static double task_wide(int i) { return o.titles && task[i].n ? 150 : 42; }
static void draw_task(cairo_t *cr, int i, double x, double w) {
	struct task *t = &task[i]; struct entry *e = entry_by(t->id); double s = fmin(24, w - 8), y = LBAR / 2.0 - s / 2 - (t->n ? 1.5 : 0); if (t->active) box(cr, x + 1, 0, w - 2, LBAR - 1, line, 1); icon(cr, e ? e->icon : !strncmp(t->id, "vatra-", 6) ? t->id + 6 : t->id, e ? e->name : t->id, x + (o.titles && t->n ? 9 : (w - s) / 2), y, s);
	if (o.titles && t->n) { struct window *v, *b = NULL; wl_list_for_each(v, &d.windows, link) if (v->mapped && !strcmp(app_key(v), t->id) && (!b || v->used > b->used)) b = v; if (b) text(cr, title(b), x + 40, LBAR / 2.0, 14, 560, 0, (int)w - 48, t->small ? soft : ink, 1); }
	for (int k = 0; k < t->n && k < 3; k++) { double m = x + w / 2 - (t->n > 3 ? 3 : t->n) * 5 + k * 10 + 1; if (t->small) rim(cr, m, LBAR - 6, 8, 3.5, soft, 1); else box(cr, m, LBAR - 6, 8, 3.5, t->active ? hot : soft, 1); }
}

/* ---------- windows ---------- */
static void focus(struct window *v) {
	struct window *q; if (v && !v->mapped) v = NULL; bool turn = o.bar_title || !v || !v->active; // the bar marks the program that has the keyboard
	wl_list_for_each(q, &d.windows, link) if (q->mapped && q->active && q != v) { q->active = false; be_active(q, false); draw_head(q); }
	if (!v) { wlr_seat_keyboard_notify_clear_focus(d.seat); draw_bar(); return; }
	d.focus[v->space] = v; v->used = seconds(); if (v->small) { set_small(v, false); return; }
	if (!v->active) { v->active = true; be_active(v, true); draw_head(v); }
	if (floats(v) || v->full || v->large || d.how[v->space] == ONE) { wlr_scene_node_raise_to_top(&v->tree->node); wl_list_for_each(q, &d.windows, link) if (q != v && q->mapped && q->floating && q->space == v->space && !v->floating && d.how[v->space] != FREE && !v->full && !v->large) wlr_scene_node_raise_to_top(&q->tree->node); }
	else wl_list_for_each(q, &d.windows, link) if (q->mapped && q->floating && q->space == v->space) wlr_scene_node_raise_to_top(&q->tree->node); // a floating window is never behind the tiled ones
	struct wlr_keyboard *k = wlr_seat_get_keyboard(d.seat); struct wlr_surface *s = surface(v); if (!s || d.locked) return;
	if (k) wlr_seat_keyboard_notify_enter(d.seat, s, k->keycodes, k->num_keycodes, &k->modifiers); else wlr_seat_keyboard_notify_enter(d.seat, s, NULL, 0, NULL);
	if (turn) draw_bar();
}
static void shade_place(struct window *v);
static void place(struct window *v, int x, int y, int w, int h) {
	int head = head_of(v); if (w < px(120)) w = px(120); if (h < head + 60) h = head + 60; if (!v->xw && floats(v) && !v->full && !v->large) { w = (int)fmax(w, fmin(d.w, v->top->current.min_width)); h = (int)fmax(h, fmin(d.h, v->top->current.min_height + head)); }
	v->x = x; v->y = y; v->w = w; v->h = h;
	wlr_scene_node_set_position(&v->body->node, 0, head); wlr_scene_node_set_position(&v->pops->node, 0, head); wlr_scene_node_set_enabled(&v->head->node, head > 0);
	if (v->xw) wlr_xwayland_surface_configure(v->xw, x, y + head, w, h - head);
	else { bool self = v->floating && !v->sized && !v->large && !v->full; wlr_xdg_toplevel_set_size(v->top, self ? 0 : w, self ? 0 : h - head); // a tool or a question knows its own size
		 struct wlr_box clip = {v->top->base->current.geometry.x, v->top->base->current.geometry.y, w, h - head}; wlr_scene_subsurface_tree_set_clip(&v->body->node, &clip); }
	draw_head(v); shade_place(v); d.moving = true;
}
static struct wlr_box room(void) { return (struct wlr_box){o.gap, TOP + o.gap, d.w - 2 * o.gap, d.h - BAR - LOW - 2 * o.gap}; }
static int tiled(int s, struct window **out, int max) { int n = 0; struct window *v; wl_list_for_each(v, &d.windows, link) if (here(v, s) && !v->large && !v->floating && !v->full && n < max) out[n++] = v; return n; }
static void line_up(struct window **t, int n, struct wlr_box a, bool across) { // side by side, or one above the other
	int g = o.gap; for (int i = 0; i < n; i++) { if (across) { int w = (a.width - g * (n - 1)) / n; place(t[i], a.x + i * (w + g), a.y, i == n - 1 ? a.width - i * (w + g) : w, a.height); } else { int h = (a.height - g * (n - 1)) / n; place(t[i], a.x, a.y + i * (h + g), a.width, i == n - 1 ? a.height - i * (h + g) : h); } }
}
static void arrange(int s) {
	if (!d.w) return; struct window *v, *t[64]; int n = tiled(s, t, 64), g = o.gap; struct wlr_box a = room(); bool tall = d.h > d.w;
	switch (n ? d.how[s] : -1) {
	case WIDE: { if (n == 1) { line_up(t, 1, a, true); break; } int m = (int)((tall ? a.height : a.width) * d.ratio[s]) - g / 2; struct wlr_box b = a; if (tall) { b.height = m; a.y += m + g; a.height -= m + g; } else { b.width = m; a.x += m + g; a.width -= m + g; } line_up(t, 1, b, true); line_up(t + 1, n - 1, a, tall); break; }
	case COLUMNS: line_up(t, n, a, !tall); break;
	case GRID: { int c = (int)ceil(sqrt(n)), r = (n + c - 1) / c, h = (a.height - g * (r - 1)) / r; for (int i = 0; i < r; i++) { int k = i == r - 1 ? n - i * c : c; line_up(t + i * c, k, (struct wlr_box){a.x, a.y + i * (h + g), a.width, i == r - 1 ? a.height - i * (h + g) : h}, true); } break; }
	case ONE: for (int i = 0; i < n; i++) place(t[i], a.x, a.y, a.width, a.height); break;
	case FREE: for (int i = 0; i < n; i++) { v = t[i]; if (!v->f.width) { int w = a.width * 6 / 10, h = a.height * 7 / 10, k = i % 6; v->f = (struct wlr_box){a.x + (a.width - w) / 4 + k * px(38), a.y + (a.height - h) / 4 + k * px(34), w, h}; } if (v->f.x > d.w - px(60)) v->f.x = d.w - px(200); if (v->f.y > d.h - px(60)) v->f.y = d.h - px(200); place(v, v->f.x, v->f.y, v->f.width, v->f.height); } break;
	}
	bool full = false; wl_list_for_each(v, &d.windows, link) if (here(v, s)) { if (v->large && !v->full) place(v, 0, TOP, d.w, d.h - BAR - LOW); else if (v->full) { place(v, 0, 0, d.w, d.h); wlr_scene_node_raise_to_top(&v->tree->node); full = true; } else if (v->floating && v->f.width) place(v, v->f.x, v->f.y, v->f.width, v->f.height); }
	if (s == d.now) { wlr_scene_node_set_enabled(&d.bar->node, !full); }
	draw_bar(); draw_empty(); redraw();
}
static struct window *beside(struct window *v, int by) { struct window *t[64], *q; int n = 0, at = 0; wl_list_for_each(q, &d.windows, link) if (here(q, d.now) && n < 64) { if (q == v) at = n; t[n++] = q; } return n ? t[(at + by + n) % n] : NULL; }
static void go_space(int s) { // the windows of the new workspace come together from the outside, as people do around a fire
	if (s < 0 || s >= o.spaces || s == d.now) return; struct window *v; d.now = s; focus(d.focus[s] && here(d.focus[s], s) ? d.focus[s] : latest(s, NULL)); arrange(s);
	if (o.motion) wl_list_for_each(v, &d.windows, link) if (here(v, s) && !v->full && !v->large) { double mx = v->x + v->w / 2.0 - d.w / 2.0, my = v->y + v->h / 2.0 - d.h; v->cx = v->x + (fabs(mx) < 20 ? 0 : mx > 0 ? px(46) : -px(46)); v->cy = v->y + my * -.05 + px(8); } d.moving = true; redraw();
}
static void send_to(struct window *v, int s) {
	if (!v || s < 0 || s >= o.spaces || s == v->space) return; int old = v->space; struct window *n = latest(old, v); d.focus[old] = n;
	v->space = s; wlr_scene_node_reparent(&v->tree->node, d.space[s]); d.focus[s] = v; focus(d.focus[d.now]); arrange(old); arrange(s);
}
static void swap(struct window *a, struct window *b) {
	if (!a || !b || a == b) return; struct wl_list *pa = a->link.prev, *pb = b->link.prev;
	if (pb == &a->link) { wl_list_remove(&a->link); wl_list_insert(&b->link, &a->link); } else if (pa == &b->link) { wl_list_remove(&b->link); wl_list_insert(&a->link, &b->link); }
	else { wl_list_remove(&a->link); wl_list_insert(pb, &a->link); wl_list_remove(&b->link); wl_list_insert(pa, &b->link); }
	arrange(d.now);
}
static void set_layout(int s, int how) { d.how[s] = how; arrange(s); if (d.focus[s] && s == d.now) focus(d.focus[s]); }
static void set_float(struct window *v, bool on) { if (!v || v->full) return; v->floating = on; if (on && !v->f.width) { struct wlr_box a = room(); v->f = (struct wlr_box){a.x + a.width / 6, a.y + a.height / 8, a.width * 2 / 3, a.height * 3 / 4}; } v->sized = on; arrange(v->space); focus(v); }

/* ---------- a window comes, changes and goes ---------- */
static void load_apps_quietly(void) { static double last; if (seconds() - last < 20 || d.open) return; last = seconds(); load_entries(); free(d.archive); d.archive = NULL; }
static void keep_going(struct window *v) { v->gw = -1; }
static void on_map(struct wl_listener *l, void *data) {
	struct window *v = wl_container_of(l, v, map); v->mapped = true; v->space = d.now; struct wlr_box g;
	if (v->xw) { xcb_size_hints_t *h = v->xw->size_hints; v->floating = v->xw->parent || v->xw->modal || (h && h->max_width > 0 && h->max_width == h->min_width && h->max_height == h->min_height); v->own = v->xw->decorations != WLR_XWAYLAND_SURFACE_DECORATIONS_ALL && !v->floating;
		v->body = wlr_scene_subsurface_tree_create(v->tree, v->xw->surface); wlr_scene_node_place_below(&v->body->node, &v->pops->node); v->full = v->xw->fullscreen; }
	else { struct wlr_xdg_toplevel_state *st = &v->top->current; v->floating = v->top->parent || (st->max_width && st->max_width == st->min_width && st->max_height == st->min_height); struct wlr_server_decoration *k; wl_list_for_each(k, &d.kde->decorations, link) if (k->surface == surface(v)) v->own = k->mode == WLR_SERVER_DECORATION_MANAGER_MODE_CLIENT; }
	if (o.small && !v->xw && v->top->app_id) { static const char *const tools[] = {"calc", "monitor", "help", "zone", "tool", "ask"}; if (!strncmp(v->top->app_id, "vatra-", 6)) for (int i = 0; i < 6; i++) if (!strcmp(v->top->app_id + 6, tools[i])) v->floating = true; }
	if (v->floating) { size_of(v, &g); int hh = head_of(v); v->f = (struct wlr_box){(d.w - g.width) / 2, fmax(TOP, (d.h - g.height - hh) / 2), g.width, g.height + hh}; }
	wlr_scene_node_reparent(&v->tree->node, d.space[v->space]); arrange(v->space); v->cx = v->x; v->cy = v->y + (o.motion ? px(26) : 0); wlr_scene_node_set_position(&v->tree->node, v->cx, v->cy); wlr_scene_node_set_enabled(&v->tree->node, true);
	{ struct entry *e = app_of(v); if (!e) { load_apps_quietly(); } } sheet_close(); focus(v); d.moving = true; redraw(); // Settings would cover the new window and keep the keyboard
}
static void pointer_here(void);
static void on_unmap(struct wl_listener *l, void *data) {
	struct window *v = wl_container_of(l, v, unmap); struct window *n = latest(v->space, v); v->mapped = v->active = false; if (switching) switch_end(false); if (d.held == v) { d.held = NULL; d.hold = HOLD_NOT; wlr_scene_node_set_enabled(&d.hint->node, false); }
	for (int i = 0; i < SPACES; i++) if (d.focus[i] == v) d.focus[i] = i == v->space ? n : latest(i, v); if (d.warm == v) d.warm = NULL;
	wlr_scene_node_set_enabled(&v->tree->node, false); if (v->xw && v->body) { wlr_scene_node_destroy(&v->body->node); v->body = NULL; }
	if (v->space == d.now) focus(d.focus[d.now]); arrange(v->space); pointer_here();
}
static void on_commit(struct wl_listener *l, void *data) { // a dialog decides on its own size
	struct window *v = wl_container_of(l, v, commit); if (!v->mapped || !v->floating || v->sized || v->full || v->xw) return; struct wlr_box g; size_of(v, &g); int h = g.height + head_of(v);
	if (g.width != v->w || h != v->h) { v->x = v->f.x = fmax(0, v->x + (v->w - g.width) / 2); v->y = v->f.y = fmax(TOP, v->y + (v->h - h) / 2); v->w = v->f.width = g.width; v->h = v->f.height = h; draw_head(v); struct wlr_box clip = {v->top->base->current.geometry.x, v->top->base->current.geometry.y, g.width, g.height}; wlr_scene_subsurface_tree_set_clip(&v->body->node, &clip); d.moving = true; redraw(); }
}
static void on_title(struct wl_listener *l, void *data) { struct window *v = wl_container_of(l, v, title); if (v->mapped) { draw_head(v); if (o.bar_title) draw_bar(); redraw(); } }
static void set_full(struct window *v, bool on) { if (!v || v->full == on) return; v->full = on; if (v->xw) wlr_xwayland_surface_set_fullscreen(v->xw, on); else wlr_xdg_toplevel_set_fullscreen(v->top, on); keep_going(v); if (v->mapped) arrange(v->space); }
static void on_full(struct wl_listener *l, void *data) { struct window *v = wl_container_of(l, v, fullscreen); bool want = v->xw ? v->xw->fullscreen : v->top->requested.fullscreen; if (v->mapped) set_full(v, want); else if (!v->xw && v->top->base->initialized) wlr_xdg_surface_schedule_configure(v->top->base); }
static void on_min(struct wl_listener *l, void *data) { struct window *v = wl_container_of(l, v, minimize); if (v->mapped) set_small(v, v->xw ? ((struct wlr_xwayland_minimize_event *)data)->minimize : true); }
static void on_max(struct wl_listener *l, void *data) { struct window *v = wl_container_of(l, v, maximize); if (v->mapped) set_large(v, v->xw ? !v->large : v->top->requested.maximized); if (!v->xw && v->top->base->initialized) wlr_xdg_surface_schedule_configure(v->top->base); }
static void hold(struct window *v, int how, uint32_t edges) {
	if (!v || v->full) return; if (how == HOLD_SIZE && v->large) return; if (how == HOLD_SIZE && !floats(v)) { v->f = (struct wlr_box){v->x, v->y, v->w, v->h}; v->floating = v->sized = true; arrange(v->space); focus(v); } d.hold = how; d.held = v; d.edges = edges; d.gx = d.cursor->x; d.gy = d.cursor->y; d.start = (struct wlr_box){v->x, v->y, v->w, v->h}; d.snap = 0; }
static void on_move(struct wl_listener *l, void *data) { struct window *v = wl_container_of(l, v, move); if (v->mapped) hold(v, HOLD_MOVE, 0); }
static void on_resize(struct wl_listener *l, void *data) { struct window *v = wl_container_of(l, v, resize); if (v->mapped) hold(v, HOLD_SIZE, v->xw ? ((struct wlr_xwayland_resize_event *)data)->edges : ((struct wlr_xdg_toplevel_resize_event *)data)->edges); }
static void on_gone(struct wl_listener *l, void *data) {
	struct window *v = wl_container_of(l, v, destroy); struct wl_listener *all[] = {&v->map, &v->unmap, &v->commit, &v->destroy, &v->title, &v->fullscreen, &v->maximize, &v->minimize, &v->move, &v->resize, &v->associate, &v->dissociate, &v->configure, &v->activate};
	for (size_t i = 0; i < sizeof all / sizeof *all; i++) if (all[i]->link.next) wl_list_remove(&all[i]->link);
	wl_list_remove(&v->link); wlr_scene_node_destroy(&v->tree->node); free(v);
}
static void pointer(uint32_t time); static void pointer_here(void) { // what lies under a mouse that stands still has changed
	if (d.hold || d.locked || !d.cursor) return; double t = d.touched; struct timespec n; clock_gettime(CLOCK_MONOTONIC, &n); pointer((uint32_t)(n.tv_sec * 1000 + n.tv_nsec / 1000000)); d.touched = t; }
static void shade_make(struct window *v);
static struct window *new_window(void) { struct window *v = calloc(1, sizeof *v); v->tree = wlr_scene_tree_create(d.space[d.now]); v->tree->node.data = v; wlr_scene_node_set_enabled(&v->tree->node, false); shade_make(v); v->head = wlr_scene_buffer_create(v->tree, NULL); v->pops = wlr_scene_tree_create(v->tree); wl_list_insert(d.windows.prev, &v->link); return v; }
static void on_new_xdg(struct wl_listener *l, void *data) {
	struct wlr_xdg_surface *s = data;
	if (s->role == WLR_XDG_SURFACE_ROLE_POPUP) {
		struct wlr_xdg_surface *p = wlr_xdg_surface_try_from_wlr_surface(s->popup->parent); if (!p || !p->data) return; struct wlr_scene_tree *up = p->data; s->data = wlr_scene_xdg_surface_create(up, s);
		while (up && !up->node.data) up = up->node.parent; struct window *v = up ? up->node.data : NULL; // menus stay on the screen
		if (v) { struct wlr_box r = {-v->x, -v->y - head_of(v) + TOP, d.w, d.h - BAR}; wlr_xdg_popup_unconstrain_from_box(s->popup, &r); } return; }
	if (s->role != WLR_XDG_SURFACE_ROLE_TOPLEVEL) return;
	struct window *v = new_window(); v->top = s->toplevel; v->body = wlr_scene_xdg_surface_create(v->tree, s); wlr_scene_node_place_below(&v->body->node, &v->pops->node); s->data = v->pops;
	wlr_xdg_toplevel_set_tiled(s->toplevel, WLR_EDGE_TOP | WLR_EDGE_BOTTOM | WLR_EDGE_LEFT | WLR_EDGE_RIGHT);
	ON(&s->surface->events.map, v->map, on_map); ON(&s->surface->events.unmap, v->unmap, on_unmap); ON(&s->surface->events.commit, v->commit, on_commit); ON(&s->events.destroy, v->destroy, on_gone);
	ON(&s->toplevel->events.set_title, v->title, on_title); ON(&s->toplevel->events.request_fullscreen, v->fullscreen, on_full); ON(&s->toplevel->events.request_maximize, v->maximize, on_max); ON(&s->toplevel->events.request_minimize, v->minimize, on_min); ON(&s->toplevel->events.request_move, v->move, on_move); ON(&s->toplevel->events.request_resize, v->resize, on_resize);
}
static void on_deco(struct wl_listener *l, void *data) { wlr_xdg_toplevel_decoration_v1_set_mode(data, WLR_XDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE); }
static void on_kde_mode(struct wl_listener *l, void *data) { struct kde *k = wl_container_of(l, k, mode); struct window *v; wl_list_for_each(v, &d.windows, link) if (v->mapped && surface(v) == k->deco->surface) { v->own = k->deco->mode == WLR_SERVER_DECORATION_MANAGER_MODE_CLIENT; keep_going(v); arrange(v->space); } }
static void on_kde_gone(struct wl_listener *l, void *data) { struct kde *k = wl_container_of(l, k, destroy); wl_list_remove(&k->mode.link); wl_list_remove(&k->destroy.link); free(k); }
static void on_kde(struct wl_listener *l, void *data) { struct kde *k = calloc(1, sizeof *k); k->deco = data; ON(&k->deco->events.mode, k->mode, on_kde_mode); ON(&k->deco->events.destroy, k->destroy, on_kde_gone); }

/* ---------- programs for the older X11 ---------- */
struct small { struct wlr_xwayland_surface *xw; struct wlr_scene_tree *tree; struct wl_listener map, unmap, destroy, associate, dissociate, configure, geometry; }; // menus and tips, which place themselves
static void small_map(struct wl_listener *l, void *data) { struct small *s = wl_container_of(l, s, map); s->tree = wlr_scene_subsurface_tree_create(d.loose, s->xw->surface); wlr_scene_node_set_position(&s->tree->node, s->xw->x, s->xw->y); if (wlr_xwayland_or_surface_wants_focus(s->xw)) { struct wlr_keyboard *k = wlr_seat_get_keyboard(d.seat); if (k) wlr_seat_keyboard_notify_enter(d.seat, s->xw->surface, k->keycodes, k->num_keycodes, &k->modifiers); } redraw(); }
static void small_unmap(struct wl_listener *l, void *data) { struct small *s = wl_container_of(l, s, unmap); if (s->tree) wlr_scene_node_destroy(&s->tree->node); s->tree = NULL; if (d.focus[d.now]) focus(d.focus[d.now]); redraw(); }
static void small_in(struct wl_listener *l, void *data) { struct small *s = wl_container_of(l, s, associate); ON(&s->xw->surface->events.map, s->map, small_map); ON(&s->xw->surface->events.unmap, s->unmap, small_unmap); }
static void small_out(struct wl_listener *l, void *data) { struct small *s = wl_container_of(l, s, dissociate); wl_list_remove(&s->map.link); wl_list_remove(&s->unmap.link); }
static void small_ask(struct wl_listener *l, void *data) { struct wlr_xwayland_surface_configure_event *e = data; wlr_xwayland_surface_configure(e->surface, e->x, e->y, e->width, e->height); }
static void small_place(struct wl_listener *l, void *data) { struct small *s = wl_container_of(l, s, geometry); if (s->tree) wlr_scene_node_set_position(&s->tree->node, s->xw->x, s->xw->y); redraw(); }
static void small_gone(struct wl_listener *l, void *data) { struct small *s = wl_container_of(l, s, destroy); wl_list_remove(&s->destroy.link); wl_list_remove(&s->associate.link); wl_list_remove(&s->dissociate.link); wl_list_remove(&s->configure.link); wl_list_remove(&s->geometry.link); free(s); }
static void x_in(struct wl_listener *l, void *data) { struct window *v = wl_container_of(l, v, associate); ON(&v->xw->surface->events.map, v->map, on_map); ON(&v->xw->surface->events.unmap, v->unmap, on_unmap); }
static void x_out(struct wl_listener *l, void *data) { struct window *v = wl_container_of(l, v, dissociate); wl_list_remove(&v->map.link); wl_list_remove(&v->unmap.link); v->map.link.next = v->unmap.link.next = NULL; }
static void x_ask(struct wl_listener *l, void *data) { struct window *v = wl_container_of(l, v, configure); struct wlr_xwayland_surface_configure_event *e = data;
	if (v->mapped && v->floating && !v->sized && !v->full) { v->f.width = e->width; v->f.height = e->height + head_of(v); place(v, v->f.x, v->f.y, v->f.width, v->f.height); redraw(); } else if (v->mapped) wlr_xwayland_surface_configure(v->xw, v->x, v->y + head_of(v), v->w, v->h - head_of(v)); else wlr_xwayland_surface_configure(v->xw, e->x, e->y, e->width, e->height); }
static void x_activate(struct wl_listener *l, void *data) { struct window *v = wl_container_of(l, v, activate); if (v->mapped && v->space == d.now) focus(v); }
static void on_new_x(struct wl_listener *l, void *data) {
	struct wlr_xwayland_surface *x = data;
	if (x->override_redirect) { struct small *s = calloc(1, sizeof *s); s->xw = x; ON(&x->events.associate, s->associate, small_in); ON(&x->events.dissociate, s->dissociate, small_out); ON(&x->events.request_configure, s->configure, small_ask); ON(&x->events.set_geometry, s->geometry, small_place); ON(&x->events.destroy, s->destroy, small_gone); return; }
	struct window *v = new_window(); v->xw = x; ON(&x->events.associate, v->associate, x_in); ON(&x->events.dissociate, v->dissociate, x_out); ON(&x->events.request_configure, v->configure, x_ask); ON(&x->events.request_activate, v->activate, x_activate); ON(&x->events.destroy, v->destroy, on_gone);
	ON(&x->events.set_title, v->title, on_title); ON(&x->events.request_fullscreen, v->fullscreen, on_full); ON(&x->events.request_maximize, v->maximize, on_max); ON(&x->events.request_minimize, v->minimize, on_min); ON(&x->events.request_move, v->move, on_move); ON(&x->events.request_resize, v->resize, on_resize);
}
static void on_x_ready(struct wl_listener *l, void *data) { wlr_xwayland_set_seat(d.x, d.seat); }
#include "sheet.h"
/* ---------- lock ---------- */
static bool has_password(void) { return system("/usr/bin/orbit-check any") == 0; }
static void lock_now(void) { if (d.locked) return; if (o.vault_shut) spawn("[ -d ~/.local/share/vatra/private ] && /usr/lib/orbit/vault close"); menu_hide(); side_set(false); overview_set(false); switch_end(false); panel_open(false); sheet_close(); d.locked = true; d.wrong = false; d.secret[0] = 0; d.empty_lock = !has_password(); d.hold = HOLD_NOT; d.held = NULL; wlr_seat_keyboard_notify_clear_focus(d.seat); wlr_seat_pointer_clear_focus(d.seat); draw_lock(); redraw(); }
static void unlock(void) { d.locked = false; explicit_bzero(d.secret, sizeof d.secret); d.touched = seconds(); draw_lock(); focus(d.focus[d.now]); redraw(); }
static void try_secret(void) {
	if (d.empty_lock) { unlock(); return; } if (d.check || !d.secret[0]) return; int p[2]; if (pipe2(p, O_CLOEXEC)) return;
	pid_t c = fork(); if (c == 0) { sigset_t s; sigemptyset(&s); sigprocmask(SIG_SETMASK, &s, NULL); dup2(p[0], 0); execl("/usr/bin/orbit-check", "orbit-check", (char *)NULL); _exit(1); }
	close(p[0]); if (c > 0) { ssize_t w = write(p[1], d.secret, strlen(d.secret)); (void)w; d.check = c; } close(p[1]); explicit_bzero(d.secret, sizeof d.secret); draw_lock();
}
static void backspace(char *s, bool all) { size_t n = strlen(s); if (all) n = 0; else if (n) { do n--; while (n && ((unsigned char)s[n] & 0xC0) == 0x80); } s[n] = 0; }
static void lock_key(xkb_keysym_t k, const char *utf, uint32_t mods) {
	if (d.check) return; if (k == XKB_KEY_Return || k == XKB_KEY_KP_Enter) { try_secret(); return; } if (k == XKB_KEY_Escape) backspace(d.secret, true); else if (k == XKB_KEY_BackSpace) backspace(d.secret, mods & WLR_MODIFIER_CTRL); else if (utf[0] && !iscntrl((unsigned char)utf[0]) && strlen(d.secret) + strlen(utf) < sizeof d.secret) { strcat(d.secret, utf); d.wrong = false; } draw_lock();
}

/* ---------- what is under the pointer ---------- */
static int under(double x, double y, struct window **win, struct wlr_surface **surf, double *sx, double *sy) {
	*win = NULL; *surf = NULL; if (d.locked) return ON_LOCK; if (ask_.on) { *sx = (x - d.ask->node.x) / K; *sy = (y - d.ask->node.y) / K; return ON_ASK; }
	struct wlr_scene_node *n = NULL; struct wlr_scene_tree *from[] = {d.over, d.ui, d.loose, d.stage, d.back}; for (int i = 0; i < 5 && !n; i++) n = wlr_scene_node_at(&from[i]->node, x, y, sx, sy); // the warm light above everything does not catch the mouse
	if (!n || n->type != WLR_SCENE_NODE_BUFFER) return ON_NOTHING;
	struct { struct wlr_scene_buffer *b; int on; } own_[] = {{d.bar, ON_BAR}, {d.panel, ON_PANEL}, {d.sheet, ON_SHEET}, {d.menu, ON_MENU}, {d.over_, ON_OVER}, {d.side, ON_SIDE}, {d.pops, ON_NOTE}, {d.prev, ON_PREV}, {d.board, ON_BOARD}, {d.dock, ON_DOCK}}; for (int i = 0; i < 10; i++) if (n == &own_[i].b->node) { *sx /= K; *sy /= K; if (own_[i].on == ON_DOCK ? dock_on(*sx, *sy) : own_[i].on != ON_NOTE) return own_[i].on; if (own_[i].on == ON_NOTE) for (int k = 0; k < nspots; k++) if (*sy >= nspot[k].y && *sy < nspot[k].y + nspot[k].h) return ON_NOTE; wlr_scene_node_set_enabled(n, false); int r = under(x, y, win, surf, sx, sy); wlr_scene_node_set_enabled(n, true); return r; }
	struct wlr_scene_surface *q = wlr_scene_surface_try_from_buffer(wlr_scene_buffer_from_node(n)); if (q) *surf = q->surface;
	struct wlr_scene_tree *t = n->parent; while (t && !t->node.data) t = t->node.parent; if (!t) return q ? ON_WINDOW : ON_NOTHING; *win = t->node.data;
	if (n == &(*win)->head->node) { if (head_of(*win) <= px(3)) return ON_HEAD; double r = ((*win)->w - *sx) / K; if (o.btn_left) { r = *sx / K; if (o.dots) return r < 9 ? ON_HEAD : r < 31 ? ON_CLOSE : r < 53 ? ON_MIN : r < 76 ? ON_MAX : ON_HEAD; return r < 38 ? ON_CLOSE : r < 76 ? ON_MIN : r < 114 ? ON_MAX : ON_HEAD; } return r < 38 ? ON_CLOSE : r < 76 ? ON_MAX : r < 114 ? ON_MIN : ON_HEAD; }
	return ON_WINDOW;
}
static bool on_divider(double x, double y) { struct window *t[64]; if (d.how[d.now] != WIDE || tiled(d.now, t, 64) < 2 || d.h > d.w || y < TOP || y > TOP + d.h - BAR) return false; double e = t[0]->x + t[0]->w; return x >= e - 3 && x <= e + o.gap + 3; }
static struct window *on_edge(double x, double y, uint32_t *edges, struct window *below) { // just outside a window, unless something else covers that place
	double m = px(9), z = px(22); *edges = 0; struct wlr_scene_node *n;
	wl_list_for_each_reverse(n, &d.space[d.now]->children, link) {
		struct window *v = n->data; if (!v || !n->enabled) continue; if (v == below) return NULL; if (!v->mapped || v->small || v->large || v->full || (!floats(v) && v != d.focus[d.now])) continue;
		if (x < v->x - m || y < v->y - m || x > v->x + v->w + m || y > v->y + v->h + m) continue;
		if (x < v->x) *edges |= WLR_EDGE_LEFT; else if (x >= v->x + v->w) *edges |= WLR_EDGE_RIGHT; if (y < v->y) *edges |= WLR_EDGE_TOP; else if (y >= v->y + v->h) *edges |= WLR_EDGE_BOTTOM; if (!*edges) return NULL;
		if (*edges & (WLR_EDGE_LEFT | WLR_EDGE_RIGHT)) { if (y < v->y + z) *edges |= WLR_EDGE_TOP; else if (y > v->y + v->h - z) *edges |= WLR_EDGE_BOTTOM; } else { if (x < v->x + z) *edges |= WLR_EDGE_LEFT; else if (x > v->x + v->w - z) *edges |= WLR_EDGE_RIGHT; } return v;
	}
	return NULL;
}
static const char *edge_cursor(uint32_t e) { bool l = e & WLR_EDGE_LEFT, r = e & WLR_EDGE_RIGHT, t = e & WLR_EDGE_TOP, b = e & WLR_EDGE_BOTTOM; return (l && t) || (r && b) ? "nwse-resize" : (r && t) || (l && b) ? "nesw-resize" : l || r ? "ew-resize" : "ns-resize"; }
static struct wlr_box snap_box(int s) { struct wlr_box a = room(); int g = o.gap; if (s > 3) { int w = (a.width - g) / 2, h = (a.height - g) / 2; if (s & 1) a.x += a.width - w; if (s > 5) a.y += a.height - h; a.width = w; a.height = h; } if (s == 1) a.width = (a.width - g) / 2; if (s == 2) { int w = (a.width - g) / 2; a.x += a.width - w; a.width = w; } return a; }
static struct window *tile_at(double x, double y, struct window *but) { struct window *t[64]; int n = tiled(d.now, t, 64); if (d.how[d.now] == ONE) return NULL; for (int i = 0; i < n; i++) if (t[i] != but && x >= t[i]->x && x < t[i]->x + t[i]->w && y >= t[i]->y && y < t[i]->y + t[i]->h) return t[i]; return NULL; }
static void take_area(struct wlr_box b);
static void pointer(uint32_t time) {
	double X = d.cursor->x, Y = d.cursor->y; d.touched = seconds(); struct window *v = d.held;
	if (d.hold == HOLD_DIVIDER) { d.ratio[d.now] = fmin(.85, fmax(.15, (X - o.gap) / (d.w - 2.0 * o.gap))); arrange(d.now); return; }
	if (d.hold == HOLD_SLIDER) { slide_to(X / K); redraw(); return; }
	if (d.hold == HOLD_SIZE && v) { struct wlr_box b = d.start; int dx = X - d.gx, dy = Y - d.gy, mw = px(160), mh = px(110); if (d.edges & WLR_EDGE_RIGHT) b.width = fmax(mw, b.width + dx); if (d.edges & WLR_EDGE_BOTTOM) b.height = fmax(mh, b.height + dy); if (d.edges & WLR_EDGE_LEFT) { int w = fmax(mw, b.width - dx); b.x += b.width - w; b.width = w; } if (d.edges & WLR_EDGE_TOP) { int h = fmax(mh, b.height - dy); b.y += b.height - h; b.height = h; } v->f = b; v->sized = true; place(v, b.x, b.y, b.width, b.height); v->cx = v->x; v->cy = v->y; redraw(); return; }
	struct wlr_surface *s; double sx = 0, sy = 0;
	if (d.hold == HOLD_SIDE) { side_value(side_hold, (X - d.side->node.x) / K); redraw(); return; }
	if (d.hold == HOLD_AREA) { struct wlr_box b = {fmin(X, d.gx), fmin(Y, d.gy), fabs(X - d.gx) + 1, fabs(Y - d.gy) + 1}; wlr_scene_node_set_position(&d.hint->node, b.x, b.y); wlr_scene_rect_set_size(d.hint, b.width, b.height); wlr_scene_node_set_enabled(&d.hint->node, true); d.start = b; redraw(); return; }
	if (d.hold == HOLD_MOVE && v) {
		if (hypot(X - d.gx, Y - d.gy) < 6 && v->cx == v->x && !d.snap) return; // a click with an unsteady hand is not a move
		if (v->large) { double f = (d.gx - v->x) / fmax(1, v->w); set_large(v, false); if (floats(v)) { v->f.x = (int)(X - v->f.width * f); v->f.y = TOP; place(v, v->f.x, v->f.y, v->f.width, v->f.height); } d.start = (struct wlr_box){v->x, v->y, v->w, v->h}; d.gx = X; d.gy = Y; }
		if (!floats(v)) { v->cx = d.start.x + X - d.gx; v->cy = d.start.y + Y - d.gy; wlr_scene_node_raise_to_top(&v->tree->node); struct window *q = tile_at(X, Y, v); wlr_scene_node_set_enabled(&d.hint->node, q); if (q) { wlr_scene_node_set_position(&d.hint->node, q->x, q->y); wlr_scene_rect_set_size(d.hint, q->w, q->h); } d.moving = true; redraw(); return; }
		v->f = (struct wlr_box){d.start.x + X - d.gx, fmax(TOP, d.start.y + Y - d.gy), v->w, v->h}; v->x = v->cx = v->f.x; v->y = v->cy = v->f.y; if (v->xw) wlr_xwayland_surface_configure(v->xw, v->x, v->y + head_of(v), v->w, v->h - head_of(v));
		{ int z = px(110); d.snap = X <= 2 ? (Y < TOP + z ? 4 : Y > d.h - z ? 6 : 1) : X >= d.w - 3 ? (Y < TOP + z ? 5 : Y > d.h - z ? 7 : 2) : Y <= TOP + 3 ? 3 : 0; } wlr_scene_node_set_enabled(&d.hint->node, d.snap); if (d.snap) { struct wlr_box b = snap_box(d.snap); wlr_scene_node_set_position(&d.hint->node, b.x, b.y); wlr_scene_rect_set_size(d.hint, b.width, b.height); } d.moving = true; redraw(); return; }
	corners(X, Y); if (o.style == S_DOCK_ && o.hide) dock_near(Y);
	if (d.picking) { wlr_cursor_set_xcursor(d.cursor, d.cursors, "crosshair"); wlr_seat_pointer_clear_focus(d.seat); return; }
	int on = under(X, Y, &v, &s, &sx, &sy); if (on == ON_LOCK) { wlr_cursor_set_xcursor(d.cursor, d.cursors, "default"); return; }
	{ struct window *w = on == ON_MIN || on == ON_MAX || on == ON_CLOSE ? v : NULL, *old = d.warm; if (w != old || (w && on != d.warm_part)) { d.warm = w; d.warm_part = on; if (old) draw_head(old); if (w) draw_head(w); redraw(); if (w && on == ON_MAX && !board_on) wait_for(WAIT_BOARD, 550); else if (wait_what == WAIT_BOARD) wait_for(WAIT_NOT, 0); } }
	hover(on, sx, sy); if (on == ON_BOARD) { board_move(sx, sy); wlr_cursor_set_xcursor(d.cursor, d.cursors, "default"); wlr_seat_pointer_clear_focus(d.seat); return; } if (board_on && (X < board_x - px(30) || Y < board_y - px(50) || X > board_x + px(3 * (BW + BPAD) + 44) || Y > board_y + px(2 * (BH + BPAD) + 70))) board_hide();
	if (on == ON_PREV || on == ON_DOCK) { wlr_cursor_set_xcursor(d.cursor, d.cursors, "default"); wlr_seat_pointer_clear_focus(d.seat); return; }
	if (on == ON_ASK) { for (int i = 0; i < ask_.n; i++) if (sx >= ask_at[i].x && sx < ask_at[i].x + ask_at[i].w && sy > 100 && i != ask_.pick) { ask_.pick = i; ask_draw(); } wlr_cursor_set_xcursor(d.cursor, d.cursors, "default"); return; }
	if (on == ON_MENU) { menu_move(sy); wlr_cursor_set_xcursor(d.cursor, d.cursors, "default"); wlr_seat_pointer_clear_focus(d.seat); return; }
	if (on == ON_PANEL && d.open) { int i = d.top + (int)floor((sy - LTOP) / LROW); if (sy >= LTOP && i < d.count && i != d.pick && i < d.top + rows()) { d.pick = i; d.asking = NULL; draw_panel(); redraw(); } }
	uint32_t e; if (!menu_on && (on == ON_NOTHING || v) && !(on == ON_NOTHING && on_divider(X, Y)) && on_edge(X, Y, &e, v)) { wlr_cursor_set_xcursor(d.cursor, d.cursors, edge_cursor(e)); wlr_seat_pointer_clear_focus(d.seat); return; }
	if (o.follow && v && v != d.focus[d.now] && !d.open && !d.settings && !menu_on) focus(v);
	if (s && !menu_on) { wlr_seat_pointer_notify_enter(d.seat, s, sx, sy); wlr_seat_pointer_notify_motion(d.seat, time, sx, sy); return; }
	wlr_cursor_set_xcursor(d.cursor, d.cursors, on == ON_NOTHING && on_divider(X, Y) ? "ew-resize" : "default"); wlr_seat_pointer_clear_focus(d.seat);
}
static void on_motion(struct wl_listener *l, void *data) { struct wlr_pointer_motion_event *e = data; wlr_cursor_move(d.cursor, &e->pointer->base, e->delta_x, e->delta_y); pointer(e->time_msec); }
static void on_motion_abs(struct wl_listener *l, void *data) { struct wlr_pointer_motion_absolute_event *e = data; wlr_cursor_warp_absolute(d.cursor, &e->pointer->base, e->x, e->y); pointer(e->time_msec); }
static void let_go(void) {
	struct window *v = d.held; int how = d.hold; if (how == HOLD_MOVE && v && !floats(v)) { d.hold = HOLD_NOT; struct window *q = tile_at(d.cursor->x, d.cursor->y, v); if (q && v->cx != v->x) swap(v, q); else arrange(v->space); }
	else if (how == HOLD_MOVE && v && d.snap == 3) { v->f = d.start; set_large(v, true); } else if (how == HOLD_MOVE && v && d.snap) { v->before = d.start; v->f = snap_box(d.snap); v->sized = true; arrange(v->space); }
	if (how == HOLD_SIDE) { side_let_go(side_hold); side_hold = -1; }
	if (d.hold == HOLD_SLIDER && sliding >= 0) { int *n = row[sliding].num; sliding = -1; changed(n); if (d.settings) draw_sheet(); } wlr_scene_node_set_enabled(&d.hint->node, false); d.hold = HOLD_NOT; d.held = NULL; d.snap = 0; redraw(); if (how == HOLD_AREA) { d.picking = false; if (d.start.width > 5 && d.start.height > 5) take_area(d.start); }
}
static void bar_click(double sx, uint32_t button, double X) {
	double by = BLOW ? d.h - BAR : BAR; for (int i = 0; i < d.zones; i++) if (sx >= d.zone[i].a && sx < d.zone[i].b) { int k = d.zone[i].i; switch (d.zone[i].what) {
		case BAR_MARK: if (button == BTN_RIGHT) power_menu(); else if (d.settings) sheet_close(); else panel_open(!d.open); return; case BAR_SPACE: if (button == BTN_RIGHT) overview_set(true); else go_space(k); return; case BAR_LAYOUT: if (button == BTN_RIGHT) desk_menu(X, by); else act(DO_LAYOUT); return;
		case BAR_LOAD: spawn("vatra monitor"); return; case BAR_CLOCK: case BAR_SOUND: case BAR_NET: if (button == BTN_MIDDLE) act(DO_MUTE); else side_set(!d.side_open); return;
		case BAR_TASK: if (k < tasks) { char id[64]; snprintf(id, 64, "%s", task[k].id); if (button == BTN_RIGHT) app_menu(id, X - px(20), by); else if (button == BTN_MIDDLE) { struct entry *e = entry_by(id); if (e) launch(e); } else task_click(k); } return; } }
	if (button == BTN_RIGHT) { menu_begin(); menu_add("settings", "Settings of the bar", m_sheet, NULL, 1); menu_add("grid", "All workspaces", m_act, NULL, DO_OVERVIEW); menu_add("monitor", "Monitor", m_run, "vatra monitor", 0); menu_show(X, by); }
}
static void on_button(struct wl_listener *l, void *data) {
	struct wlr_pointer_button_event *e = data; d.lonely = false; d.touched = seconds(); static bool eaten;
	if (e->state == WLR_BUTTON_RELEASED) { if (d.hold) let_go(); if (!eaten) wlr_seat_pointer_notify_button(d.seat, e->time_msec, e->button, e->state); eaten = false; return; }
	struct window *v; struct wlr_surface *s; double sx = 0, sy = 0, X = d.cursor->x, Y = d.cursor->y; uint32_t edges; eaten = true;
	if (d.picking && !d.locked) { if (e->button != BTN_LEFT) { d.picking = false; toast("No picture taken"); } else { d.hold = HOLD_AREA; d.gx = X; d.gy = Y; d.start.width = d.start.height = 0; } return; }
	int on = under(X, Y, &v, &s, &sx, &sy); if (on == ON_LOCK) return;
	if (on == ON_ASK) { for (int i = 0; i < ask_.n; i++) if (sx >= ask_at[i].x && sx < ask_at[i].x + ask_at[i].w && sy > 100) { ask_end(i); return; } return; }
	if (board_on) { if (on == ON_BOARD) board_click(sx, sy); else board_hide(); return; } if (wait_what == WAIT_BOARD || wait_what == WAIT_PREV) wait_for(WAIT_NOT, 0); if (on == ON_PREV) { pv_click(sx, sy, e->button); return; } pv_hide();
	if (menu_on) { if (on == ON_MENU) menu_do((int)floor((sy - 6) / MROW)); else menu_hide(); return; }
	if (on == ON_OVER) { for (int i = ovs - 1; i >= 0; i--) if (sx >= ov[i].x && sx < ov[i].x + ov[i].w && sy >= ov[i].y && sy < ov[i].y + ov[i].h) { struct window *w = ov[i].v; int k = ov[i].space; overview_set(false); if (w && alive(w)) bring(w); else go_space(k); return; } overview_set(false); return; }
	if (on == ON_NOTE) { for (int k = nspots - 1; k >= 0; k--) if (sx >= nspot[k].x && sx < nspot[k].x + nspot[k].w && sy >= nspot[k].y && sy < nspot[k].y + nspot[k].h) { note_click(nspot[k].note, nspot[k].act); return; } return; }
	if (on != ON_PANEL && on != ON_BAR && !(on == ON_DOCK && dock_is_mark(sx)) && d.open) panel_open(false); if (on != ON_SIDE && on != ON_BAR && d.side_open) side_set(false);
	if (on == ON_SHEET) { sheet_click(sx, sy); redraw(); return; } if (on == ON_SIDE) { side_click(sx, sy); if (side_hold >= 0) d.hold = HOLD_SIDE; redraw(); return; }
	struct wlr_keyboard *k = wlr_seat_get_keyboard(d.seat); bool super = k && (wlr_keyboard_get_modifiers(k) & WLR_MODIFIER_LOGO);
	if (v && super && (e->button == BTN_LEFT || e->button == BTN_RIGHT)) { focus(v); if (e->button == BTN_LEFT) hold(v, HOLD_MOVE, 0); else if (floats(v)) hold(v, HOLD_SIZE, (X < v->x + v->w / 2 ? WLR_EDGE_LEFT : WLR_EDGE_RIGHT) | (Y < v->y + v->h / 2 ? WLR_EDGE_TOP : WLR_EDGE_BOTTOM)); else if (d.how[d.now] == WIDE) d.hold = HOLD_DIVIDER; return; }
	if ((on == ON_NOTHING || v) && e->button == BTN_LEFT && !(on == ON_NOTHING && on_divider(X, Y))) { struct window *q = on_edge(X, Y, &edges, v); if (q) { focus(q); hold(q, HOLD_SIZE, edges); return; } }
	if (on == ON_NOTHING) { if (e->button == BTN_LEFT && on_divider(X, Y)) { d.hold = HOLD_DIVIDER; return; } if (e->button == BTN_RIGHT) desk_menu(X, Y); return; }
	if (on == ON_BAR) { bar_click(sx, e->button, X); return; } if (on == ON_DOCK) { dock_click(sx, e->button, X); return; }
	if (on == ON_PANEL) { if (sy > 88 && sy < 126 && !d.query[0]) { for (int i = 0; i < cat_n; i++) if (sx >= cat_x[i] && sx < cat_x[i + 1]) { d.cat = i; search(); draw_panel(); redraw(); } return; } if (sy >= LTOP && d.pick < d.count) { int i = d.top + (int)floor((sy - LTOP) / LROW); if (i < d.count) { d.pick = i; if (e->button == BTN_RIGHT) { if (*d.hits[i]->id) app_menu(d.hits[i]->id, X, Y); } else panel_run(); redraw(); } } return; }
	if (v) { if (on == ON_WINDOW) sheet_close(); focus(v);
		if (e->button == BTN_RIGHT && on == ON_MAX) { board_show(v, X, v->y + HEAD + 2); return; } if (e->button == BTN_RIGHT && on != ON_WINDOW) { window_menu(v, X, Y); return; }
		if (on == ON_CLOSE) { ask_close(v); return; } if (on == ON_MIN) { set_small(v, true); return; } if (on == ON_MAX) { set_large(v, !v->large); return; }
		if (on == ON_HEAD) { if (e->button == BTN_LEFT) { if (e->time_msec - d.clicked < 350) { d.clicked = 0; set_large(v, !v->large); return; } d.clicked = e->time_msec; hold(v, HOLD_MOVE, 0); } else if (e->button == BTN_MIDDLE) ask_close(v); return; } }
	eaten = false; wlr_seat_pointer_notify_button(d.seat, e->time_msec, e->button, e->state);
}
static void on_axis(struct wl_listener *l, void *data) {
	struct wlr_pointer_axis_event *e = data; struct window *v; struct wlr_surface *s; double sx, sy; d.touched = seconds(); int on = under(d.cursor->x, d.cursor->y, &v, &s, &sx, &sy); if (on == ON_LOCK || on == ON_ASK || on == ON_MENU || on == ON_OVER) return; bool down = e->delta > 0; if (on == ON_SIDE) { if (e->delta) { side_scroll = (int)fmax(0, fmin(notes_n - 1, side_scroll + (down ? 1 : -1))); side_draw(); } return; }
	if (on == ON_BAR) { if (fabs(e->delta) < 5) return; for (int i = 0; i < d.zones; i++) if (d.zone[i].what == BAR_SOUND && sx >= d.zone[i].a && sx < d.zone[i].b) { act(down ? DO_QUIETER : DO_LOUDER); return; } go_space(d.now + (down ? 1 : -1)); return; }
	if (on == ON_PANEL) { panel_move(down ? 1 : -1); redraw(); return; } if (on == ON_SHEET) { sheet_scroll(e->delta * 4 * o.wheel / 100); redraw(); return; }
	wlr_seat_pointer_notify_axis(d.seat, e->time_msec, e->orientation, e->delta * o.wheel / 100, e->delta_discrete * o.wheel / 100, e->source);
}
static void on_cframe(struct wl_listener *l, void *data) { wlr_seat_pointer_notify_frame(d.seat); }
static void on_req_cursor(struct wl_listener *l, void *data) { struct wlr_seat_pointer_request_set_cursor_event *e = data; if (!d.locked && d.seat->pointer_state.focused_client == e->seat_client) wlr_cursor_set_surface(d.cursor, e->surface, e->hotspot_x, e->hotspot_y); }
static void on_req_sel(struct wl_listener *l, void *data) { struct wlr_seat_request_set_selection_event *e = data; wlr_seat_set_selection(d.seat, e->source, e->serial); }
static void on_req_psel(struct wl_listener *l, void *data) { struct wlr_seat_request_set_primary_selection_event *e = data; wlr_seat_set_primary_selection(d.seat, e->source, e->serial); }

/* ---------- keys ---------- */
static void take_area(struct wlr_box b) { char t[400]; snprintf(t, sizeof t, "sleep .15; mkdir -p ~/Pictures; f=~/Pictures/$(date +%%Y-%%m-%%d-%%H%%M%%S).png; grim -g '%d,%d %dx%d' \"$f\" && vatra notify 'Picture saved' \"$f\" \"mark=Draw on it|open=Open|folder=Show in Files\" \"$f\"", b.x, b.y, b.width, b.height); spawn(t); }
static void sound(const char *what) { char b[400]; snprintf(b, sizeof b, "%s; { pactl get-sink-volume @DEFAULT_SINK@ | grep -o '[0-9]*%%' | head -1 | sed 's/^/sound /;s/%%//'; pactl get-sink-mute @DEFAULT_SINK@ | grep -q yes && echo sound off; } > \"$XDG_RUNTIME_DIR/orbit-say\"", what); spawn(b); }
static void next_group(void) { if (!*o.keyboard2) { toast("Choose a second layout in Settings"); return; } d.group = !d.group; struct keyboard *b; wl_list_for_each(b, &d.keyboards, link) wlr_keyboard_notify_modifiers(b->kb, b->kb->modifiers.depressed, b->kb->modifiers.latched, b->kb->modifiers.locked, d.group); const char *c = d.group ? o.keyboard2 : o.keyboard; for (int i = 0; i < KBS; i++) if (!strcmp(kb_code[i], c)) toast(kb_name[i]); }
static void act(int what) {
	struct window *v = d.focus[d.now], *n; char t[64];
	switch (what) {
	case DO_TERMINAL: spawn("foot"); break; case DO_FIND: panel_open(!d.open); break; case DO_SETTINGS: if (d.settings) sheet_close(); else sheet_open(-1); break;
	case DO_CLOSE: if (v) ask_close(v); break; case DO_FULL: if (v) set_full(v, !v->full); break; case DO_FLOAT: if (v) set_float(v, !v->floating); break; case DO_MIN: if (v) set_small(v, true); break; case DO_MAX: if (v) set_large(v, !v->large); break; case DO_LEFT: snap(v, 1); break; case DO_RIGHT: snap(v, 2); break; case DO_DESKTOP: show_desktop(); break; case DO_FILES: spawn("vatra files"); break; case DO_SIDE: side_set(!d.side_open); break; case DO_POWER: power_menu(); break; case DO_OVERVIEW: overview_set(!overview); break;
	case DO_AREA: panel_open(false); sheet_close(); side_set(false); d.picking = true; toast("Draw a frame around what you want"); pointer(0); break;
	case DO_LAYOUT: set_layout(d.now, (d.how[d.now] + 1) % LAYOUTS); snprintf(t, 64, "Layout: %s", layout_names[d.how[d.now]]); toast(t); if (d.settings) draw_sheet(); break;
	case DO_NEXT: case DO_PREV: if ((n = beside(v, what == DO_NEXT ? 1 : -1))) focus(n); break; case DO_SWAP_NEXT: case DO_SWAP_PREV: swap(v, beside(v, what == DO_SWAP_NEXT ? 1 : -1)); break;
	case DO_WIDER: d.ratio[d.now] = fmin(.85, d.ratio[d.now] + .05); arrange(d.now); break; case DO_NARROWER: d.ratio[d.now] = fmax(.15, d.ratio[d.now] - .05); arrange(d.now); break;
	case DO_NEXT_SPACE: go_space((d.now + 1) % o.spaces); break; case DO_PREV_SPACE: go_space((d.now + o.spaces - 1) % o.spaces); break; case DO_KEYBOARD: next_group(); break;
	case DO_SIGNS: spawn("vatra signs"); break; case DO_NOTES: spawn("vatra notes"); break; case DO_MONITOR: spawn("vatra monitor"); break; case DO_DAYS: spawn("vatra days"); break; case DO_BOARD: if (v && !board_on) board_show(v, v->x + v->w / 2.0, v->y + HEAD + px(10)); else board_hide(); break;
	case DO_ASK: spawn("vatra ask"); break; case DO_CLIPS: spawn("vatra clips"); break;
	case DO_PICTURE: spawn("mkdir -p ~/Pictures; f=~/Pictures/$(date +%Y-%m-%d-%H%M%S).png; sleep .1; grim \"$f\" && vatra notify 'Picture saved' \"$f\" \"mark=Draw on it|open=Open|folder=Show in Files\" \"$f\""); break; case DO_LOCK: lock_now(); break;
	case DO_LOUDER: d.osd = seconds(); sound("pactl set-sink-mute @DEFAULT_SINK@ 0; [ $(pactl get-sink-volume @DEFAULT_SINK@ | grep -o '[0-9]*%' | head -1 | tr -d %) -lt 100 ] && pactl set-sink-volume @DEFAULT_SINK@ +5%"); break; case DO_QUIETER: d.osd = seconds(); sound("pactl set-sink-volume @DEFAULT_SINK@ -5%"); break; case DO_MUTE: d.osd = seconds(); sound("pactl set-sink-mute @DEFAULT_SINK@ toggle"); break;
	}
}
static void panel_key(xkb_keysym_t k, const char *utf, uint32_t mods) {
	switch (k) {
	case XKB_KEY_Escape: if (d.query[0]) { d.query[0] = 0; search(); draw_panel(); } else panel_open(false); return; case XKB_KEY_Return: case XKB_KEY_KP_Enter: panel_run(); return;
	case XKB_KEY_Up: panel_move(-1); return; case XKB_KEY_Down: panel_move(1); return; case XKB_KEY_Left: case XKB_KEY_ISO_Left_Tab: case XKB_KEY_Right: case XKB_KEY_Tab: if (!d.query[0]) { d.cat = (d.cat + (k == XKB_KEY_Right || k == XKB_KEY_Tab ? 1 : cat_n - 1)) % cat_n; search(); draw_panel(); } else panel_move(k == XKB_KEY_Right || k == XKB_KEY_Tab ? 1 : -1); return; case XKB_KEY_BackSpace: backspace(d.query, mods & WLR_MODIFIER_CTRL); search(); draw_panel(); return; }
	if (utf[0] && !iscntrl((unsigned char)utf[0]) && strlen(d.query) + strlen(utf) < 90) { strcat(d.query, utf); search(); draw_panel(); }
}
static void size_trial(const char *);
static bool command(xkb_keysym_t raw, xkb_keysym_t sym, uint32_t mods) {
	mods &= WLR_MODIFIER_LOGO | WLR_MODIFIER_SHIFT | WLR_MODIFIER_CTRL | WLR_MODIFIER_ALT; raw = xkb_keysym_to_lower(raw); sym = xkb_keysym_to_lower(sym);
	if ((mods & WLR_MODIFIER_LOGO) && raw >= XKB_KEY_1 && raw <= XKB_KEY_9) { if (mods & WLR_MODIFIER_SHIFT) send_to(d.focus[d.now], raw - XKB_KEY_1); else go_space(raw - XKB_KEY_1); return true; }
	for (int i = 0; i < owns; i++) if (own[i].sym && own[i].mods == mods && (own[i].sym == raw || own[i].sym == sym)) { spawn(own[i].run); return true; }
	for (int i = 0; i < ACTIONS; i++) if (*keys[i].now && keys[i].mods == mods && (keys[i].sym == raw || keys[i].sym == sym)) { act(i); return true; }
	if (mods == WLR_MODIFIER_ALT && raw == XKB_KEY_F4) { act(DO_CLOSE); return true; }
	return (mods & WLR_MODIFIER_ALT) && raw == XKB_KEY_space ? (panel_open(!d.open), true) : false;
}
static void on_key(struct wl_listener *l, void *data) {
	struct keyboard *b = wl_container_of(l, b, key); struct wlr_keyboard_key_event *e = data; uint32_t code = e->keycode + 8, mods = wlr_keyboard_get_modifiers(b->kb); d.touched = seconds();
	xkb_keysym_t sym = xkb_state_key_get_one_sym(b->kb->xkb_state, code); const xkb_keysym_t *rw; int nraw = xkb_keymap_key_get_syms_by_level(b->kb->keymap, code, 0, 0, &rw); xkb_keysym_t raw = nraw ? rw[0] : sym;
	bool super = sym == XKB_KEY_Super_L || sym == XKB_KEY_Super_R, down = e->state == WL_KEYBOARD_KEY_STATE_PRESSED, done = false; char u[16] = "";
	if (down && sym >= XKB_KEY_XF86Switch_VT_1 && sym <= XKB_KEY_XF86Switch_VT_12) { if (d.session) wlr_session_change_vt(d.session, sym - XKB_KEY_XF86Switch_VT_1 + 1); return; }
	if (sym == XKB_KEY_XF86PowerOff) { // the button on the case, or Shut Down in VirtualBox: ask once, a second press means it
		if (!down || o.power == 3) return; if (o.power == 2 && !d.locked) { lock_now(); return; } if (o.power == 1 || d.locked || (ask_.on && ask_.go == power_go)) { spawn("orb off"); return; }
		if (ask_.on) ask_end(0); switch_end(false); panel_open(false); menu_hide(); power_menu(); redraw(); return;
	}
	if (d.locked) { if (down && !super) { xkb_state_key_get_utf8(b->kb->xkb_state, code, u, sizeof u); lock_key(sym, u, mods); redraw(); } return; }
	if (switching) { if (!down && (sym == XKB_KEY_Alt_L || sym == XKB_KEY_Alt_R || sym == XKB_KEY_Meta_L)) switch_end(true); else if (down && sym == XKB_KEY_Escape) switch_end(false); else if (down && (sym == XKB_KEY_Right || sym == XKB_KEY_Tab)) switch_step(1); else if (down && (sym == XKB_KEY_Left || sym == XKB_KEY_ISO_Left_Tab)) switch_step(-1); redraw(); if (down) return; }
	else if (down && (mods & WLR_MODIFIER_ALT) && !(mods & WLR_MODIFIER_LOGO) && (sym == XKB_KEY_Tab || sym == XKB_KEY_ISO_Left_Tab)) { d.lonely = false; panel_open(false); menu_hide(); switch_step(sym == XKB_KEY_Tab ? 1 : -1); return; }
	if (down && ask_.on) { if (sym == XKB_KEY_Escape) ask_end(0); else if (sym == XKB_KEY_Return || sym == XKB_KEY_KP_Enter) ask_end(ask_.pick); else if (sym == XKB_KEY_Left || sym == XKB_KEY_Right || sym == XKB_KEY_Tab) { ask_.pick = (ask_.pick + (sym == XKB_KEY_Left ? ask_.n - 1 : 1)) % ask_.n; ask_draw(); } return; }
	if (down && board_on) { board_hide(); if (sym == XKB_KEY_Escape) return; } if (down && !super) pv_hide();
	if (down && menu_on && !super) { if (sym == XKB_KEY_Up || sym == XKB_KEY_Down) { for (int i = 0; i < menu_n; i++) { menu_pick = (menu_pick + (sym == XKB_KEY_Down ? 1 : menu_n - 1) + (menu_pick < 0 && sym == XKB_KEY_Up)) % menu_n; if (!menu[menu_pick].off) break; } menu_draw(); } else if (sym == XKB_KEY_Return || sym == XKB_KEY_space) menu_do(menu_pick); else menu_hide(); return; }
	if (down && d.picking && sym == XKB_KEY_Escape) { d.picking = false; toast("No picture taken"); pointer(0); return; }
	if (down && overview && !super && !(mods & WLR_MODIFIER_LOGO)) { if (sym == XKB_KEY_Escape) overview_set(false); else if (sym >= XKB_KEY_1 && sym <= XKB_KEY_9) { overview_set(false); go_space(sym - XKB_KEY_1); } else if (sym == XKB_KEY_Return) overview_set(false); else if (sym == XKB_KEY_Right || sym == XKB_KEY_Down || sym == XKB_KEY_Left || sym == XKB_KEY_Up) { go_space((d.now + (sym == XKB_KEY_Right || sym == XKB_KEY_Down ? 1 : o.spaces - 1)) % o.spaces); overview_draw(); } return; }
	if (down && d.side_open && sym == XKB_KEY_Escape) { side_set(false); return; }
	if (down) {
		d.lonely = super; if (d.settings && catching >= 0) { sheet_key(sym, raw, mods); done = true; }
		else if (!super && !(o.cmdkeys && raw < 128 && strchr("acvxzs", (int)raw) && !(mods & (WLR_MODIFIER_CTRL | WLR_MODIFIER_ALT | (raw == 'z' ? 0 : WLR_MODIFIER_SHIFT))) && (mods & WLR_MODIFIER_LOGO)) && command(raw, sym, mods)) done = true;
		else if (d.open && !super) { xkb_state_key_get_utf8(b->kb->xkb_state, code, u, sizeof u); panel_key(sym, u, mods); done = true; }
		else if (d.settings && !super) done = sheet_key(sym, raw, mods);
	} else if (super && d.lonely) { d.lonely = false; if (d.settings) sheet_close(); else if (overview) overview_set(false); else panel_open(!d.open); }
	redraw(); if (done || ((d.open || d.settings) && !super)) return;
	if (o.cmdkeys && down && (mods & WLR_MODIFIER_LOGO) && !(mods & (WLR_MODIFIER_CTRL | WLR_MODIFIER_ALT)) && !super && raw < 128 && strchr("acvxzystfnwrop0-=lbiu", (int)raw)) { bool t = in_terminal(); if (t && raw != 'c' && raw != 'v' && raw != 'f' && raw != 'n') return; send_keys(WLR_MODIFIER_CTRL | (mods & WLR_MODIFIER_SHIFT) | (t && raw != 'v' ? WLR_MODIFIER_SHIFT : 0), e->keycode); d.ate = code; return; } if (!down && d.ate == code) { d.ate = 0; return; }
	wlr_seat_set_keyboard(d.seat, b->kb); wlr_seat_keyboard_notify_key(d.seat, e->time_msec, e->keycode, e->state);
}
static void on_mods(struct wl_listener *l, void *data) { struct keyboard *b = wl_container_of(l, b, mods); wlr_seat_set_keyboard(d.seat, b->kb); if (!d.locked) wlr_seat_keyboard_notify_modifiers(d.seat, &b->kb->modifiers); }
static void on_kb_gone(struct wl_listener *l, void *data) { struct keyboard *b = wl_container_of(l, b, destroy); wl_list_remove(&b->mods.link); wl_list_remove(&b->key.link); wl_list_remove(&b->destroy.link); wl_list_remove(&b->link); free(b); }
static void set_keyboard(struct wlr_keyboard *k) {
	const char *first = *o.keyboard ? o.keyboard : getenv("XKB_DEFAULT_LAYOUT"); char both[60]; snprintf(both, sizeof both, "%s%s%s", first && *first ? first : "us", *o.keyboard2 ? "," : "", o.keyboard2); static const char *const caps[] = {NULL, "ctrl:nocaps", "caps:escape", "caps:none"}; struct xkb_rule_names n = {.layout = both, .options = caps[o.caps]};
	struct xkb_context *x = xkb_context_new(XKB_CONTEXT_NO_FLAGS); struct xkb_keymap *m = xkb_keymap_new_from_names(x, &n, XKB_KEYMAP_COMPILE_NO_FLAGS); if (!m) m = xkb_keymap_new_from_names(x, NULL, XKB_KEYMAP_COMPILE_NO_FLAGS); if (m) { wlr_keyboard_set_keymap(k, m); xkb_keymap_unref(m); } xkb_context_unref(x);
}
static void set_mouse(struct wlr_input_device *v) {
	if (!wlr_input_device_is_libinput(v)) return; struct libinput_device *h = wlr_libinput_get_device_handle(v); if (libinput_device_config_accel_is_available(h)) libinput_device_config_accel_set_speed(h, o.speed / 10.0); if (libinput_device_config_scroll_has_natural_scroll(h)) libinput_device_config_scroll_set_natural_scroll_enabled(h, o.natural);
	if (libinput_device_config_left_handed_is_available(h)) libinput_device_config_left_handed_set(h, o.left);
	if (libinput_device_config_tap_get_finger_count(h)) libinput_device_config_tap_set_enabled(h, o.tap ? LIBINPUT_CONFIG_TAP_ENABLED : LIBINPUT_CONFIG_TAP_DISABLED);
}
static void on_mouse_gone(struct wl_listener *l, void *data) { struct mouse *m = wl_container_of(l, m, destroy); wl_list_remove(&m->destroy.link); wl_list_remove(&m->link); free(m); }
static void on_input(struct wl_listener *l, void *data) {
	struct wlr_input_device *dev = data;
	if (dev->type == WLR_INPUT_DEVICE_KEYBOARD) {
		struct keyboard *b = calloc(1, sizeof *b); b->kb = wlr_keyboard_from_input_device(dev); set_keyboard(b->kb); wlr_keyboard_set_repeat_info(b->kb, o.repeat, o.delay);
		ON(&b->kb->events.modifiers, b->mods, on_mods); ON(&b->kb->events.key, b->key, on_key); ON(&dev->events.destroy, b->destroy, on_kb_gone); if (o.numlock) { xkb_mod_index_t nl = xkb_keymap_mod_get_index(b->kb->keymap, XKB_MOD_NAME_NUM); if (nl != XKB_MOD_INVALID) wlr_keyboard_notify_modifiers(b->kb, 0, 0, 1u << nl, 0); } wlr_seat_set_keyboard(d.seat, b->kb); wl_list_insert(&d.keyboards, &b->link);
	} else if (dev->type == WLR_INPUT_DEVICE_POINTER) { struct mouse *m = calloc(1, sizeof *m); m->dev = dev; set_mouse(dev); ON(&dev->events.destroy, m->destroy, on_mouse_gone); wl_list_insert(&d.mice, &m->link); wlr_cursor_attach_input_device(d.cursor, dev); }
	wlr_seat_set_capabilities(d.seat, WL_SEAT_CAPABILITY_POINTER | (wl_list_empty(&d.keyboards) ? 0 : WL_SEAT_CAPABILITY_KEYBOARD));
}

/* ---------- screen ---------- */
static bool glide(double *v, double to, double k) { *v += (to - *v) * k; if (fabs(to - *v) < .6 || !o.motion) *v = to; return *v != to; }
static void animate(void) {
	double t = seconds(), dt = fmin(.05, t - d.last), k = 1 - exp(-dt * (o.motion == 1 ? 9 : 17)); d.last = t; if (d.toast_until && t > d.toast_until) { d.toast_until = 0; wlr_scene_node_set_enabled(&d.toast->node, false); } if (!d.moving) return;
	bool more = false; struct window *v;
	wl_list_for_each(v, &d.windows, link) if (v->mapped) { if (v->space != d.now) { v->cx = v->x; v->cy = v->y; } else if (d.hold == HOLD_MOVE && v == d.held && !floats(v)) {} else { more |= glide(&v->cx, v->x, k); more |= glide(&v->cy, v->y, k); } wlr_scene_node_set_position(&v->tree->node, lround(v->cx), lround(v->cy)); }
	for (int i = 0; i < SPACES; i++) wlr_scene_node_set_enabled(&d.space[i]->node, i == d.now);
	double q = 1 - exp(-dt * (o.motion == 1 ? 12 : 22)), sw = px(sheet_w()); more |= glide(&d.shown, d.open ? PANEL : 0, q); { int x, y; panel_at(&x, &y); wlr_scene_node_set_position(&d.panel->node, x, y); if (o.launch && !d.open) { d.shown = 0; more |= false; } } if (!d.open && d.shown == 0) wlr_scene_node_set_enabled(&d.panel->node, false);
	if (o.style == S_DOCK_) { more |= glide(&d.dock_shown, o.hide && !d.dock_up ? 0 : 1000, q); dock_put(); }
	more |= glide(&d.sheet_shown, d.settings ? sw : 0, q); wlr_scene_node_set_position(&d.sheet->node, lround(d.sheet_shown - sw), TOP); if (!d.settings && d.sheet_shown == 0) wlr_scene_node_set_enabled(&d.sheet->node, false); double sp = px(LSIDEP); more |= glide(&d.side_shown, d.side_open ? sp : 0, q); wlr_scene_node_set_position(&d.side->node, d.w - lround(d.side_shown), TOP); if (!d.side_open && d.side_shown == 0) wlr_scene_node_set_enabled(&d.side->node, false); d.moving = more;
}
static void on_frame(struct wl_listener *l, void *data) {
	struct output *q = wl_container_of(l, q, frame); struct wlr_scene_output *so = wlr_scene_get_scene_output(d.scene, q->out); animate(); wlr_scene_output_commit(so, NULL);
	struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); wlr_scene_output_send_frame_done(so, &t); if (d.moving) wlr_output_schedule_frame(q->out);
}
static void inside_again(void) { // windows with their own place stay where a hand can reach them
	struct window *v; wl_list_for_each(v, &d.windows, link) if (v->f.width) { if (v->f.width > d.w) v->f.width = d.w; if (v->f.height > d.h - BAR) v->f.height = d.h - BAR; v->f.x = fmin(v->f.x, d.w - v->f.width); v->f.y = fmin(v->f.y, d.h - (BLOW ? BAR : 0) - v->f.height); if (v->f.x < 0) v->f.x = 0; if (v->f.y < TOP) v->f.y = TOP; }
}
static void everything(void) { // draw all of it again
	struct window *v; wl_list_for_each(v, &d.windows, link) keep_going(v); draw_wall(); for (int i = 0; i < SPACES; i++) arrange(i); wl_list_for_each(v, &d.windows, link) if (v->mapped) draw_head(v); if (d.open) draw_panel(); if (d.settings) { int H = (int)((d.h - BAR) / K); if (scroll > tall - H) scroll = (int)fmax(0, tall - H); draw_sheet(); } if (d.side_open) side_draw(); if (overview) overview_draw(); if (menu_on) menu_hide(); if (ask_.on) ask_draw(); if (switching) switch_end(false); notes_draw(); draw_lock(); d.moving = true; redraw();
}
static void build(void); static void draw_sheet(void); static void sheet_scroll(double); static void toast(const char *);
static void apply(bool all);
static void resize(void) {
	if (wl_list_empty(&d.outputs)) return; struct output *q = wl_container_of(d.outputs.prev, q, link); int w, h; wlr_output_effective_resolution(q->out, &w, &h); if (w == d.w && h == d.h) return; d.w = w; d.h = h; if (d.cursors) apply(false); inside_again(); everything();
}
static void on_state(struct wl_listener *l, void *data) { struct output *q = wl_container_of(l, q, state); const struct wlr_output_event_request_state *e = data; wlr_output_commit_state(q->out, e->state); resize(); }
static void on_out_gone(struct wl_listener *l, void *data) { struct output *q = wl_container_of(l, q, destroy); wl_list_remove(&q->frame.link); wl_list_remove(&q->state.link); wl_list_remove(&q->destroy.link); wl_list_remove(&q->link); free(q); }
// The library rounds the width of an own size to 8, and the picture of any other window would lean. So the exact mode is written here
static struct wlr_output_mode *exact(struct wlr_output *w, int ww, int hh) {
	if (!wlr_output_is_drm(w)) return NULL; static drmModeModeInfo made[64]; static struct wlr_output_mode *is[64]; static int n; for (int i = 0; i < n; i++) if (made[i].hdisplay == ww && made[i].vdisplay == hh) return is[i];
	drmModeModeInfo m = {.hdisplay = ww, .hsync_start = ww + 48, .hsync_end = ww + 80, .htotal = ww + 160, .vdisplay = hh, .vsync_start = hh + 3, .vsync_end = hh + 9, .vtotal = hh + 32, .vrefresh = 60, .flags = DRM_MODE_FLAG_PHSYNC | DRM_MODE_FLAG_NVSYNC, .type = DRM_MODE_TYPE_USERDEF};
	m.clock = (uint32_t)((uint64_t)m.htotal * m.vtotal * 60 / 1000); snprintf(m.name, sizeof m.name, "%dx%d", ww, hh); struct wlr_output_mode *q = wlr_drm_connector_add_mode(w, &m); if (q && n < 64) { made[n] = m; is[n++] = q; } return q;
}
static bool try_size(struct wlr_output *w, int ww, int hh, bool real) { // one of the sizes the screen reports, or, where the driver agrees, any other
	struct wlr_output_state t; wlr_output_state_init(&t); wlr_output_state_set_enabled(&t, true); struct wlr_output_mode *q, *m = NULL; wl_list_for_each(q, &w->modes, link) if (q->width == ww && q->height == hh && (!m || q->refresh > m->refresh)) m = q;
	if (!m && (ww & 7)) m = exact(w, ww, hh);
	if (m) wlr_output_state_set_mode(&t, m); else wlr_output_state_set_custom_mode(&t, ww, hh, 60000); bool ok = wlr_output_test_state(w, &t); if (ok && real) ok = wlr_output_commit_state(w, &t); wlr_output_state_finish(&t); return ok;
}
static bool set_mode(struct wlr_output *w) {
	int ww = 0, hh = 0; const char *want = *o.screen ? o.screen : getenv("ORBIT_SIZE"); if (want && sscanf(want, "%dx%d", &ww, &hh) == 2 && try_size(w, ww, hh, true)) return true; if (!*o.screen && d.fit_w && try_size(w, d.fit_w, d.fit_h, true)) return true;
	struct wlr_output_state t; wlr_output_state_init(&t); wlr_output_state_set_enabled(&t, true); struct wlr_output_mode *m = wlr_output_preferred_mode(w); if (m) wlr_output_state_set_mode(&t, m); wlr_output_commit_state(w, &t); wlr_output_state_finish(&t); return !*o.screen;
}
static void size_answer(int i) { if (i == 1) { keep(o.screen); toast("The new size stays"); } else { snprintf(o.screen, 24, "%s", d.before_trial); struct output *q; wl_list_for_each(q, &d.outputs, link) set_mode(q->out); resize(); } if (d.settings) { build(); draw_sheet(); } }
// A new size is on trial. Without an answer the old one comes back, so a black screen heals itself
static void size_trial(const char *want) {
	if (!strcmp(want, o.screen) || wl_list_empty(&d.outputs)) return; struct output *q = wl_container_of(d.outputs.prev, q, link); snprintf(d.before_trial, 24, "%s", o.screen); snprintf(o.screen, 24, "%s", want);
	if (!set_mode(q->out)) { snprintf(o.screen, 24, "%s", d.before_trial); set_mode(q->out); resize(); toast("This screen does not accept that size"); return; } resize(); char t[80]; snprintf(t, 80, "The screen is %d x %d now.", d.w, d.h); ask_begin("Keep this size?", t, size_answer, 15); ask_add("", "Go back", false); ask_add("check", "Keep it", true); ask_.pick = 0; ask_draw();
}
static void on_output(struct wl_listener *l, void *data) {
	struct wlr_output *w = data; wlr_output_init_render(w, d.allocator, d.renderer); set_mode(w);
	struct output *q = calloc(1, sizeof *q); q->out = w; ON(&w->events.frame, q->frame, on_frame); ON(&w->events.request_state, q->state, on_state); ON(&w->events.destroy, q->destroy, on_out_gone); wl_list_insert(&d.outputs, &q->link);
	struct wlr_output_layout_output *lo = wlr_output_layout_add_auto(d.layout, w); wlr_scene_output_layout_add_output(d.scene_layout, lo, wlr_scene_output_create(d.scene, w)); resize();
}
static void warm_now(void) { // a thin amber light over the whole screen
	if (!d.glow || !d.w) return; time_t t = time(NULL); struct tm m; localtime_r(&t, &m); bool on = o.warm && (!o.warm_late || m.tm_hour >= 19 || m.tm_hour < 7); wlr_scene_node_set_enabled(&d.glow->node, on); if (!on) return; double a = o.warm / 100.0 * .38; float c[4] = {a * .95, a * .42, a * .04, a}; wlr_scene_rect_set_size(d.glow, d.w, d.h); wlr_scene_rect_set_color(d.glow, c);
}
static void clock_now(void) {
	warm_now();
	time_t t = time(NULL); struct tm m; localtime_r(&t, &m); char c[32], a[32] = ""; clock_text(c, 32, o.seconds); if (o.date) strftime(a, 32, "%a %e %b   ", &m); snprintf(d.clock, sizeof d.clock, "%s%s", a, c);
}
// The server for X11 programs is a package of its own. It starts when the first of them asks for it
static void x_start(void) {
	if (d.x || access("/usr/bin/Xwayland", X_OK)) return; if (!(d.x = wlr_xwayland_create(d.display, d.compositor, true))) return;
	ON(&d.x->events.new_surface, d.new_x, on_new_x); ON(&d.x->events.ready, d.x_ready, on_x_ready); setenv("DISPLAY", d.x->display_name, 1);
}
static int each_second(void *data) {
	static unsigned long long was, idle_was; static double measured; unsigned long long v[8] = {0}, all = 0; double t0 = seconds(); FILE *f;
	if (t0 - measured > 1.8) { measured = t0; if (!d.x) x_start();
		if ((f = fopen("/proc/stat", "r"))) { if (fscanf(f, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7) == 8) { for (int i = 0; i < 8; i++) all += v[i]; unsigned long long idle = v[3] + v[4]; if (all > was) d.cpu = 1 - (double)(idle - idle_was) / (all - was); was = all; idle_was = idle; } fclose(f); }
		if ((f = fopen("/proc/meminfo", "r"))) { double t = 1, a = 1; char l[128]; while (fgets(l, 128, f)) { sscanf(l, "MemTotal: %lf", &t); sscanf(l, "MemAvailable: %lf", &a); } d.mem = 1 - a / t; fclose(f); }
		d.net = false; if ((f = fopen("/proc/net/route", "r"))) { char l[256], n[32], to[32]; while (fgets(l, 256, f)) if (sscanf(l, "%31s %31s", n, to) == 2 && !strcmp(to, "00000000")) d.net = true; fclose(f); } }
	static int minute = -1; time_t t = time(NULL); struct tm m; localtime_r(&t, &m); clock_now(); static char shown[200]; char now[200]; snprintf(now, 200, "%s %d %d %d", d.clock, d.net, o.bar_cpu ? (int)(d.cpu * 100) : 0, o.bar_mem ? (int)(d.mem * 100) : 0); if (strcmp(now, shown)) { snprintf(shown, 200, "%s", now); draw_bar(); redraw(); } if (m.tm_min != minute) { minute = m.tm_min; due_now(); static bool q_was; if (q_was != is_quiet()) { q_was = !q_was; draw_bar(); } draw_empty(); draw_lock(); if (d.side_open) side_draw(); redraw(); }
	static bool asked; if (!asked && d.w) { static int n; if (++n == 3) { asked = true; sound(":"); side_ask(); } }
	struct window *q = d.focus[d.now]; if (o.lock > 0 && !d.locked && t0 - d.touched > o.lock * 60 && !(q && q->full)) lock_now();
	if (ask_.on && ask_.until > 0) { ask_.left = (int)ceil(ask_.until - t0); if (ask_.left <= 0) ask_end(0); else ask_draw(); }
	static bool popped; bool pop = false; for (int i = 0; i < notes_n; i++) pop |= notes[i].until > t0; if (pop || popped) notes_draw(); popped = pop; if (d.toast_until && t0 > d.toast_until) { d.moving = true; redraw(); }
	wl_event_source_timer_update(d.second, ask_.on || pop ? 500 : o.seconds || d.toast_until ? 1000 : 2000); return 0;
}

/* ---------- from outside ---------- */
static void gtk_theme(void) { // tells programs with GTK windows which theme it is, unless the person wrote that file
	static int was = -1; if (was == o.theme * 1000 + o.scale) return; was = o.theme * 1000 + o.scale; const char *h = getenv("HOME"); if (!h) return;
	for (int k = 3; k < 5; k++) { char dir[300], p[340]; snprintf(dir, sizeof dir, "%s/.config/gtk-%d.0", h, k); mkdir(dir, 0755); snprintf(p, sizeof p, "%s/settings.ini", dir); char *b = slurp(p); bool ours = !b || (!strncmp(b, "# from Orbit", 12) || !strncmp(b, "# from Vatra", 12)); free(b); if (!ours) continue; FILE *f = fopen(p, "w"); if (f) { fprintf(f, "# from Vatra OS Settings. Remove this line and the file is yours\n[Settings]\ngtk-application-prefer-dark-theme=%d\ngtk-font-name=%s 11\ngtk-decoration-layout=:minimize,maximize,close\ngtk-xft-dpi=%d\n", o.theme, o.font, 96 * 1024 * o.scale / 100); fclose(f); } }
}
static int fitting(void) { return o.size ? o.size : d.h >= 2000 ? 200 : d.h >= 1300 ? 150 : d.h >= 1180 ? 125 : 100; } // when nobody chose: about the same size for the eye on every screen
static void rescale(void) { int n = fitting(); if (n != o.scale || scale_file(0) != n) { o.scale = n; scale_file(n); } theme(); }
static void apply(bool all) {
	rescale(); static char kb[90], size_[24]; static int ks, sp, na, tp, lh; char now[90]; snprintf(now, sizeof now, "%s,%s,%d,%d,%d", o.keyboard, o.keyboard2, o.repeat, o.delay, o.caps); struct keyboard *b; struct mouse *m; struct window *v;
	if (all && strcmp(now, kb)) wl_list_for_each(b, &d.keyboards, link) { set_keyboard(b->kb); wlr_keyboard_set_repeat_info(b->kb, o.repeat, o.delay); d.group = 0; } snprintf(kb, sizeof kb, "%s", now);
	if (all && (sp != o.speed || na != o.natural || tp != o.tap || lh != o.left)) wl_list_for_each(m, &d.mice, link) set_mouse(m->dev); sp = o.speed; na = o.natural; tp = o.tap; lh = o.left;
	if (ks != o.scale * 1000 + o.cursor) { ks = o.scale * 1000 + o.cursor; struct wlr_xcursor_manager *old = d.cursors; const char *th = getenv("XCURSOR_THEME"); d.cursors = wlr_xcursor_manager_create(th ? th : "Adwaita", px(o.cursor)); if (d.cursor) wlr_cursor_set_xcursor(d.cursor, d.cursors, "default"); if (old) wlr_xcursor_manager_destroy(old); }
	{ float h[4] = {hot.r * .4, hot.g * .4, hot.b * .4, .4}; wlr_scene_rect_set_color(d.hint, h); } gtk_theme(); if (!all) { snprintf(size_, 24, "%s", o.screen); return; }
	if (strcmp(size_, o.screen)) { snprintf(size_, 24, "%s", o.screen); struct output *q; wl_list_for_each(q, &d.outputs, link) set_mode(q->out); resize(); }
	wl_list_for_each(v, &d.windows, link) if (v->space >= o.spaces) { v->space = o.spaces - 1; wlr_scene_node_reparent(&v->tree->node, d.space[v->space]); } if (d.now >= o.spaces) { d.now = o.spaces - 1; }
	clock_now(); everything();
}
static int on_settings(int fd, uint32_t mask, void *data) {
	char b[4096]; while (read(fd, b, sizeof b) > 0) {} char p[340]; snprintf(p, sizeof p, "%s/settings", settings_dir()); char *t = slurp(p); if (!t) return 0; if (d.text && !strcmp(t, d.text)) { free(t); return 0; } free(d.text); d.text = t; load_settings(); if (d.hold != HOLD_SLIDER) { if (d.settings) build(); apply(true); if (d.settings) draw_sheet(); } return 0;
}
static int out_fill;
static void list_windows(void) { // for scripts: one line each, into $XDG_RUNTIME_DIR/orbit-windows
	char p[300], q[310]; snprintf(p, 300, "%s/orbit-windows", getenv("XDG_RUNTIME_DIR")); snprintf(q, 310, "%s.new", p); FILE *f = fopen(q, "w"); if (!f) return; struct window *v; int n = 0;
	wl_list_for_each(v, &d.windows, link) if (v->mapped) fprintf(f, "%d\t%s\t%d\t%d\t%d\t%d\t%d\t%s%s%s%s%s%s\t%s\n", n++, app_id(v), v->space + 1, v->x, v->y, v->w, v->h, v->active ? "active " : "", v->small ? "small " : "", v->large ? "large " : "", v->full ? "full " : "", v->floating ? "floating " : "", v->xw ? "x11 " : "", title(v));
	fclose(f); rename(q, p);
}
static int on_say(int fd, uint32_t mask, void *data) {
	static char b[16384]; static size_t have; ssize_t n = read(fd, b + have, sizeof b - 1 - have); if (n <= 0) return 0; have += n; b[have] = 0; char *s = b, *e;
	while ((e = strchr(s, '\n'))) { *e = 0; char *l = s; s = e + 1; int w, h;
		if (!strncmp(l, "say ", 4)) toast(l + 4); else if (!strcmp(l, "sound off")) { d.mute = true; if (seconds() - d.osd < 2 && !d.side_open && !d.settings) toast("Sound off"); if (d.sound < 0) d.sound = 0; draw_bar(); if (d.side_open) side_draw(); if (d.settings && page == 6) { build(); draw_sheet(); } } else if (!strncmp(l, "sound ", 6)) { d.mute = false; d.sound = (int)fmin(100, atoi(l + 6)); if (seconds() - d.osd < 2 && !d.side_open && !d.settings) { char v[30]; snprintf(v, 30, "Sound %d", d.sound); toast(v); } draw_bar(); if (d.side_open && d.hold != HOLD_SIDE) side_draw(); if (d.settings && page == 6) { build(); draw_sheet(); } }
		else if (!strcmp(l, "lock")) lock_now(); else if (!strncmp(l, "settings", 8)) { sheet_open(l[8] ? atoi(l + 9) : -1); if (strstr(l, " end")) sheet_scroll(1e6); } else if (!strcmp(l, "power")) power_menu(); else if (sscanf(l, "layouts %d", &w) == 1) { for (int i = 0; i < SPACES; i++) if (w >= 0 && w < LAYOUTS) { d.how[i] = w; arrange(i); } } else if (!strcmp(l, "area")) act(DO_AREA); else if (!strcmp(l, "days")) { days_load(); draw_empty(); if (d.side_open) side_draw(); } else if (!strcmp(l, "paste")) wait_for(WAIT_PASTE, 260); else if (!strcmp(l, "restyle")) { load_settings(); free(d.text); d.text = NULL; apply(true); style_took(); } else if (!strncmp(l, "act ", 4)) { for (int i = 0; i < ACTIONS; i++) if (!strcmp(keys[i].key, l + 4)) act(i); } else if (!strcmp(l, "windows")) list_windows(); else if (!strcmp(l, "apps")) { if (!d.open) { load_entries(); free(d.archive); d.archive = NULL; draw_bar(); } }
		else if (sscanf(l, "fit %d %d", &w, &h) == 2) { if (w >= 640 && h >= 480 && w <= 8192 && h <= 8192) { d.fit_w = w; d.fit_h = h; struct output *q; if (!*o.screen) { wl_list_for_each(q, &d.outputs, link) set_mode(q->out); resize(); } } }
		else if (!strncmp(l, "net ", 4)) { snprintf(net_text, 120, "%s", l + 4); if (d.side_open) side_draw(); } else if (!strcmp(l, "out end")) { out_fill = 0; if (d.side_open) side_draw(); if (d.settings && page == 6) { build(); draw_sheet(); } }
		else if (!strncmp(l, "out ", 4)) { char *p = l + 4, *a = strsep(&p, "\t"), *nm = strsep(&p, "\t"); if (nm && p) { if (!out_fill) out_n = 0; out_fill = 1; if (out_n < 8) { snprintf(outs[out_n][0], 120, "%s", nm); snprintf(outs[out_n++][1], 120, "%s", p); } if (atoi(a)) snprintf(out_name, 120, "%s", p); } }
		else if (!strncmp(l, "note ", 5)) note_add(l + 5); else if (!strncmp(l, "unnote ", 7)) { unsigned id = strtoul(l + 7, NULL, 10); for (int i = 0; i < notes_n; i++) if (notes[i].id == id) { note_drop(i, false); break; } notes_draw(); if (d.side_open) side_draw(); draw_bar(); } }
	have -= s - b; memmove(b, s, have); if (have >= sizeof b - 1) have = 0; redraw(); return 0;
}
static void at_start(void) { char p[340]; snprintf(p, sizeof p, "%s/start", settings_dir()); if (!access(p, X_OK)) return; // a script of its own runs as a whole
	 char *b = slurp(p), *s = b, *l; while (s && (l = strsep(&s, "\n"))) if (*l && *l != '#') spawn(l); free(b); }
static int on_quit(int sig, void *data) { wl_display_terminate(d.display); return 0; }
// Only the check of the password is ours to wait for. The server for X11 programs is waited for by the library
static int on_child(int sig, void *data) { int st; if (d.check && waitpid(d.check, &st, WNOHANG) == d.check) { d.check = 0; if (WIFEXITED(st) && WEXITSTATUS(st) == 0) unlock(); else { d.wrong = true; draw_lock(); redraw(); } } return 0; }

// A program in a box has its own set of users. It may have a window, but not look at the screen, read what was copied or type for others
static bool may_see(const struct wl_client *cl, const struct wl_global *g, void *data) {
	const char *n = wl_global_get_interface(g)->name; static const char *const no[] = {"zwlr_screencopy_manager_v1", "zwlr_data_control_manager_v1", "ext_data_control_manager_v1", "zwlr_export_dmabuf_manager_v1", "zwlr_layer_shell_v1", "zwp_virtual_keyboard_manager_v1", "zwlr_virtual_pointer_manager_v1", "zwlr_foreign_toplevel_manager_v1", "zwlr_output_manager_v1", "zwlr_gamma_control_manager_v1"};
	bool hit_ = false; for (size_t i = 0; i < sizeof no / sizeof *no; i++) hit_ |= !strcmp(n, no[i]); if (!hit_) return true; pid_t pid; wl_client_get_credentials((struct wl_client *)cl, &pid, NULL, NULL); if (pid == getpid()) return true;
	struct stat me, it; char p[60]; snprintf(p, 60, "/proc/%d/ns/user", (int)pid); if (stat("/proc/self/ns/user", &me)) return true; return !stat(p, &it) && it.st_ino == me.st_ino;
}
int main(int argc, char **argv) {
	// Before anything starts a thread, so that these reach the loop below and no other thread
	sigset_t mine; sigemptyset(&mine); sigaddset(&mine, SIGCHLD); sigaddset(&mine, SIGTERM); sigaddset(&mine, SIGINT); sigprocmask(SIG_BLOCK, &mine, NULL);
	wlr_log_init(WLR_ERROR, NULL); wl_list_init(&d.windows); wl_list_init(&d.keyboards); wl_list_init(&d.mice); wl_list_init(&d.outputs); d.sound = -1; d.touched = seconds();
	char p[340]; snprintf(p, sizeof p, "%s", settings_dir()); for (char *q = p + 1; *q; q++) if (*q == '/') { *q = 0; mkdir(p, 0755); *q = '/'; } mkdir(p, 0755); load_settings(); { char q[380]; snprintf(q, sizeof q, "%s/settings", p); d.text = slurp(q); }
	for (int i = 0; i < SPACES; i++) { d.ratio[i] = .56; d.how[i] = o.layout; }
	d.display = wl_display_create(); wl_display_set_global_filter(d.display, may_see, NULL); struct wl_event_loop *loop = wl_display_get_event_loop(d.display);
	if (!(d.backend = wlr_backend_autocreate(d.display, &d.session))) return fprintf(stderr, "no screen to work on\n"), 1; if (!(d.renderer = wlr_renderer_autocreate(d.backend))) return 1;
	wlr_renderer_init_wl_display(d.renderer, d.display); d.allocator = wlr_allocator_autocreate(d.backend, d.renderer); d.compositor = wlr_compositor_create(d.display, 5, d.renderer);
	wlr_subcompositor_create(d.display); wlr_data_device_manager_create(d.display); wlr_primary_selection_v1_device_manager_create(d.display); wlr_data_control_manager_v1_create(d.display); wlr_viewporter_create(d.display); wlr_screencopy_manager_v1_create(d.display);
	d.layout = wlr_output_layout_create(); wlr_xdg_output_manager_v1_create(d.display, d.layout); d.scene = wlr_scene_create(); d.scene_layout = wlr_scene_attach_output_layout(d.scene, d.layout);
	d.back = wlr_scene_tree_create(&d.scene->tree); d.stage = wlr_scene_tree_create(&d.scene->tree); d.loose = wlr_scene_tree_create(&d.scene->tree); d.ui = wlr_scene_tree_create(&d.scene->tree); d.over = wlr_scene_tree_create(&d.scene->tree);
	d.wall = wlr_scene_buffer_create(d.back, NULL); d.empty = wlr_scene_buffer_create(d.back, NULL); for (int i = 0; i < SPACES; i++) d.space[i] = wlr_scene_tree_create(d.stage);
	float none[4] = {0}; d.glow = wlr_scene_rect_create(&d.scene->tree, 1, 1, none); wlr_scene_node_set_enabled(&d.glow->node, false); d.hint = wlr_scene_rect_create(d.ui, 1, 1, none); d.panel = wlr_scene_buffer_create(d.ui, NULL); d.sheet = wlr_scene_buffer_create(d.ui, NULL); d.dock = wlr_scene_buffer_create(d.ui, NULL); d.bar = wlr_scene_buffer_create(d.ui, NULL); d.prev = wlr_scene_buffer_create(d.ui, NULL); d.dock->point_accepts_input = dock_takes; d.dock_shown = 1000; wlr_scene_node_lower_to_bottom(&d.dock->node); d.side = wlr_scene_buffer_create(d.ui, NULL); d.pops = wlr_scene_buffer_create(d.ui, NULL); d.over_ = wlr_scene_buffer_create(d.ui, NULL); d.swit = wlr_scene_buffer_create(d.ui, NULL); d.board = wlr_scene_buffer_create(d.ui, NULL); d.menu = wlr_scene_buffer_create(d.ui, NULL); d.ask = wlr_scene_buffer_create(d.ui, NULL); d.toast = wlr_scene_buffer_create(d.ui, NULL); d.lock = wlr_scene_buffer_create(d.over, NULL);
	struct wlr_scene_node *off[] = {&d.hint->node, &d.panel->node, &d.sheet->node, &d.toast->node, &d.lock->node, &d.side->node, &d.pops->node, &d.over_->node, &d.swit->node, &d.menu->node, &d.ask->node, &d.prev->node, &d.board->node, &d.dock->node}; for (int i = 0; i < 14; i++) wlr_scene_node_set_enabled(off[i], false);
	d.xdg = wlr_xdg_shell_create(d.display, 3); d.cursor = wlr_cursor_create(); wlr_cursor_attach_output_layout(d.cursor, d.layout); d.seat = wlr_seat_create(d.display, "seat0"); apply(false); clock_now();
	struct wlr_xdg_decoration_manager_v1 *deco = wlr_xdg_decoration_manager_v1_create(d.display); d.kde = wlr_server_decoration_manager_create(d.display); wlr_server_decoration_manager_set_default_mode(d.kde, WLR_SERVER_DECORATION_MANAGER_MODE_SERVER);
	ON(&d.backend->events.new_output, d.new_output, on_output); ON(&d.backend->events.new_input, d.new_input, on_input); ON(&d.xdg->events.new_surface, d.new_xdg, on_new_xdg); ON(&deco->events.new_toplevel_decoration, d.new_deco, on_deco); ON(&d.kde->events.new_decoration, d.new_kde, on_kde);
	ON(&d.cursor->events.motion, d.motion, on_motion); ON(&d.cursor->events.motion_absolute, d.motion_abs, on_motion_abs); ON(&d.cursor->events.button, d.button, on_button); ON(&d.cursor->events.axis, d.axis, on_axis); ON(&d.cursor->events.frame, d.cframe, on_cframe);
	ON(&d.seat->events.request_set_cursor, d.req_cursor, on_req_cursor); ON(&d.seat->events.request_set_selection, d.req_sel, on_req_sel); ON(&d.seat->events.request_set_primary_selection, d.req_psel, on_req_psel);
	const char *sock = wl_display_add_socket_auto(d.display); if (!sock) return 1;
	x_start();
	if (has_password()) d.locked = true; if (!wlr_backend_start(d.backend)) return 1; setenv("WAYLAND_DISPLAY", sock, 1); setenv("XDG_CURRENT_DESKTOP", "Vatra", 1);
	wait_ = wl_event_loop_add_timer(loop, on_wait, NULL); days_load(); d.second = wl_event_loop_add_timer(loop, each_second, NULL); each_second(NULL); wl_event_loop_add_signal(loop, SIGTERM, on_quit, NULL); wl_event_loop_add_signal(loop, SIGINT, on_quit, NULL); wl_event_loop_add_signal(loop, SIGCHLD, on_child, NULL);
	int watch = inotify_init1(IN_NONBLOCK | IN_CLOEXEC); if (watch >= 0 && inotify_add_watch(watch, settings_dir(), IN_CLOSE_WRITE | IN_MOVED_TO) >= 0) wl_event_loop_add_fd(loop, watch, WL_EVENT_READABLE, on_settings, NULL);
	const char *run = getenv("XDG_RUNTIME_DIR"); if (run) { snprintf(p, sizeof p, "%s/orbit-say", run); unlink(p); mkfifo(p, 0600); int f = open(p, O_RDWR | O_NONBLOCK | O_CLOEXEC); if (f >= 0) wl_event_loop_add_fd(loop, f, WL_EVENT_READABLE, on_say, NULL); snprintf(p, sizeof p, "%s/orbit-ready", run); FILE *q = fopen(p, "w"); if (q) fclose(q); } // tells the init that the desktop is there
	load_entries(); free(d.archive); d.archive = NULL; draw_bar(); spawn("vatra bus"); spawn("exec wl-paste --type text --watch /usr/lib/orbit/clip"); spawn("[ -f ~/.config/orbit/welcomed ] || exec vatra welcome"); spawn("[ -x ~/.config/orbit/start ] && exec ~/.config/orbit/start"); at_start(); for (int i = 1; i < argc; i++) spawn(argv[i]);
	wl_display_run(d.display); wl_display_destroy_clients(d.display); wl_display_destroy(d.display); return 0;
}
