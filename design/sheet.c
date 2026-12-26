// Draws the design sheet with the same code the desktop uses. gcc sheet.c $(pkg-config --cflags --libs cairo pangocairo) -lm
#include <cairo/cairo.h>
#include <pango/pangocairo.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <ctype.h>
#include <unistd.h>
#include "../src/desk/options.h"
#include "../src/desk/draw.h"
int main(void) {
	const int W = 1800, H = 2170; cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_RGB24, W, H); cairo_t *c = cairo_create(s); theme(); color coal = hex("14171a"), slate_ = hex("20262a"), ash = hex("f1f0ee"), em = hex("e8582d"), am = hex("f4a340"), grey = hex("a3aaae"), dim = hex("626a6f");
	box(c, 0, 0, W, H, ash, 1); box(c, 0, 0, W, 620, coal, 1); mark(c, 330, 300, 360, ash, false); wordmark(c, 640, 215, 130, ash); text(c, "The hearth is where people gather. The V holds it, the ember burns in the middle.", 642, 400, 24, 480, 0, 1050, grey, 1); text(c, "Vatra OS 0.7, design sheet", 642, 450, 20, 600, 0, 0, em, 1);
	double y = 690; text(c, "The mark", 90, y, 34, 720, 0, 0, slate_, 1); double x = 90; struct { color b, m; bool one; } v[] = {{ash, slate_, false}, {slate_, ash, false}, {white, {0, 0, 0}, true}, {{0, 0, 0}, white, true}, {em, coal, true}}; for (int i = 0; i < 5; i++) { box(c, x, y + 44, 300, 230, v[i].b, 1); if (i == 0 || i == 2) rim(c, x, y + 44, 300, 230, hex("d5d2cc"), 1.5); mark(c, x + 150, y + 159, 150, v[i].m, v[i].one); x += 330; }
	y = 1030; text(c, "Colours", 90, y, 34, 720, 0, 0, slate_, 1); struct { const char *n, *h, *u; bool lt; } k[] = {{"Coal", "14171a", "start, lock, wallpapers", false}, {"Slate", "20262a", "surfaces in the dark, text in the light", false}, {"Ash", "f1f0ee", "surfaces in the light, text in the dark", true}, {"Ember", "e8582d", "one thing at a time: what is active, what to press", false}, {"Amber", "f4a340", "only inside the mark and pictures", true}}; for (int i = 0; i < 5; i++) { double X = 90 + i * 330; box(c, X, y + 44, 300, 150, hex(k[i].h), 1); if (i == 2) rim(c, X, y + 44, 300, 150, hex("d5d2cc"), 1.5); text(c, k[i].n, X, y + 222, 22, 680, 0, 0, slate_, 1); char t[20]; snprintf(t, 20, "#%s", k[i].h); text(c, t, X + 300, y + 222, 18, 500, 2, 0, dim, 1); lines(c, k[i].u, X, y + 240, 17, 480, 290, 0, dim); }
	y = 1370; text(c, "Letters", 90, y, 34, 720, 0, 0, slate_, 1); text(c, "Familjen Grotesk", 90, y + 90, 64, 700, 0, 0, slate_, 1); text(c, "28 titles   18 sections   16 rows   13.5 notes. Weight carries the order, not capitals.", 90, y + 150, 21, 480, 0, 0, dim, 1); snprintf(o.font, sizeof o.font, "JetBrains Mono"); text(c, "JetBrains Mono, for code", 1000, y + 90, 38, 500, 0, 0, slate_, 1); snprintf(o.font, sizeof o.font, "Familjen Grotesk");
	y = 1590; text(c, "Icons", 90, y, 34, 720, 0, 0, slate_, 1); text(c, "Programs sit on a tile with one cut corner. Signs are drawn on 24 units with one line.", 230, y + 3, 20, 480, 0, 0, dim, 1); static const char *t_[] = {"files", "terminal", "store", "edit", "image", "calc", "monitor", "fillo", "camera", "settings", "help", "welcome", "install", "restart", "lock", "power"}; for (int i = 0; i < 16; i++) icon(c, t_[i], t_[i], 90 + i * 103, y + 50, 72);
	int n = sizeof signs / sizeof *signs; for (int i = 0; i < n && i < 54; i++) sign(c, signs[i].name, 112 + i % 27 * 60.5, y + 172 + i / 27 * 58, 32, slate_, 1.7);
	y = 1920; text(c, "Shapes", 90, y, 34, 720, 0, 0, slate_, 1); double X = 90; for (int i = 0; i < 4; i++) { double w = 84, h = 46, k_ = 14, Y = y + 60; cairo_move_to(c, X, Y); cairo_line_to(c, X + w, Y); cairo_line_to(c, X + w + k_, Y + h); cairo_line_to(c, X + k_, Y + h); cairo_close_path(c); fill(c, i ? hex("e4e2de") : slate_, 1); cairo_fill(c); char q[4]; snprintf(q, 4, "%d", i + 1); text(c, q, X + w / 2 + 7, Y + h / 2, 21, 680, 1, 0, i ? dim : ash, 1); X += 100; } lines(c, "Workspaces lean like the sides of the V. The ember marks the one with windows.", 90, y + 126, 17, 480, 400, 0, dim);
	box(c, 600, y + 60, 200, 48, em, 1); text(c, "One main button", 700, y + 84, 19, 620, 1, 0, white, 1); rim(c, 820, y + 60, 130, 48, hex("c9c5be"), 1.5); text(c, "Others", 885, y + 84, 19, 620, 1, 0, slate_, 1); lines(c, "Square corners, no shadows, no gradients. Colour means something or it is not there.", 600, y + 126, 17, 480, 400, 0, dim);
	for (int i = 0; i < 3; i++) { double Y = y + 60 + i * 52; cairo_move_to(c, 1120, Y); cairo_rel_line_to(c, 12, 17); cairo_rel_line_to(c, -12, 17); cairo_rel_line_to(c, -12, -17); cairo_close_path(c); if (!i) { fill(c, em, 1); cairo_fill(c); } else { fill(c, dim, 1); cairo_set_line_width(c, 2); cairo_stroke(c); } if (i < 2) box(c, 1119, Y + 36, 2, 14, hex("c9c5be"), 1); static const char *z[] = {"Add gimp", "Add htop", "As installed"}; text(c, z[i], 1150, Y + 17, 19, i ? 500 : 680, 0, 0, slate_, 1); } lines(c, "The Timeline: every change of the system is one ember on one line, and each can come back.", 1340, y + 66, 17, 480, 370, 0, dim);
	cairo_surface_write_to_png(s, "design-sheet.png"); return 0;
}
