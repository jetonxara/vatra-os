// Colours, words and shapes, the same for the desktop and for its programs
// Sizes for the drawings. K is the interface size the person chose
static double K = 1;
#define px(v) ((int)lround((v) * K))
#ifndef COLORS_KNOWN
typedef struct { double r, g, b; } color; static color paper, ink, soft, line, hot, shade, over_hot;
#endif
static const color white = {1, 1, 1};
static color hex(const char *t) { unsigned v = strtoul(*t == '#' ? t + 1 : t, NULL, 16); return (color){(v >> 16 & 255) / 255.0, (v >> 8 & 255) / 255.0, (v & 255) / 255.0}; }
static double light(color c) { return .2126 * pow(c.r, 2.2) + .7152 * pow(c.g, 2.2) + .0722 * pow(c.b, 2.2); }
static void theme(void) {
	if (o.scale != 100) { char b[16]; snprintf(b, 16, "%.2f", o.scale / 100.0); setenv("GDK_DPI_SCALE", b, 1); setenv("QT_SCALE_FACTOR", b, 1); } else { unsetenv("GDK_DPI_SCALE"); unsetenv("QT_SCALE_FACTOR"); } // programs of others take it from here when they start
	{ char b[16]; snprintf(b, 16, "%d", o.cursor * o.scale / 100); setenv("XCURSOR_SIZE", b, 1); }
	bool dark = o.theme == 1; K = o.scale / 100.0; hot = hex(o.accent);
	// Four tones for each theme: how warm, how cool or how plain the surfaces are. In this order: paper, ink, soft, line, shade
	static const char *const tones[2][4][5] = {{{"f4f3f1", "1d2226", "5d656a", "dad7d2", "e7e5e1"}, {"f6efe2", "2a231b", "6e6152", "ddd2bf", "ebe1cf"}, {"eef2f5", "17222b", "546470", "cfd8de", "e0e7ec"}, {"ffffff", "111111", "595959", "dcdcdc", "eeeeee"}}, {{"20262a", "f1efec", "a3aaae", "363e43", "161a1d"}, {"2a241e", "f5ecdf", "b5a793", "433a30", "1e1914"}, {"1b2530", "e8eff5", "96a7b5", "2e3d4c", "121a22"}, {"0c0c0c", "f2f2f2", "a0a0a0", "2b2b2b", "000000"}}};
	const char *const *q = tones[dark][o.tone & 3]; paper = hex(q[0]); ink = hex(q[1]); soft = hex(q[2]); line = hex(q[3]); shade = hex(q[4]);
	over_hot = light(hot) > .30 ? (color){.09, .105, .12} : white;
}

// The terminal as Settings describe it
static void terminal(char *out, size_t n) {
	const char *file = o.term == 1 || (o.term == 2 && o.theme == 0) ? "-c /etc/orbit/foot-light.ini" : o.term == 3 ? "" : "-c /etc/orbit/foot-dark.ini";
	snprintf(out, n, o.term == 3 ? "foot %s" : "foot %s -o 'main.font=%s:size=%.1f' -o colors.alpha=%.2f", file, o.mono, o.term_size * K, o.term_alpha / 100.0);
}

