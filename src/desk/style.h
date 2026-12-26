/* ---------- shadows under windows ---------- */
static struct wlr_buffer *shadow_img[8]; static double shadow_k;
#define SH 20
static bool takes_none(struct wlr_scene_buffer *b, double *sx, double *sy) { return false; }
static void shade_make(struct window *v) { for (int i = 0; i < 8; i++) { v->sh[i] = wlr_scene_buffer_create(v->tree, NULL); v->sh[i]->point_accepts_input = takes_none; wlr_scene_node_set_enabled(&v->sh[i]->node, false); } }
static struct wlr_buffer *shadow_piece(int w, int h, double cx, double cy, int way) { // way 0: round from a corner, 1: across, 2: along
	struct canvas *c = canvas_new(w, h); cairo_surface_t *s = c->img; unsigned char *p = cairo_image_surface_get_data(s); int st = cairo_image_surface_get_stride(s); double R = px(SH);
	for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { double dx = fabs(x + .5 - cx), dy = fabs(y + .5 - cy), q = way == 0 ? hypot(dx, dy) : way == 1 ? dy : dx; double f = fmax(0, 1 - q / R); uint32_t a = (uint32_t)(255 * .34 * f * f); ((uint32_t *)(p + y * st))[x] = a << 24; }
	cairo_surface_mark_dirty(s); return &c->base;
}
static void shadow_images(void) { if (shadow_k == K) return; shadow_k = K; int s = px(SH); for (int i = 0; i < 8; i++) if (shadow_img[i]) wlr_buffer_drop(shadow_img[i]);
	shadow_img[0] = shadow_piece(s, s, s, s, 0); shadow_img[1] = shadow_piece(s, s, 0, s, 0); shadow_img[2] = shadow_piece(s, s, s, 0, 0); shadow_img[3] = shadow_piece(s, s, 0, 0, 0); shadow_img[4] = shadow_piece(8, s, 0, s, 1); shadow_img[5] = shadow_piece(8, s, 0, 0, 1); shadow_img[6] = shadow_piece(s, 8, s, 0, 2); shadow_img[7] = shadow_piece(s, 8, 0, 0, 2); }
static void shade_place(struct window *v) {
	if (!v->sh[0]) return; bool on = o.shadow && !v->large && !v->full; if (on) shadow_images(); int s = px(SH), u = px(5), w = v->w, h = v->h; struct { int x, y, w, h; } at[8] = {{-s, u - s, s, s}, {w, u - s, s, s}, {-s, h, s, s + u}, {w, h, s, s + u}, {0, u - s, w, s}, {0, h, w, s + u}, {-s, u, s, h - u}, {w, u, s, h - u}};
	for (int i = 0; i < 8; i++) { bool ok = on && at[i].w > 0 && at[i].h > 0; if (ok) { if (v->sh[i]->buffer != shadow_img[i]) wlr_scene_buffer_set_buffer(v->sh[i], shadow_img[i]); wlr_scene_buffer_set_dest_size(v->sh[i], at[i].w, at[i].h); wlr_scene_node_set_position(&v->sh[i]->node, at[i].x, at[i].y); } wlr_scene_node_set_enabled(&v->sh[i]->node, ok); }
}

