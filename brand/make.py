"""The Vatra mark and wordmark, from one set of points. Writes the SVG files, the desktop's header and a sheet to look at."""
import cairocffi as C, os, math
HERE = os.path.dirname(os.path.abspath(__file__)); COAL, SLATE, ASH, EMBER, AMBER, GLOW = '14171a', '20262a', 'f1f0ee', 'e8582d', 'f4a340', 'c43f1c'
h = lambda t: tuple(int(t[i:i+2], 16) / 255 for i in (0, 2, 4))
# 64 x 64. Two slabs lean together like the stones of a hearth and make a V. The ember stands between them and leans a little, as fire does
HEARTH = [(3, 17), (17, 17), (32, 45.5), (47, 17), (61, 17), (38.5, 60), (25.5, 60)]
EMBER_ALL = [(34.5, 2), (40.5, 17.5), (32, 33.5), (24, 18.5)]
EMBER_L = [(34.5, 2), (24, 18.5), (32, 33.5)]; EMBER_R = [(34.5, 2), (40.5, 17.5), (32, 33.5)]
# letters on a height of 100, drawn as thick strokes with sharp corners. The A is the V turned over, its bar is an ember
T = 21
def letters():
    x = 0; out = []
    V = [(0, 0), (26, 0), (47, 66), (68, 0), (94, 0), (60, 100), (34, 100)]; A = [(94 - a, 100 - b) for a, b in V]
    def put(shapes, w, kern): nonlocal x; [out.append((k, [(px + x, py) for px, py in s])) for k, s in shapes]; x += w + kern
    dia = lambda cx, cy, r: [(cx, cy - r * 1.25), (cx + r, cy), (cx, cy + r * 1.25), (cx - r, cy)]
    put([('i', V)], 94, 2); put([('i', A), ('e', dia(47, 84, 9.5))], 94, 0)
    put([('i', [(0, 0), (82, 0), (82, T), (53, T), (53, 100), (29, 100), (29, T), (0, T)])], 82, 20)
    put([('i', [(0, 0), (56, 0), (76, 18), (76, 46), (60, 62), (80, 100), (53, 100), (36, 66), (24, 66), (24, 100), (0, 100)]), ('h', [(24, 20), (46, 20), (52, 26), (52, 40), (46, 46), (24, 46)])], 80, 10)
    put([('i', A), ('e', dia(47, 84, 9.5))], 94, 0); return out, x
WORD, WW = letters()
pts = lambda s: 'M' + 'L'.join(f'{round(x, 2):g} {round(y, 2):g}' for x, y in s) + 'Z'
def mark_svg(ink, l, r, bg=None): return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" role="img" aria-label="Vatra">' + (f'<path fill="#{bg}" d="M0 0H49L64 15V64H0Z"/><g transform="translate(9.6 8.6) scale(.7)">' if bg else '') + f'<path fill="#{ink}" d="{pts(HEARTH)}"/><path fill="#{r}" d="{pts(EMBER_ALL)}"/><path fill="#{l}" d="{pts(EMBER_L)}"/>' + ('</g>' if bg else '') + '</svg>\n'
def word_paths(ink, e): 
    body = ''.join(pts(s) for k, s in WORD if k in 'ih'); return f'<path fill="#{ink}" fill-rule="evenodd" d="{body}"/><path fill="#{e}" d="{"".join(pts(s) for k, s in WORD if k == "e")}"/>'
