"""The picture and the theme of the start menu"""
import sys, os, cairocffi as C
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import make as B; h = B.h; V = sys.argv[1]
s = C.ImageSurface(C.FORMAT_RGB24, 1280, 800); c = C.Context(s); c.set_source_rgb(*h('161a1d')); c.paint()
c.save(); c.translate(560, -20); c.scale(13.4, 13.4); B.poly(c, B.HEARTH); c.set_source_rgb(*h('1d2226')); c.fill(); B.poly(c, B.EMBER_ALL); c.set_source_rgb(*h('21272b')); c.fill(); c.restore()
B.mark(c, 96, 150, 104, B.ASH); B.word(c, 222, 190, 46, B.ASH); s.write_to_png(V + '/back.png')
for n, w, col in (('pick_c', 8, 'e8582d'), ('pick_w', 4, 'e8582d')): s = C.ImageSurface(C.FORMAT_RGB24, w, 8); c = C.Context(s); c.set_source_rgb(*h(col)); c.paint(); s.write_to_png(f'{V}/{n}.png')
open(V + '/theme.txt', 'w').write('''title-text: ""
desktop-image: "back.png"
desktop-image-scale-method: "stretch"
desktop-color: "#161a1d"
terminal-font: "JetBrains Mono Regular 20"
terminal-left: "0"
terminal-top: "0"
terminal-width: "100%"
terminal-height: "100%"
terminal-border: "0"
+ boot_menu {
  left = 7%
  top = 40%
  width = 62%
  height = 42%
  item_font = "Familjen Grotesk Regular 20"
  item_color = "#a3aaae"
  selected_item_color = "#ffffff"
  selected_item_pixmap_style = "pick_*.png"
  item_height = 40
  item_padding = 14
  item_spacing = 4
  scrollbar = false
}
+ label {
  id = "__timeout__"
  left = 7%
  top = 88%
  width = 60%
  font = "Familjen Grotesk Regular 20"
  color = "#a3aaae"
  text = "Starts in %d seconds. Arrows choose, Enter starts, e changes."
}
''')
