# What was tested on 0.7

## Update 4: the empty terminal

Reported: in an installed Vatra, Terminal opened as a dark window without a prompt, and typing did nothing.

**What it was.** Not the terminal, its letters, its settings or the shell. Settings was open. The new window lay under it with its first line covered, and the keyboard stayed with Settings.

**Seen on the real machine** (VirtualBox 7.2, installed update 3, scancodes from the on-screen keyboard of VirtualBox):

| | Result with update 3 |
|---|---|
| Terminal opened from the bar with Settings open | **fault seen**: no prompt, no letters |
| The same window after Settings was closed | prompt, cursor and title were there |
| Editor as a control, scancodes `h` `i` | the text arrived |
| Terminal: `uname -a`, `ls`, `false`, `echo $?` | all right, status 1 shown |
| Keys simulated by a program in Windows | do not reach the guest at all, also not the Editor. That is between Windows and VirtualBox, not in Vatra. Later the same day the real keyboard did not reach Vatra either, while the on-screen keyboard did. After saving the machine and starting it again from VirtualBox it worked. The cause was not found |

**In QEMU, with real key events**, script `tests/w9.py`:

| | Update 3, ISO | Update 4, ISO | Update 4, new disk |
|---|---|---|---|
| Terminal: `uname -a`, `ls /`, status 0 | passed | passed | passed |
| A failing command gives status 1 | passed | passed | passed |
| bash runs, interactive, in foot | passed | passed | passed |
| Settings open, Terminal from the bar | **failed** | passed | passed |
| Settings open, Super Enter | **failed** | passed | passed |
| Settings open, Editor from the bar | **failed** | passed | passed |
| Settings open, click into a window | **failed** | passed | passed |
| Settings open, a running program from the bar | **failed** | not judged, see below | passed |
| Settings itself still takes keys | passed | passed | passed |
| The bar marks the right window, 3 checks | 2 of 3 | passed | passed |

Not judged: the script itself pressed Escape in the terminal before typing. It was corrected before the last column. Terminal was also opened 48 times in all four styles with Settings closed, on update 3 and on an older disk: a prompt every time.

| Installing, updating, packages | Result |
|---|---|
| New installation from the ISO, start from its own disk | passed |
| ISO and disk, BIOS and UEFI | all four reach the desktop |
| Update 3 to 4 on a disk with a password, theme, accent, a file and a remembered fact | all kept |
| Changed update list, damaged package | both refused, nothing changed |
| `orb update`, `find`, `add`, `info`, `list`, `remove`, unknown name (packages `hello`, `cowsay`, `jq`) | passed |
| Added program after a restart, `orb history`, `orb check` | passed |
| `orb back --now` | passed. It restarts into the older state, so what is open closes |
| Windows, X11 and GTK, files and editor once more (w1, w4, w5, w6) | passed |

**On the real machine** (VirtualBox 7.2, installed update 3, a snapshot taken first, scancodes from the on-screen keyboard of VirtualBox):

| | Result |
|---|---|
| Update 3 to 4 from a shared folder, restart of the guest | passed, reports "Vatra OS 0.7, update 4" |
| 584 files and settings compared by fingerprint | all the same |
| 15 packages | only core and desktop changed, as they should |
| Settings open, Terminal from the bar: prompt, `uname -a`, `ls`, `false`, `echo $?` | passed, without a click into the window |
| Terminal and Editor in turn: the keys go to the marked window, the bar marks it | passed |
| `orb check` | nothing to complain about |
| Clock | **fault seen**: about a minute behind Windows. Not repaired |
| `reboot` | does not exist. `sudo orb restart-machine`, or the menu |

**Not tested again:** the language model and sound. They were not touched.

## Update 2

| | How | Result |
|---|---|---|
| The delivered machine with update 1, a password, own settings, a file and htop, brought to update 2 | from a folder, then started from its own disk | all of it kept |
| Pointer at all eight edges and corners, while pulling, at 100 and 150 % | pictures compared | there |
| Size chooses itself at 2560x1413, Welcome and all pages at that size | looked at | passed |
| Floating above tiled, small tools at their own size | | passed |
| Power button: one press asks, the second turns off | QEMU's button, the same kind VirtualBox sends | passed |
| Ask: 91 of 93 questions in ordinary words got the right page, the other two a near one or "I do not know" | script `asktest.py` | see left |
| Ask acts: dark, sound, timer, open a program. A command waits for Enter | | passed |
| The language model: engine, window, stop, download that breaks off, damaged file | small stand-ins | passed. **The real model: not tested** |
| Own shortcut from the choice to the keys, file under /etc from the Editor, copy of all settings, begin anew, bring back | | passed |
| After a restart: service switched off, service of one's own, changed /etc/hosts, fixed address | installed system | stay |
| Clock by hand and from the network, wrong input to every new command | | passed, refused |
| zip and tar.gz unpack by double click, Cancel in the Store leaves nothing | | passed |
| What was copied before, files in the launcher, links and files from other programs | | passed |
| 12 starts in a row; BIOS and UEFI, ISO and disk | | all reached the desktop |
| Everything below for windows, screen, files, editor, X11 and GTK once more | w1 to w6 | passed |
| Shared folders, copy and paste with Windows | exist only in VirtualBox | **not tested** |

## Before that

In QEMU, by scripts that press real keys, move the mouse and compare, and by looking at the pictures. The scripts are in `tests/`. "Final" was run on the ISO in `SHA256SUMS`; "earlier" on a build of the same evening, before the last changes to the package system.