/* ---------- the dock ---------- */
static struct { double x, w; int what; } dk[30]; static int dks; static double dock_mx = -1, dock_wide; static int dock_say = -1;
#define DCANVAS (o.dock_size * 1.5 + 50)
static double dock_top(void) { return DCANVAS - o.dock_size - 20; } // where its plate begins in the picture
static int dock_hit(double x) { for (int i = 0; i < dks; i++) if (x >= dk[i].x && x < dk[i].x + dk[i].w) return dk[i].what; return -1; }
static bool dock_on(double x, double y) { return dks && x >= dk[0].x - 10 && x < dk[dks - 1].x + dk[dks - 1].w + 10 && (y >= dock_top() || (dock_mx >= 0 && y >= 30)); }
static bool dock_takes(struct wlr_scene_buffer *b, double *sx, double *sy) { return dock_on(*sx / K, *sy / K); }
static double dock_middle(int k) { for (int i = 0; i < dks; i++) if (dk[i].what == k) return (d.w / K - dock_wide) / 2 + dk[i].x + dk[i].w / 2; return 0; }
static bool dock_is_mark(double x) { return dock_hit(x) == 100; }
static void dock_put(void) { if (o.style != S_DOCK_) return; double f = d.dock_shown / 1000; bool on = d.bar->node.enabled && f > 0; wlr_scene_node_set_position(&d.dock->node, (d.w - px(dock_wide)) / 2, d.h - px(DCANVAS) + (int)lround((1 - f) * px(o.dock_size + 30))); wlr_scene_node_set_enabled(&d.dock->node, on); }
static void dock_draw(void) {
	if (o.style != S_DOCK_) return; find_tasks(); double S = o.dock_size, G = 10; int n = 0, what[30]; what[n++] = 100; for (int i = 0; i < tasks && n < 27; i++) what[n++] = i; what[n++] = 101; double sep = 14, all = n * (S + G) + 2 * sep; while (all > d.w / K - 40 && S > 20) { S -= 2; all = n * (S + G) + 2 * sep; }
	bool grow = o.grow && o.motion && dock_mx >= 0; double big[30], more = 0; dock_wide = fmin(d.w / K, all + S * 1.6 + 40); double x = (dock_wide - all) / 2, base = x; for (int i = 0; i < n; i++) { double c = base + (S + G) / 2; double q = fabs(dock_mx - c) / (S * 2.4); big[i] = grow && q < 1 ? S * .42 * (.5 + .5 * cos(q * M_PI)) : 0; more += big[i]; base += S + G + (i == 0 || i == n - 2 ? sep : 0); }
	double plate = S + 14, y1 = DCANVAS - 6, y0 = y1 - plate, X = (dock_wide - all - more) / 2; struct canvas *c = canvas_new(px(dock_wide), px(DCANVAS)); cairo_t *cr = pen(c); double R = o.round ? fmin(o.round + 6, plate / 2) : 0; for (int k = 0; k < 2; k++) { double q = k * .5; if (R) round_box(cr, X - 8 + q, y0 + q, all + more + 16 - 2 * q, plate - 2 * q, R); else cairo_rectangle(cr, X - 8 + q, y0 + q, all + more + 16 - 2 * q, plate - 2 * q); if (!k) { fill(cr, paper, o.solid / 100.0); cairo_fill(cr); } else { fill(cr, line, 1); cairo_set_line_width(cr, 1); cairo_stroke(cr); } }
	dks = 0; int now = dock_mx >= 0 ? -2 : -1; for (int i = 0; i < n; i++) {
		double z = S + big[i], w = z + G, ix = X + G / 2, iy = y1 - 11 - z; dk[dks].x = X; dk[dks].w = w; dk[dks++].what = what[i]; bool over = dock_mx >= X && dock_mx < X + w; if (over) now = i; const char *nm = "";
		if (what[i] == 100) { mark(cr, X + w / 2, iy + z / 2, z * .8, ink, false); nm = "Everything"; } else if (what[i] == 101) { sign(cr, "trash", X + w / 2, iy + z / 2, z * .62, soft, 2); nm = "Trash"; }
		else { struct task *t = &task[what[i]]; struct entry *e = entry_by(t->id); nm = e ? e->name : t->id; icon(cr, e ? e->icon : !strncmp(t->id, "vatra-", 6) ? t->id + 6 : t->id, nm, ix, iy, z); if (t->n) { double q = t->active ? 7 : 3; box(cr, X + w / 2 - q, y1 - 6.5, q * 2, 3, t->active ? hot : soft, 1); } }
		if (over && *nm && !pv.on) { double tw = width_of(nm, 14, 620) + 20, tx = fmax(2, fmin(dock_wide - tw - 2, X + w / 2 - tw / 2)); box(cr, tx, 2, tw, 25, ink, 1); text(cr, nm, tx + tw / 2, 14.5, 14, 620, 1, 0, paper, 1); }
		X += w; if (i == 0 || i == n - 2) { box(cr, X + sep / 2 - .5, y0 + 10, 1, plate - 20, line, 1); X += sep; } }
	dock_say = now; canvas_show(c, cr, d.dock); dock_put();
}
static void dock_mouse(double x) { if (fabs(x - dock_mx) < .5) return; int h = x >= 0 ? dock_hit(x) : -1; static int was = -9; bool same = h == was && (!o.grow || !o.motion) && x >= 0; dock_mx = x; was = h; if (!same) { dock_draw(); redraw(); } }
static void dock_near(double Y) { bool up = Y >= d.h - 2 || (d.dock_up && Y >= d.h - DOCKH - px(16)) || (d.dock_up && pv.on); if (up != d.dock_up) { d.dock_up = up; d.moving = true; redraw(); } }
static void dock_click(double sx, uint32_t button, double X) {
	int k = dock_hit(sx); double y = d.h - DOCKH; if (k == 100) { if (button == BTN_RIGHT) power_menu(); else if (d.settings) sheet_close(); else panel_open(!d.open); return; } if (k == 101) { if (button == BTN_RIGHT) { menu_begin(); menu_add("trash", "Open the trash", m_run, "vatra files \"$HOME/.local/share/Trash/files\"", 0); menu_add("settings", "Settings of the dock", m_sheet, NULL, 11); menu_show(X, y); } else spawn("vatra files \"$HOME/.local/share/Trash/files\""); return; }
	if (k < 0 || k >= tasks) { if (button == BTN_RIGHT) { menu_begin(); menu_add("settings", "Settings of the dock", m_sheet, NULL, 11); menu_show(X, y); } return; } char id[64]; snprintf(id, 64, "%s", task[k].id); if (button == BTN_RIGHT) app_menu(id, X - px(20), y); else if (button == BTN_MIDDLE) { struct entry *e = entry_by(id); if (e) launch(e); } else task_click(k);
}

