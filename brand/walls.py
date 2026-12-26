"""The wallpapers of Vatra: one valley that forms the V, one ember in it. Flat facets, no blur."""
import cairocffi as C, numpy as np, os, math, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import make as B; h = B.h
W, H = 2560, 1600; OUT = B.HERE + '/../src/files/walls/'
def start(bg): s = C.ImageSurface(C.FORMAT_RGB24, W, H); c = C.Context(s); c.set_antialias(C.ANTIALIAS_BEST); c.set_source_rgb(*h(bg)); c.paint(); return s, c
mix = lambda a, b, t: tuple(x + (y - x) * t for x, y in zip(h(a), h(b)))
def facets(c, poly_side, dark, lit, glow, cx, cy, seed, cells=(30, 20), reach=1500, strength=.5):
    """Covers everything with triangles; poly_side(x, y) says how deep a point lies in the stone, below 0 is air"""
    r = np.random.default_rng(seed); nx, ny = cells; P = np.zeros((ny + 1, nx + 1, 2)); 
    for j in range(ny + 1):
        for i in range(nx + 1): P[j, i] = (i / nx * (W + 200) - 100 + (r.random() - .5) * W / nx * .75, j / ny * (H + 200) - 100 + (r.random() - .5) * H / ny * .75)
    for j in range(ny):
        for i in range(nx):
            q = [P[j, i], P[j, i + 1], P[j + 1, i + 1], P[j + 1, i]]
            for t in ((q[0], q[1], q[2]), (q[0], q[2], q[3])) if (i + j) % 2 else ((q[0], q[1], q[3]), (q[1], q[2], q[3])):
                m = sum(t) / 3; d = poly_side(*m)
                if d < 0: continue
                f = max(0, 1 - math.hypot(m[0] - cx, m[1] - cy) / reach); tilt = r.random(); a = np.array(mix(dark, lit, .12 + tilt * .5)); g = np.array(h(glow)); k = min(.92, f ** 2.2 * strength * (.45 + tilt * 1.1)); col = a * (1 - k) + g * k
                c.move_to(*t[0]); c.line_to(*t[1]); c.line_to(*t[2]); c.close_path(); c.set_source_rgb(*col); c.fill_preserve(); c.set_line_width(1.2); c.stroke()
def ember(c, x, y, s, l=B.AMBER, r=B.EMBER): c.save(); c.translate(x - 32 * s, y - 18 * s); c.scale(s, s); B.poly(c, B.EMBER_ALL); c.set_source_rgb(*h(r)); c.fill(); B.poly(c, B.EMBER_L); c.set_source_rgb(*h(l)); c.fill(); c.restore()
def valley(name, sky, dark, lit, glow, seed, stars, strength):
    s, c = start(sky); r = np.random.default_rng(seed); cx, cy = W * .66, H * .40
    if stars:
        for _ in range(150): x, y, q = r.random() * W, r.random() * H * .6, r.random(); c.rectangle(x, y, 2 + q * 2, 2 + q * 2); c.set_source_rgba(1, .95, .88, .12 + q * .35); c.fill()
    n = 34; edge = r.standard_normal(n) * 34
    def deep(x, y): e = np.interp(x, np.linspace(-100, W + 100, n), edge); line = H * .80 - abs(x - cx) * (.62 if x < cx else .86) + e; return y - max(line, H * .10 + e)
    # the far slopes first, then the near ones
    far = lambda x, y: deep(x * .86 + cx * .14, y + 150)
    facets(c, far, dark, lit, glow, cx, cy, seed + 9, (36, 24), 1000, strength * .75); c.save(); c.restore()
    facets(c, deep, dark, lit, glow, cx, cy, seed, (30, 20), 1450, strength); ember(c, cx, cy, 8.4); s.write_to_png(OUT + name)
valley('Hearth.png', '161b1f', '15191c', '323b40', 'e8582d', 4, True, .85)
valley('Hearth by day.png', 'efe9e1', 'bfc3c2', 'dfdeda', 'f0a26b', 4, False, .8)
# Coals: a floor of dark stone, a few pieces still warm
s, c = start('14171a'); r = np.random.default_rng(31); a = 118; b = a * .9
for j in range(-1, int(H / b) + 2):
    for i in range(-2, int(W / a) * 2 + 4):
        x = i * a / 2 + (0 if j % 2 else a / 2); up = i % 2 == 0; t = [(x, j * b + b), (x + a / 2, j * b), (x + a, j * b + b)] if up else [(x, j * b), (x + a, j * b), (x + a / 2, j * b + b)]
        q = r.random(); f = max(0, 1 - math.hypot(x - W * .80, j * b - H * .74) / 1050); warm = f > 0 and q < f ** 2 * .75
        col = h(['a83a1c', 'c8471f', 'e8582d', 'f4a340'][min(3, int(r.random() * 2.2 + f * 1.8))]) if warm else mix('171b1e', '262d31', r.random()); B.poly(c, t); c.set_source_rgb(*col); c.fill_preserve(); c.set_line_width(1); c.stroke()
s.write_to_png(OUT + 'Coals.png')
for name, bg, ink in (('Mark.png', 'e8582d', '20262a'), ('Mark, quiet.png', '20262a', '2b3338')):
    s, c = start(bg); B.mark(c, W * .40, H * .02, 1720, ink, 'f1f0ee' if bg == 'e8582d' else 'f4a340', 'dad6d0' if bg == 'e8582d' else 'e8582d'); s.write_to_png(OUT + name)
s, c = start('1a1f22'); s.write_to_png(OUT + 'Slate.png'); s, c = start('e4e1dc'); s.write_to_png(OUT + 'Ash.png')
for old in ('6 Ring.png', '7 Ring, quiet.png', '8 Night, empty.png', '9 Day, empty.png'):
    for q in (OUT + old, OUT + '.small/' + old): os.path.exists(q) and os.unlink(q)
for f in sorted(os.listdir(OUT)):
    if f.endswith('.png'): subprocess.run(['convert', OUT + f, '-resize', '360x226^', '-gravity', 'center', '-extent', '360x226', '-strip', OUT + '.small/' + f])
