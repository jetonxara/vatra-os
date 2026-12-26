/* ---------- small pictures of windows, from what they show right now ---------- */
struct shot { cairo_t *cr; int gx, gy; };
static void shot_one(struct wlr_surface *s, int sx, int sy, void *data) {
	struct shot *q = data; if (!s->buffer || !s->buffer->source) return; void *p; uint32_t f; size_t st; struct wlr_buffer *b = s->buffer->source; if (!wlr_buffer_begin_data_ptr_access(b, WLR_BUFFER_DATA_PTR_ACCESS_READ, &p, &f, &st)) return;
	if ((f == DRM_FORMAT_XRGB8888 || f == DRM_FORMAT_ARGB8888) && b->width > 0 && b->height > 0 && s->current.width > 0) { cairo_surface_t *i = cairo_image_surface_create_for_data(p, f == DRM_FORMAT_ARGB8888 ? CAIRO_FORMAT_ARGB32 : CAIRO_FORMAT_RGB24, b->width, b->height, (int)st); cairo_save(q->cr); cairo_translate(q->cr, sx - q->gx, sy - q->gy); cairo_scale(q->cr, (double)s->current.width / b->width, (double)s->current.height / b->height); cairo_set_source_surface(q->cr, i, 0, 0); cairo_pattern_set_filter(cairo_get_source(q->cr), CAIRO_FILTER_GOOD); cairo_paint(q->cr); cairo_restore(q->cr); cairo_surface_destroy(i); }
	wlr_buffer_end_data_ptr_access(b);
}
static bool shot(cairo_t *cr, struct window *v, double x, double y, double w, double h) { // fills this place from the upper left, false when the window has nothing to show
	struct wlr_surface *s = surface(v); if (!s || !s->buffer || !s->buffer->source) return false; struct wlr_box g; size_of(v, &g); if (g.width < 8 || g.height < 8) return false; double z = fmin(w / g.width, h / g.height); struct shot q = {cr, g.x, g.y}; if (v->xw) q.gx = q.gy = 0;
	cairo_save(cr); cairo_rectangle(cr, x, y, w, h); cairo_clip(cr); cairo_translate(cr, x + (w - g.width * z) / 2, y + (h - g.height * z) / 2); cairo_scale(cr, z, z); cairo_rectangle(cr, 0, 0, g.width, g.height); cairo_clip(cr); wlr_surface_for_each_surface(s, shot_one, &q); cairo_restore(cr); return true;
}

/* ---------- things that wait a moment: previews over the bar, the board of places, a paste ---------- */
static struct wl_event_source *wait_; static int wait_what; enum { WAIT_NOT, WAIT_PREV, WAIT_HIDE, WAIT_BOARD, WAIT_PASTE };
static void wait_for(int what, int ms) { if (wait_what == WAIT_PASTE && what != WAIT_NOT) return; wait_what = what; if (wait_) wl_event_source_timer_update(wait_, what ? ms : 0); }
static struct { bool on; int task, want, n; struct window *w[6]; double x; } pv = {.task = -1, .want = -1};
#define PVW 230
#define PVH 184
static void pv_hide(void) { if (!pv.on) return; pv.on = false; pv.task = -1; wlr_scene_node_set_enabled(&d.prev->node, false); redraw(); }
static double dock_middle(int k);
static void pv_draw(void) {
	struct window *v; pv.n = 0; if (pv.task < 0 || pv.task >= tasks) { pv_hide(); return; } wl_list_for_each(v, &d.windows, link) if (v->mapped && !strcmp(app_key(v), task[pv.task].id) && pv.n < 6) pv.w[pv.n++] = v; if (!pv.n) { pv_hide(); return; }
	double a = 0; for (int i = 0; i < d.zones; i++) if (d.zone[i].what == BAR_TASK && d.zone[i].i == pv.task) a = (d.zone[i].a + d.zone[i].b) / 2; bool dk_ = o.style == S_DOCK_; if (dk_) a = dock_middle(pv.task); int W = pv.n * PVW + 12; struct canvas *c = canvas_new(px(W), px(PVH)); cairo_t *cr = pen(c); fill(cr, paper, 1); cairo_paint(cr); rim(cr, 0, 0, W, PVH, line, 1); box(cr, 0, BLOW || dk_ ? PVH - 4 : 0, W, 4, hot, 1);
	for (int i = 0; i < pv.n; i++) { double x = 6 + i * PVW, bx = x + 6, by = 42; v = pv.w[i]; text(cr, title(v), x + 10, 24, 14, 620, 0, PVW - 50, ink, 1); sign(cr, "close", x + PVW - 20, 24, 13, soft, 1.8); box(cr, bx, by, PVW - 12, PVH - by - 12, shade, 1); if (!shot(cr, v, bx, by, PVW - 12, PVH - by - 12)) window_icon(cr, v, bx + (PVW - 12) / 2 - 24, by + 40, 48); if (v->active && !v->small) rim(cr, bx - 1, by - 1, PVW - 10, PVH - by - 10, hot, 2); }
	canvas_show(c, cr, d.prev); int X = (int)fmax(4, fmin(d.w - px(W) - 4, a * K - px(W) / 2)); wlr_scene_node_set_position(&d.prev->node, X, dk_ ? d.h - DOCKH - px(PVH) - px(14) : BLOW ? d.h - BAR - px(PVH) - 2 : BAR + 2); wlr_scene_node_set_enabled(&d.prev->node, true); pv.on = true; redraw();
}
static void pv_click(double x, double y, uint32_t button) { int i = (int)((x - 6) / PVW); if (x < 6 || i >= pv.n) return; struct window *v = pv.w[i]; bool shut = (x - 6 - i * PVW > PVW - 36 && y < 40) || button == BTN_MIDDLE; pv_hide(); if (!alive(v)) return; if (shut) ask_close(v); else bring(v); }