static void fill(cairo_t *cr, color c, double a) { cairo_set_source_rgba(cr, c.r, c.g, c.b, a); }
static void box(cairo_t *cr, double x, double y, double w, double h, color c, double a) { fill(cr, c, a); cairo_rectangle(cr, x, y, w, h); cairo_fill(cr); }
static void rim(cairo_t *cr, double x, double y, double w, double h, color c, double t) { fill(cr, c, 1); cairo_set_line_width(cr, t); cairo_rectangle(cr, x + t / 2, y + t / 2, w - t, h - t); cairo_stroke(cr); }
// Shaping letters is the most expensive part of a frame, and most words are the same as in the last one. So finished lines are kept
static struct kept { char *s; float size; int weight, align, max, most, w, h, used; bool scaled; char font[48]; PangoLayout *l; } kept[512]; static int kept_now;
static struct kept *shaped(cairo_t *cr, const char *s, double size, int weight, int align, int max, int most) { // most -1: one line
	static PangoContext *ctx[2]; cairo_matrix_t m; cairo_get_matrix(cr, &m); bool z = m.xx != 1 || m.yy != 1; unsigned v = 5381; for (const char *q = s; *q; q++) v = v * 33 + (unsigned char)*q; v = v * 33 + (int)(size * 8); v = v * 33 + weight; v = v * 33 + max + align;
	if (!ctx[z]) ctx[z] = pango_font_map_create_context(pango_cairo_font_map_get_default()); pango_cairo_update_context(cr, ctx[z]);
	struct kept *k = NULL, *old = NULL; for (int i = 0; i < 4; i++) { struct kept *q = &kept[(v + i) & 511]; if (q->l && q->size == (float)size && q->weight == weight && q->align == align && q->max == max && q->most == most && q->scaled == z && !strcmp(q->s, s) && !strncmp(q->font, o.font, 47)) { k = q; break; } if (!old || !q->l || (old->l && q->used < old->used)) old = q; }
	if (k) { k->used = ++kept_now; return k; } k = old; if (k->l) { g_object_unref(k->l); free(k->s); }
	*k = (struct kept){.s = strdup(s), .size = size, .weight = weight, .align = align, .max = max, .most = most, .scaled = z, .used = ++kept_now, .l = pango_layout_new(ctx[z])}; snprintf(k->font, 48, "%s", o.font);
	PangoFontDescription *f = pango_font_description_new(); char family[96]; snprintf(family, sizeof family, "%s, Familjen Grotesk, sans-serif", o.font); pango_font_description_set_family(f, family); pango_font_description_set_absolute_size(f, size * PANGO_SCALE); pango_font_description_set_weight(f, weight); pango_layout_set_font_description(k->l, f); pango_font_description_free(f); pango_layout_set_text(k->l, s, -1);
	if (max > 0) { pango_layout_set_width(k->l, max * PANGO_SCALE); pango_layout_set_alignment(k->l, align == 1 ? PANGO_ALIGN_CENTER : align == 2 ? PANGO_ALIGN_RIGHT : PANGO_ALIGN_LEFT); pango_layout_set_ellipsize(k->l, most ? PANGO_ELLIPSIZE_END : PANGO_ELLIPSIZE_NONE); }
	if (most >= 0) { pango_layout_set_wrap(k->l, PANGO_WRAP_WORD_CHAR); if (most) pango_layout_set_height(k->l, -most); pango_layout_set_spacing(k->l, 2 * PANGO_SCALE); } pango_layout_get_pixel_size(k->l, &k->w, &k->h); return k;
}
// Writes one line. y is the middle of the line. align: 0 left, 1 centre, 2 right. Returns the width
static int text(cairo_t *cr, const char *s, double x, double y, double size, int weight, int align, int max, color c, double a) {
	struct kept *k = shaped(cr, s, size, weight, align, max, -1); double left = max > 0 ? (align == 1 ? x - max / 2.0 : align == 2 ? x - max : x) : (align == 1 ? x - k->w / 2.0 : align == 2 ? x - k->w : x);
	cairo_move_to(cr, left, y - k->h / 2.0); fill(cr, c, a); pango_cairo_show_layout(cr, k->l); return k->w;
}
#include "brand.h"
#include "icons.h"
static const char *cut_text(const char *t, int n) { static char b[4][256]; static int k; k = (k + 1) % 4; snprintf(b[k], 256, "%.*s", n, t); return b[k]; }
static double width_of(const char *t, double size, int weight) { static cairo_t *m; if (!m) { cairo_surface_t *q = cairo_image_surface_create(CAIRO_FORMAT_A8, 1, 1); m = cairo_create(q); } return shaped(m, t, size, weight, 0, 0, -1)->w; }
// Several lines. y is the upper edge. Returns the height
static double lines(cairo_t *cr, const char *s, double x, double y, double size, int weight, int width, int most, color c) {
	struct kept *k = shaped(cr, s, size, weight, 0, width, most); cairo_move_to(cr, x, y); fill(cr, c, 1); pango_cairo_show_layout(cr, k->l); return k->h;
}
