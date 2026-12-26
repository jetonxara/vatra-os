# The look of Vatra

`design-sheet.png` shows all of it on one page, drawn by the same code that draws the desktop.

**The idea.** A hearth: something quiet and dark that holds something warm. So nearly everything is charcoal or ash, and the ember appears once in a view, on what is active or what to press.

**The mark.** Two sides of a V are the hearth, the shape between them is the ember.
- Free room around it: a quarter of its width. Smallest size: 16 pixels.
- Two colours on ash or on slate. On anything else one colour, black or white.
- Do not turn it, outline it, give it a shadow or change the colour of the ember. The accent a person chooses changes the desktop, not the mark.
- Files: `vatra-mark*.svg`, with name `vatra-lockup*.svg`, name alone `vatra-wordmark*.svg`, for a tile `vatra-app-icon.svg`.
- In the system it appears at the start, on the lock, in the bar, in Welcome, Install, the Store and About. Nowhere else.

**Colours.** Coal `#14171a`, slate `#20262a`, ash `#f1f0ee`, ember `#e8582d`, amber `#f4a340`. Quiet text is `#626a6f` on ash and `#a3aaae` on slate. White letters on ember only from 15 pixels and half bold upward.

**Letters.** Familjen Grotesk: 28 for titles, 18 for sections, 16 for rows, 13.5 for notes. The order comes from weight and size. No capitals for effect. JetBrains Mono for code and the terminal.

**Shapes.** Square corners, thin lines, no shadows, no gradients. Two things break the square: the cut corner of a program's tile and of a folder, and the lean of the workspaces, the same angle family as the V. The diamond of the ember marks a place: a workspace with windows, a step of the installer, a point of the Timeline.

**Icons.** Signs on 24 units, one line of 1.7, open ends. A program gets a tile in its own colour with a white sign. New ones go into `src/desk/icons.h`, one line of text each.

**Movement.** Windows slide to their place in about a fifth of a second, workspaces move sideways. Nothing moves by itself. *None* in Settings turns it off.

**Words.** Say what happens, in plain words: "Bring this Vatra up to date", "Stopped, nothing was changed". A question names what will be lost.

**Wallpapers.** Hearth, Hearth by day, Coals, Mark, Mark quiet, Slate, Ash. Made by `brand/walls.py` from the same colours. The five of 0.6 are still there.