/* ---------- the board: where should this window go? ---------- */
static const struct { double x, y, w, h; } board[][4] = {{{0, 0, .5, 1}, {.5, 0, .5, 1}}, {{0, 0, .66, 1}, {.66, 0, .34, 1}}, {{0, 0, .333, 1}, {.333, 0, .334, 1}, {.667, 0, .333, 1}}, {{0, 0, .5, 1}, {.5, 0, .5, .5}, {.5, .5, .5, .5}}, {{0, 0, .5, .5}, {.5, 0, .5, .5}, {0, .5, .5, .5}, {.5, .5, .5, .5}}, {{.15, .08, .7, .84}}};
static bool board_on; static int board_x, board_y, board_at = -1; static struct window *board_for;
#define BW 116
#define BH 74
#define BPAD 14
static void board_hide(void) { if (!board_on) return; board_on = false; board_at = -1; wlr_scene_node_set_enabled(&d.board->node, false); wlr_scene_node_set_enabled(&d.hint->node, false); redraw(); }
static struct wlr_box board_box(int i) { struct wlr_box a = room(); int g = o.gap; __typeof__(board[0][0]) z = board[i / 4][i % 4]; int x0 = a.x + (int)lround(z.x * (a.width + g)), y0 = a.y + (int)lround(z.y * (a.height + g)), x1 = a.x + (int)lround((z.x + z.w) * (a.width + g)) - g, y1 = a.y + (int)lround((z.y + z.h) * (a.height + g)) - g; return (struct wlr_box){x0, y0, x1 - x0, y1 - y0}; }
static void board_draw(void) {
	int W = 3 * (BW + BPAD) + BPAD, H = 2 * (BH + BPAD) + BPAD + 26; struct canvas *c = canvas_new(px(W), px(H)); cairo_t *cr = pen(c); fill(cr, paper, 1); cairo_paint(cr); rim(cr, 0, 0, W, H, line, 1); box(cr, 0, 0, W, 3, hot, 1);
	for (int b = 0; b < 6; b++) for (int k = 0; k < 4 && board[b][k].w > 0; k++) { double x = BPAD + b % 3 * (BW + BPAD) + board[b][k].x * BW, y = BPAD + b / 3 * (BH + BPAD) + board[b][k].y * BH, w = board[b][k].w * BW - 3, h = board[b][k].h * BH - 3; bool on = board_at == b * 4 + k; box(cr, x, y, w, h, on ? hot : line, 1); }
	text(cr, "Click a place for this window", W / 2.0, H - 19, 13.5, 540, 1, 0, soft, 1); canvas_show(c, cr, d.board); wlr_scene_node_set_position(&d.board->node, board_x, board_y); wlr_scene_node_set_enabled(&d.board->node, true); redraw();
}
static void board_show(struct window *v, double x, double y) { if (!v || !v->mapped || v->full) return; menu_hide(); pv_hide(); board_for = v; board_at = -1; int W = px(3 * (BW + BPAD) + BPAD), H = px(2 * (BH + BPAD) + BPAD + 26); board_x = (int)fmax(4, fmin(d.w - W - 4, x - W / 2)); board_y = (int)fmax(TOP + 2, fmin(d.h - H - 4, y)); board_on = true; board_draw(); }
static int board_hit(double x, double y) { for (int b = 0; b < 6; b++) for (int k = 0; k < 4 && board[b][k].w > 0; k++) { double X = BPAD + b % 3 * (BW + BPAD) + board[b][k].x * BW, Y = BPAD + b / 3 * (BH + BPAD) + board[b][k].y * BH; if (x >= X && x < X + board[b][k].w * BW && y >= Y && y < Y + board[b][k].h * BH) return b * 4 + k; } return -1; }
static void board_move(double x, double y) { int i = board_hit(x, y); if (i == board_at) return; board_at = i; board_draw(); wlr_scene_node_set_enabled(&d.hint->node, i >= 0); if (i >= 0) { struct wlr_box b = board_box(i); wlr_scene_node_set_position(&d.hint->node, b.x, b.y); wlr_scene_rect_set_size(d.hint, b.width, b.height); } redraw(); }
static void put_into(struct window *v, struct wlr_box b) { if (!v || v->full) return; if (v->large) set_large(v, false); if (!floats(v)) v->floating = true; if (!v->before.width) v->before = v->f.width ? v->f : (struct wlr_box){v->x, v->y, v->w, v->h}; v->f = b; v->sized = true; arrange(v->space); focus(v); }
static void board_click(double x, double y) { int i = board_hit(x, y); struct window *v = board_for; if (i < 0) return; board_hide(); if (alive(v)) put_into(v, board_box(i)); }