| | How | Result |
|---|---|---|
| **Windows** | | |
| Minimize, maximize, restore, close, double click, drag, edges and corners, smallest size, halves, whole screen, Alt Tab, show desktop, workspaces | 21 checks, native windows, tiled and overlapped | passed, final |
| The same with X11 (xcalc) and GTK (Mousepad) | 7 checks | passed, final |
| **Screen** | | |
| Size follows on demand: 1366x768 up to 2560x1600, also 1723x911 and other odd ones | 9 sizes | passed; 6 of them final |
| New size on trial, back after 15 s, kept after a yes | | passed, final |
| 100, 150, 200 % | looked at | passed, earlier |
| Following the window in VirtualBox 7.2 | its log on your PC: 1023x768, 2560x1413 and back | passed |
| Graphics cards | virtio, standard VGA, safe graphics | start, final. VMSVGA: not possible in QEMU, 0.6 ran on it for you |
| **Files, Editor** | | |
| New, rename, copy, paste, trash, undo, search, thumbnails, refused writes, USB stick in and out | 8 checks | passed, final |
| Save, undo, someone else changed the file, question before closing, 60,000 lines, not a text | 4 checks and pictures | passed, final |
| Images, Calculator, Monitor, Help, About, Welcome | looked at | work |
| **Store** | | |
| Fetch the signed list, search, get, open, remove, stop halfway, all still there after a restart | installed system | passed, final |
| Damaged file, changed list | an archive that lies | both refused, final |
| No network, full disk | | clear message, nothing changed |
| Timeline: to 0.6 and forward to 0.7 | | passed, final |
| Programs started from the archive | GIMP, Mousepad, htop, Inkscape, Evince, LibreOffice Writer, VLC, Audacity, NetSurf, xcalc | a window came up in each, earlier. Not used beyond that |
| In the terminal | git, Python, Node.js, C compiler, Vim | ran, earlier |
| Firefox | the real one, by you, in VirtualBox 7.2 on 25 December | installed, opened, showed web pages |
| **Updates** | | |
| From the first 0.7 over update 1 to a test update 2, and one step back | files, settings, htop kept | passed, update 1 |
| Forged list, damaged package, plain http, unknown certificate | | all refused, update 1 |
| Over https, nothing published, no network card | a server of our own | passed. From GitHub: **not tested**, nothing is published yet |
| **System** | | |
| Installer: empty disk, full disk needs its name typed | | passed, final |
| 0.6 to 0.7 with files, settings and added program | terminal: final. In the window: earlier | passed. With a password set: passed, update 2 |
| Only looking at the ISO changes nothing on the installed 0.6 | | passed, final |
| BIOS and UEFI, ISO and disk | | start, final |
| 12 starts in a row from the disk | | 12 reached the desktop, final |
| Turn off from the menu | | 2 s, final |
| Restart from the menu | | not run separately |
| Password, lock, wrong password, sudo | | passed, final |
| Messages with buttons | notify-send | passed, final |
| Sound | Intel HDA and AC97, recorded | a tone comes out, earlier |
| Trusted certificates | | 112, all from Mozilla's list, none of the building machine |

"Final" in this table means the first 0.7. After update 1 the checks for windows, files, editor and screen were repeated.

**Speed against 0.6**, same virtual machine without hardware help, three runs each, the middle one:

| | 0.6 | 0.7 |
|---|---|---|
| Desktop is up after | 9.2 s | 9.5 s |
| Memory in use | 125 MB | 133 MB |
| Processor while idle | 1.6 % | 1.2 % |
| ISO | 128.1 MB | 132.7 MB |

So 0.7 is a little larger and starts a quarter of a second later. On a real processor everything is several times faster.

Not measured: how quickly programs open, compared with 0.6, which had no such programs.

## Update 3

Seen in a virtual machine (QEMU), started from the ISO and from an installed disk:

| What | How | Result |
|---|---|---|
| Update 2 to update 3 on an installed disk | the signed files from another disk, then a start from the disk itself | files, theme, accent, own shortcut and password kept |
| Styles Vatra, Dock, Centred, Island | changed while programs ran, 100 and 150 % | works |
| Own style kept, written to a file, brought in again, used | in the terminal | works |
| Firewall | rules read from the kernel for IPv4 and IPv6, openings made and closed, nonsense refused | works |
| Program in a box | own files, network, picture of the screen, clipboard, writing to the system | all refused; internet and Downloads only when allowed; a window works |
| Private folder | made, closed, wrong password, opened, password changed, closed by the lock | works; nothing readable on the disk |
| Wrong passwords | six in a row | 1, 1, 1, 2, 4, 8 seconds, the right one at once |
| Programs with all rights | searched in the whole system | only sudo and fusermount3 |
| Assistant | 93 questions; marks, corrections, facts, help of programs | 92 as expected; learned answers used in the next question |
| Reminders | one a minute away | shown on time |
| Copies | to another disk, whole and listed | works |
| Board, quarters, pictures of windows, corner of the screen, Super as Ctrl | by mouse and keys | works |

Seen on a real computer (Windows, i9-12900HK, VirtualBox 7.2, 6 processors, 8 GB):

| What | Result |
|---|---|
| Update 2 to 3 from a shared folder, on an installed Vatra with LibreOffice, Inkscape and Firefox | all kept |
| Start, from the kernel to the desktop | 2.5 seconds, 14 before |
| All four styles, 2559 x 1413 at 150 % | works |
| Firefox in a box with the internet | works |
| Language model with a remembered fact in the answer | right, 17 seconds for the whole answer |
| Help of all programs read | 23 seconds, once |
| Clock after a restart | right after 2.6 seconds |
| Check this computer, How safe is it | found the wrong clock by itself |

Not seen on real hardware without a virtual machine.
