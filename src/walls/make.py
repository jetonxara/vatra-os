"""Draws the wallpapers of Vatra OS. Flat colours and clean lines, 2560 x 1600."""
import cairocffi as C, numpy as np, os, subprocess, math
from scipy.ndimage import gaussian_filter, zoom
import matplotlib; matplotlib.use('Agg')
from contourpy import contour_generator
W, H = 2560, 1600; OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../files/walls/')
h = lambda t: tuple(int(t[i:i+2], 16) / 255 for i in (0, 2, 4))
def start(bg): s = C.ImageSurface(C.FORMAT_RGB24, W, H); c = C.Context(s); c.set_source_rgb(*h(bg)); c.paint(); return s, c
def noise(seed, *scales):
    r = np.random.default_rng(seed); z = np.zeros((201, 321))
    for s, a in scales: q = gaussian_filter(r.standard_normal((201, 321)), s, mode='reflect'); z += a * q / q.std()
    return z
def contours(name, bg, thin, bold, accent, seed):
    s, c = start(bg); z = noise(seed, (26, 1), (11, .22)); x, y = np.linspace(-20, W + 20, 321), np.linspace(-20, H + 20, 201)
    z = zoom(z, 2, order=3); x = np.linspace(-20, W + 20, z.shape[1]); y = np.linspace(-20, H + 20, z.shape[0]); g = contour_generator(x, y, z); lv = np.linspace(z.min(), z.max(), 46)[1:-1]
    for i, v in enumerate(lv):
        special = i == 30
        for l in g.lines(v):
            if len(l) < 12: continue
            c.move_to(*l[0]); [c.line_to(*p) for p in l[1:]]
            c.set_line_width(5 if special else 2.6 if i % 5 == 0 else 1.3); c.set_source_rgb(*h(accent if special else bold if i % 5 == 0 else thin)); c.stroke()
    s.write_to_png(OUT + name)
contours('2 Heights.png', '0e252b', '1f434b', '35666f', 'e8582d', 7)
contours('3 Heights by day.png', 'eef3f1', 'cddad6', '9fb6b1', 'e8582d', 21)
# Orbits, seen from the side
s, c = start('10161f'); r = np.random.default_rng(5); cx, cy, tilt = W * .70, H * .46, -.42
for i in range(420): x, y, q = r.random() * W, r.random() * H, r.random(); c.arc(x, y, .8 + q * 1.3, 0, 7); c.set_source_rgba(1, 1, 1, .18 + q * .5); c.fill()
def ring(a, col, w, p0=0, p1=2 * math.pi):
    c.save(); c.translate(cx, cy); c.rotate(tilt); c.scale(a, a * .30); c.arc(0, 0, 1, p0, p1); c.restore(); c.set_line_width(w); c.set_source_rgb(*h(col)); c.stroke()
def world(a, t, rad, col, shade):
    x, y = a * math.cos(t), a * .30 * math.sin(t); X, Y = cx + x * math.cos(tilt) - y * math.sin(tilt), cy + x * math.sin(tilt) + y * math.cos(tilt)
    c.arc(X, Y, rad + 14, 0, 7); c.set_source_rgb(*h('10161f')); c.fill(); c.arc(X, Y, rad, 0, 7); c.set_source_rgb(*h(col)); c.fill()
    d = math.atan2(cy - Y, cx - X); c.save(); c.arc(X, Y, rad, 0, 7); c.clip(); c.arc(X + math.cos(d) * rad * .55, Y + math.sin(d) * rad * .55, rad * 1.12, 0, 7); c.arc_negative(X, Y, rad * 3, 7, 0); c.set_source_rgb(*h(shade)); c.fill(); c.restore()
R = [300, 470, 660, 900, 1210, 1580]
for a in R: ring(a, '33414f', 2.2, math.pi, 2 * math.pi)
c.arc(cx, cy, 118, 0, 7); c.set_source_rgb(*h('f3b24a')); c.fill()
for a in R: ring(a, '4a5b6b', 2.8, 0, math.pi)
for a, t, rad, col, sh in ((300, .9, 17, 'd9cbb8', '9c8d78'), (470, 2.5, 27, 'e08a5b', 'a4562f'), (660, .55, 31, '58a6b8', '2f6c7d'), (900, 2.05, 23, 'd25a3a', '8e3520'), (1210, 1.15, 72, 'd8b48a', 'a17c52'), (1580, 2.42, 56, '8fb7c9', '557f92')): world(a, t, rad, col, sh)
s.write_to_png(OUT + '4 Orbits.png')
# Ridges, one flat colour each
s, c = start('f4c9a0'); c.arc(W * .66, H * .40, 150, 0, 7); c.set_source_rgb(*h('fff1dc')); c.fill()
cols = ['e9a884', 'd9856f', 'b9635f', '8c4a58', '5d374c', '352638', '1b1826']; r = np.random.default_rng(12); xs = np.arange(0, W + 4, 4)
for i, col in enumerate(cols):
    n = len(xs); q = np.zeros(n)
    for sc, a in ((190, 1), (60, .42), (18, .13), (5, .035)): v = gaussian_filter(r.standard_normal(n), sc, mode='reflect'); q += a * v / v.std()
    ridge = np.abs(q); ridge = ridge / ridge.max(); y = H * (.43 + i * .085) - ridge * (240 - i * 12) + 60
    c.move_to(0, H); [c.line_to(float(a), float(b)) for a, b in zip(xs, y)]; c.line_to(W, H); c.close_path(); c.set_source_rgb(*h(col)); c.fill()
s.write_to_png(OUT + '5 Ridges.png')
# The mark, very large
for name, bg, fg in (('6 Ring.png', 'e8582d', '0e252b'), ('7 Ring, quiet.png', '16323a', '1f4650')):
    s, c = start(bg); c.set_line_width(330); c.set_source_rgb(*h(fg)); X, Y, q = W * .72, H * .62, 860
    c.arc(X, Y, q, -.35, 1.9); c.stroke(); c.arc(X, Y, q, 2.35, 5.45); c.stroke(); c.arc(X + q * .76, Y - q * .76, 150, 0, 7); c.set_source_rgb(*h('f1f5f3' if bg == 'e8582d' else 'e8582d')); c.fill(); s.write_to_png(OUT + name)
s, c = start('0c191e'); s.write_to_png(OUT + '8 Night, empty.png'); s, c = start('d9e2df'); s.write_to_png(OUT + '9 Day, empty.png')
os.makedirs(OUT + '.small', exist_ok=True)
for f in sorted(os.listdir(OUT)):
    if f.endswith('.png'): subprocess.run(['convert', OUT + f, '-resize', '360x226^', '-gravity', 'center', '-extent', '360x226', '-strip', OUT + '.small/' + f])