/* ---------- a key combination for the window in front, as if it was typed ---------- */
static void send_keys(uint32_t mods, uint32_t key) {
	struct wlr_keyboard *k = wlr_seat_get_keyboard(d.seat); if (!k || !d.seat->keyboard_state.focused_surface) return; struct wlr_keyboard_modifiers m = {.depressed = mods, .group = k->modifiers.group}; struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); uint32_t ms = (uint32_t)(t.tv_sec * 1000 + t.tv_nsec / 1000000);
	wlr_seat_keyboard_notify_modifiers(d.seat, &m); wlr_seat_keyboard_notify_key(d.seat, ms, key, WL_KEYBOARD_KEY_STATE_PRESSED); wlr_seat_keyboard_notify_key(d.seat, ms + 1, key, WL_KEYBOARD_KEY_STATE_RELEASED); wlr_seat_keyboard_notify_modifiers(d.seat, &k->modifiers);
}
static bool in_terminal(void) { struct window *v = d.focus[d.now]; return v && (!strcmp(app_id(v), "foot") || !strncmp(app_id(v), "foot", 4)); }
static int on_wait(void *data) { int w = wait_what; wait_what = WAIT_NOT; if (w == WAIT_PREV) { pv.task = pv.want; if (!menu_on && !d.side_open && !board_on) pv_draw(); } else if (w == WAIT_HIDE) pv_hide(); else if (w == WAIT_BOARD) { if (d.warm && d.warm_part == ON_MAX && !menu_on && !d.hold) board_show(d.warm, o.btn_left ? d.warm->x + px(70) : d.warm->x + d.warm->w - px(57), d.warm->y + px(LHEAD) + 2); } else if (w == WAIT_PASTE) send_keys(WLR_MODIFIER_CTRL, KEY_V); return 0; }

/* ---------- shortcuts people already know ---------- */
static const char *const like_names[] = {"Vatra", "Windows", "macOS"}; static int like_now;
static const char *const like_win[][2] = {{"left-half", "Super+Left"}, {"right-half", "Super+Right"}, {"maximize", "Super+Up"}, {"minimize", "Super+Down"}, {"next", "none"}, {"previous", "none"}, {"next-space", "Super+Ctrl+Right"}, {"previous-space", "Super+Ctrl+Left"}, {"settings", "Super+i"}, {"clips", "Super+v"}, {"float", "Super+t"}, {"area", "Super+Shift+s"}, {"find", "Super+s"}, {"panel", "Super+n"}, {"power", "Super+x"}, {"files", "Super+e"}, {"desktop", "Super+d"}, {"lock", "Super+l"}, {"notes", "Super+Shift+n"}, {"ask", "Super+c"}, {NULL, NULL}};
static const char *const like_mac[][2] = {{"find", "Super+space"}, {"close", "Super+w"}, {"minimize", "Super+m"}, {"maximize", "Super+Ctrl+m"}, {"full", "Super+Ctrl+f"}, {"area", "Super+Shift+4"}, {"picture", "Super+Shift+3"}, {"lock", "Super+Ctrl+q"}, {"overview", "Ctrl+Up"}, {"next-space", "Ctrl+Right"}, {"previous-space", "Ctrl+Left"}, {"signs", "Super+Ctrl+space"}, {"settings", "Super+comma"}, {"desktop", "Super+Shift+d"}, {"float", "Super+Shift+f"}, {"clips", "Super+Shift+v"}, {"files", "Super+Shift+h"}, {"panel", "Super+Shift+a"}, {"notes", "Super+Ctrl+n"}, {"keyboard", "Super+Shift+k"}, {"layout", "Super+Shift+g"}, {NULL, NULL}};
static const char *like_of(const char *const (*t)[2], const char *k) { for (int i = 0; t && t[i][0]; i++) if (!strcmp(t[i][0], k)) return t[i][1]; return NULL; }
static int like_which(void) { for (int w = 0; w < 3; w++) { const char *const (*t)[2] = w == 1 ? like_win : w == 2 ? like_mac : NULL; bool same = true; for (int i = 0; i < ACTIONS && same; i++) { const char *k = like_of(t, keys[i].key); same = !strcasecmp(keys[i].now, k ? k : keys[i].first); } if (same) return w; } return -1; }
static void like_set(int w) { // writes all lines of the shortcuts at once, own ones stay
	const char *const (*t)[2] = w == 1 ? like_win : w == 2 ? like_mac : NULL; char p[340], q[350]; snprintf(p, 340, "%s/settings", settings_dir()); snprintf(q, 350, "%s/.settings", settings_dir()); char *b = slurp(p), *s = b, *l; FILE *f = fopen(q, "w"); if (!f) { free(b); return; }
	while (s && (l = strsep(&s, "\n"))) { if (!s && !*l) break; if (strncmp(l, "key.", 4) && strncmp(l, "command-keys ", 13)) fprintf(f, "%s\n", l); } for (int i = 0; t && t[i][0]; i++) fprintf(f, "key.%s %s\n", t[i][0], t[i][1]); if (w == 2) fprintf(f, "command-keys 1\n"); fflush(f); fsync(fileno(f)); fclose(f); rename(q, p); free(b); load_settings();
}