def word_svg(ink, e): return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {WW:g} 100" role="img" aria-label="Vatra">{word_paths(ink, e)}</svg>\n'
def lockup(ink, l, r): return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {92 + WW * .42:g} 64" role="img" aria-label="Vatra OS"><path fill="#{ink}" d="{pts(HEARTH)}"/><path fill="#{r}" d="{pts(EMBER_ALL)}"/><path fill="#{l}" d="{pts(EMBER_L)}"/><g transform="translate(82 17.5) scale(.42)">{word_paths(ink, l if l != ink else ink)}</g></svg>\n'
files = {'vatra-mark.svg': mark_svg(COAL, AMBER, EMBER), 'vatra-mark-on-dark.svg': mark_svg(ASH, AMBER, EMBER), 'vatra-mark-black.svg': mark_svg('000000', '000000', '000000'), 'vatra-mark-white.svg': mark_svg('ffffff', 'ffffff', 'ffffff'), 'vatra-app-icon.svg': mark_svg(ASH, AMBER, EMBER, SLATE), 'vatra-wordmark.svg': word_svg(COAL, EMBER), 'vatra-wordmark-on-dark.svg': word_svg(ASH, EMBER), 'vatra-wordmark-black.svg': word_svg('000000', '000000'), 'vatra-lockup.svg': lockup(COAL, EMBER, EMBER).replace(f'<path fill="#{EMBER}" d="{pts(EMBER_L)}"', f'<path fill="#{AMBER}" d="{pts(EMBER_L)}"'), 'vatra-lockup-on-dark.svg': lockup(ASH, EMBER, EMBER).replace(f'<path fill="#{EMBER}" d="{pts(EMBER_L)}"', f'<path fill="#{AMBER}" d="{pts(EMBER_L)}"')}
def poly(c, s): c.move_to(*s[0]); [c.line_to(*p) for p in s[1:]]; c.close_path()
def mark(c, x, y, s, ink, l=AMBER, r=EMBER):
    c.save(); c.translate(x, y); c.scale(s / 64, s / 64)
    for pol, col in ((HEARTH, ink), (EMBER_ALL, r), (EMBER_L, l)): poly(c, pol); c.set_source_rgb(*h(col)); c.fill()
    c.restore()
def word(c, x, y, height, ink, e=EMBER):
    c.save(); c.translate(x, y); c.scale(height / 100, height / 100); c.set_fill_rule(C.FILL_RULE_EVEN_ODD)
    for k, s in WORD:
        if k == 'e': continue
        poly(c, s)
    c.set_source_rgb(*h(ink)); c.fill(); c.set_fill_rule(C.FILL_RULE_WINDING)
    for k, s in WORD:
        if k == 'e': poly(c, s); c.set_source_rgb(*h(e)); c.fill()
    c.restore(); return WW * height / 100
if __name__ == '__main__':
    for n, t in files.items(): open(f'{HERE}/{n}', 'w').write(t)
    arr = lambda n, s: f'static const double {n}[][2] = {{' + ', '.join(f'{{{x:g}, {y:g}}}' for x, y in s) + '};\n'
    out = '// Made by brand/make.py\n' + arr('mark_hearth', HEARTH) + arr('mark_left', EMBER_L) + arr('mark_all', EMBER_ALL) + f'#define WORD_WIDE {WW:g}\nstatic const struct {{ char kind; int n; double p[14][2]; }} word_shapes[] = {{' + ', '.join(f"{{'{k}', {len(s)}, {{" + ', '.join(f'{{{x:g}, {y:g}}}' for x, y in s) + '}}' for k, s in WORD) + '};\n'
    open(HERE + '/../src/desk/brand.h', 'w').write(out + '''static void shape(cairo_t *cr, const double (*p)[2], int n) { cairo_new_sub_path(cr); for (int i = 0; i < n; i++) cairo_line_to(cr, p[i][0], p[i][1]); cairo_close_path(cr); }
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
''')
    s = C.ImageSurface(C.FORMAT_RGB24, 1400, 760); c = C.Context(s); c.set_source_rgb(*h(ASH)); c.paint(); c.rectangle(700, 0, 700, 760); c.set_source_rgb(*h(SLATE)); c.fill()
    mark(c, 90, 70, 300, COAL); word(c, 90, 430, 96, COAL); mark(c, 790, 70, 300, ASH); word(c, 790, 430, 96, ASH)
    for i, z in enumerate((64, 40, 24, 16)): mark(c, 90 + i * 100, 620, z, COAL); mark(c, 790 + i * 100, 620, z, ASH)
    mark(c, 520, 610, 90, '000000', '000000', '000000'); mark(c, 1220, 610, 90, 'ffffff', 'ffffff', 'ffffff'); s.write_to_png('/home/claude/shots/brand.png')