/* ---------- the mouse rests on a program: its windows show themselves ---------- */
static void hover(int on, double sx, double sy) {
	int k = -1; if (on == ON_DOCK) { dock_mouse(sx); k = dock_hit(sx); } else if (dock_mx >= 0) dock_mouse(-1); if (on == ON_BAR) for (int i = 0; i < d.zones; i++) if (d.zone[i].what == BAR_TASK && sx >= d.zone[i].a && sx < d.zone[i].b) k = d.zone[i].i;
	if (k >= 0 && k < tasks && task[k].n && o.previews && !menu_on && !d.open) { if (pv.on) { wait_for(WAIT_NOT, 0); if (pv.task != k) { pv.task = k; pv_draw(); } } else if (wait_what != WAIT_PREV || pv.want != k) { pv.want = k; wait_for(WAIT_PREV, 480); } return; }
	if (on == ON_PREV) { if (wait_what == WAIT_HIDE) wait_for(WAIT_NOT, 0); return; } if (wait_what == WAIT_PREV) wait_for(WAIT_NOT, 0); if (pv.on && wait_what != WAIT_HIDE) wait_for(WAIT_HIDE, 260);
}

/* ---------- a whole style at once ---------- */
static void style_took(void) { for (int i = 0; i < SPACES; i++) d.how[i] = o.layout; struct wlr_box a = room(); struct window *v; wl_list_for_each(v, &d.windows, link) if (v->mapped) { if (v->f.width) { if (v->f.y < a.y) v->f.y = a.y; if (v->f.y + v->f.height > a.y + a.height) { v->f.y = (int)fmax(a.y, a.y + a.height - v->f.height); if (v->f.height > a.height) v->f.height = a.height; } } arrange(v->space); } }
static void style_set(int i) { if (i >= 0 && i < LOOKS && look_put(look_text[i])) { load_settings(); free(d.text); d.text = NULL; apply(true); style_took(); } }