/* ---------- the corners of the screen ---------- */
static const char *const corner_names[] = {"Nothing", "All workspaces", "Show the desktop", "Find and open", "Calendar and messages", "Lock", "Ask", "Notes"}, *const corner_codes[] = {"", "overview", "desktop", "find", "panel", "lock", "ask", "notes"};
static void corners(double X, double Y) {
	static int was = -1; int c = X <= 1 ? (Y <= 1 ? 0 : Y >= d.h - 2 ? 2 : -1) : X >= d.w - 2 ? (Y <= 1 ? 1 : Y >= d.h - 2 ? 3 : -1) : -1; if (c == was) return; was = c; if (c < 0 || !*o.corner[c] || d.hold || d.picking || ask_.on || menu_on) return; struct window *v = d.focus[d.now]; if (v && v->full) return;
	for (int i = 0; i < ACTIONS; i++) if (!strcmp(keys[i].key, o.corner[c])) { act(i); redraw(); }
}

/* ---------- what is due ---------- */
static time_t told_at; static void told_path(char *p) { snprintf(p, 340, "%s/.days-told", settings_dir()); }
static void due_one(const struct day *e, time_t at, bool late) {
	if (*e->text == '!') { spawn(e->text + 1); return; } char c[900], t[260], b[120], when[60]; int k = 0; for (const char *s = e->text; *s && k < 250; s++) if (*s == '\'') { memcpy(t + k, "'\\''", 4); k += 4; } else t[k++] = *s; t[k] = 0; struct tm m; localtime_r(&at, &m); time_t now = time(NULL); strftime(when, 60, now - at < 86400 ? "%H:%M" : "%A, %e %B, %H:%M", &m);
	if (e->h < 0) snprintf(b, 120, late && now - at > 86400 ? "This was on %s" : "Today", when); else snprintf(b, 120, late ? "This was at %s, while the computer was off" : "It is %s", when); snprintf(c, 900, "vatra notify '%s' '%s' 'days=Calendar'; %s", t, b, late ? "" : "for i in 1 2; do paplay /usr/share/orbit/tone.wav; sleep .3; done"); spawn(c);
}
static void due_now(void) {
	char p[340]; told_path(p); time_t now = time(NULL); if (!told_at) { char *b = slurp(p); told_at = b ? atol(b) : now; free(b); if (told_at > now) told_at = now; } days_load(); if (now <= told_at) { if (told_at - now > 90) told_at = now; return; } time_t from = told_at; told_at = now; if (dys_n || !access(p, F_OK)) { FILE *f = fopen(p, "w"); if (f) { fprintf(f, "%ld\n", (long)now); fclose(f); } } days_due(from, now, due_one);
}
static int day_list(time_t t, struct day **at, int max) { struct tm m; localtime_r(&t, &m); int n = 0; for (int i = 0; i < dys_n; i++) if (*dys[i].text != '!' && day_hits(&dys[i], m.tm_year + 1900, m.tm_mon + 1, m.tm_mday) && n < max) { int k = n++; while (k > 0 && at[k - 1]->h * 60 + at[k - 1]->min > dys[i].h * 60 + dys[i].min) { at[k] = at[k - 1]; k--; } at[k] = &dys[i]; } return n; }
