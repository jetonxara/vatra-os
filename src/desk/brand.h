// Made by brand/make.py
static const double mark_hearth[][2] = {{3, 17}, {17, 17}, {32, 45.5}, {47, 17}, {61, 17}, {38.5, 60}, {25.5, 60}};
static const double mark_left[][2] = {{34.5, 2}, {24, 18.5}, {32, 33.5}};
static const double mark_all[][2] = {{34.5, 2}, {40.5, 17.5}, {32, 33.5}, {24, 18.5}};
#define WORD_WIDE 476
static const struct { char kind; int n; double p[14][2]; } word_shapes[] = {{'i', 7, {{0, 0}, {26, 0}, {47, 66}, {68, 0}, {94, 0}, {60, 100}, {34, 100}}}, {'i', 7, {{190, 100}, {164, 100}, {143, 34}, {122, 100}, {96, 100}, {130, 0}, {156, 0}}}, {'e', 4, {{143, 72.125}, {152.5, 84}, {143, 95.875}, {133.5, 84}}}, {'i', 8, {{190, 0}, {272, 0}, {272, 21}, {243, 21}, {243, 100}, {219, 100}, {219, 21}, {190, 21}}}, {'i', 11, {{292, 0}, {348, 0}, {368, 18}, {368, 46}, {352, 62}, {372, 100}, {345, 100}, {328, 66}, {316, 66}, {316, 100}, {292, 100}}}, {'h', 6, {{316, 20}, {338, 20}, {344, 26}, {344, 40}, {338, 46}, {316, 46}}}, {'i', 7, {{476, 100}, {450, 100}, {429, 34}, {408, 100}, {382, 100}, {416, 0}, {442, 0}}}, {'e', 4, {{429, 72.125}, {438.5, 84}, {429, 95.875}, {419.5, 84}}}};
static void shape(cairo_t *cr, const double (*p)[2], int n) { cairo_new_sub_path(cr); for (int i = 0; i < n; i++) cairo_line_to(cr, p[i][0], p[i][1]); cairo_close_path(cr); }
// x and y are the middle. In one colour the ember takes the colour of the hearth
static const color ember = {.910, .345, .176}; // the mark keeps its colour, whatever the accent is
static void mark(cairo_t *cr, double x, double y, double size, color c, bool one) {
	cairo_save(cr); cairo_translate(cr, x - size / 2, y - size / 2); cairo_scale(cr, size / 64, size / 64); cairo_new_path(cr);
	shape(cr, mark_hearth, 7); fill(cr, c, 1); cairo_fill(cr); shape(cr, mark_all, 4); fill(cr, one ? c : ember, 1); cairo_fill(cr); if (!one) { shape(cr, mark_left, 3); color g = {ember.r + (1 - ember.r) * .45, ember.g + (1 - ember.g) * .45, ember.b + (1 - ember.b) * .12}; fill(cr, g, 1); cairo_fill(cr); } cairo_restore(cr);
}
static double wordmark(cairo_t *cr, double x, double y, double h, color c) { // y is the upper edge. Returns the width
	cairo_save(cr); cairo_translate(cr, x, y); cairo_scale(cr, h / 100, h / 100); cairo_new_path(cr); cairo_set_fill_rule(cr, CAIRO_FILL_RULE_EVEN_ODD);
	int n = sizeof word_shapes / sizeof *word_shapes; for (int i = 0; i < n; i++) if (word_shapes[i].kind != 'e') shape(cr, word_shapes[i].p, word_shapes[i].n); fill(cr, c, 1); cairo_fill(cr);
	for (int i = 0; i < n; i++) if (word_shapes[i].kind == 'e') { shape(cr, word_shapes[i].p, word_shapes[i].n); fill(cr, ember, 1); cairo_fill(cr); } cairo_restore(cr); return WORD_WIDE * h / 100;
}
