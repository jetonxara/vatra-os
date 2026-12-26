# Vatra OS 0.7

A small Linux system with its own init, its own package system and its own desktop. *Vatra* is the hearth, the place people gather around.

![Vatra with the style Dock](design/screens/style-dock.png)

**Status:** beta. There is no download yet. It will be under [Releases](https://github.com/jetonxara/vatra-os/releases) once the last build has been checked. It is made for a virtual machine, and it has not been tried on real hardware.

**Licence:** none yet. You can read the code, but it is not open source until a licence stands here.

| | |
|---|---|
| ![Centred](design/screens/style-centred.png) | ![Island](design/screens/style-island.png) |
| ![Settings, Style](design/screens/settings-style.png) | ![Settings, Security](design/screens/settings-security.png) |

- What is new: `RELEASE-NOTES.md`
- What was tested, and what was not: `TEST-MATRIX.md`
- What it cannot do yet: `KNOWN-LIMITS.md`
- The mark, the colours and the rules: `design/DESIGN-GUIDE.md`

## Try it in VirtualBox, safely

Make a **new** machine for it. Nothing here needs an existing one, and nothing touches the disks of your computer.

1. **New**. Name: Vatra 0.7. Type Linux, version Other Linux (64-bit). Do not choose an unattended installation.
2. 4096 MB of memory (2048 is enough to look around), 2 processors or more, a **new** virtual disk of 24 GB.
3. Settings, Display: Graphics Controller **VMSVGA**, Video Memory **128 MB**, 3D Acceleration **off**.
4. Settings, Network: tick **Enable Network Adapter**, attached to NAT. Without it nothing can be fetched.
5. Settings, Storage: put `vatra-os-0.7.iso` into the optical drive. Settings, Audio: leave it on.
6. Start. The first start asks three short questions.

**The size of the screen.** With View, *Auto-resize Guest Display* on, the desktop takes the size of the window, also when it is maximized. No Guest Additions are needed. If it does not follow, open a terminal in Vatra, type `orb log window-size` and send what it says. Until then, Settings, Screen lists the sizes that work. A new size is on trial for 15 seconds and goes back by itself if you do not keep it.

**Black screen?** Choose *safe graphics* in the start menu.

## Put it on the (virtual) disk

Launcher, **Install Vatra**. It shows every disk and what is on it. An empty one needs a tick, one with something on it needs its name typed. Nothing is written before that. Afterwards: turn off, take the ISO out of the drive, start.

In the terminal the same is `sudo orb install sda`.

## You have 0.6 already?

Take a snapshot of the machine first. Put the 0.7 ISO into its drive, start from it, open **Install Vatra** and choose **Bring this Vatra up to date**. Files, settings, password and added programs stay. The 0.6 state stays one step back in the Store's Timeline.

Starting the ISO only to look changes nothing on the installed system.

## Updates

Vatra stays 0.7 and gets better in place. Open the **Store**, then **Renew**. If there is an update it says what is new; **Update Vatra** fetches what changed, and the next restart uses it. In the terminal: `orb system`, `sudo orb system get`. This works for a Vatra on a disk, not for one that runs from the ISO.

Updates are looked for at the address in `/etc/orbit/updates`, once after each start (Settings, Programs turns that off). They can also come from a folder: `sudo orb system get FOLDER`.

Have the ISO of the update at hand instead? Put it into the drive, start from it, open **Install Vatra** and choose **Bring this Vatra up to date**.

## Ask

Super and /, or a question typed into the launcher, or in the terminal `ask how do I unzip a file`. The assistant reads a handbook that is part of Vatra and needs no network. `ask explain tar -xzf file.tar.gz` takes a command line apart. `ask timer 10 minutes`, `ask remind me at 18:30 to leave`, `ask turn on dark mode` and `ask open calculator` do what they say.

**Larger mind** in its window fetches a language model for free answers, if you want one: 1.1 GB, 4 GB of memory for the machine. It runs on your computer too, and it can be wrong.

It **learns**, and only on this computer. Press Right or Wrong under an answer, or tell it what is right. In the terminal: `ask --right`, `ask --wrong WHAT IS RIGHT`, `ask remember that my server is 192.168.1.20`, `ask --study` for the help of your programs, `ask --learned` to see all of it, `ask --forget` to take it away.

## Make it yours

Settings, **Style** has four whole looks: Vatra, Dock, Centred and Island. Below them every part can be changed by itself, and **Your own** keeps the mix or puts it into a file for another computer. In the terminal: `vatra style use Dock`, `vatra style keep NAME`, `vatra style out NAME`.

## Security

Settings, **Security**. The firewall is on from the start. A program in a box (`box COMMAND`, or a right click on it) sees neither your files nor the screen. The folder Private is encrypted with a password of its own. **Check now** looks at all of it and says what helps. See `KNOWN-LIMITS.md` for what this does not do.

## Together with Windows

In the menu of the VirtualBox window: *Devices, Shared Clipboard, Bidirectional* for copy and paste, *Devices, Shared Folders* for folders (tick *Auto-mount*, they appear in Files). Do not install the Guest Additions, Vatra has what it needs.

## Programs

The **Store** finds, gets, opens, renews and removes programs. Everything it does is also in the terminal:

| | |
|---|---|
| `orb find image` | look for a program |
| `orb info gimp` | what it is, how large, what it needs |
| `sudo orb add gimp` | get it. It can be used at once |
| `sudo orb add firefox` | Firefox, straight from Mozilla |
| `sudo orb remove gimp` | take it away |
| `orb updates`, `sudo orb upgrade` | what is newer, and get it |
| `orb history`, `sudo orb back --now` | every change, and one step back |

They come from the Ubuntu 24.04 archive. The list is checked against Ubuntu's signature, every file against the list, and a program with its parts becomes one read-only package. This is not `apt`, and most programs of the archive have not been tried on Vatra.

## Keys

| | |
|---|---|
| Super (Windows key) | launcher: programs, settings, sums |
| Super Enter, Super E | terminal, files |
| Super Tab, Alt Tab | all workspaces, change between windows |
| Super 1 to 9 | workspace. With Shift: take the window along |
| Super N, M, F, Q | minimize, maximize, whole screen, close |
| Super Ctrl left and right | left half, right half |
| Super V, Super G | let the window float, next layout |
| Super D, Super A | show the desktop; calendar, sound and messages |
| Super and drag | move a window. With the right button: resize |
| Super Z, or rest on the maximize button | choose a place for the window |
| Super Shift C, Super Shift N, Super and the full stop | calendar, notes, emoji and signs |
| Space in Files | look inside a file |
| Super L, Super Escape | lock, power |
| Super /, Super Shift V | ask the assistant; what was copied before |
| Print, Shift Print | picture of the screen, of a part |

All of them can be changed in Settings, Shortcuts, also all at once: like Windows or like macOS. The settings are one text file, `~/.config/orbit/settings`.

## Names that stayed

The commands (`orb`, `orbit-password`), the user `orbit`, the folder `~/.config/orbit` and the disk labels `ORBIT` and `ORBIT-DATA` keep the names of the first versions, so that old disks go on working.

## Build it

Ubuntu 24.04 as root, about 10 GB: the packages named at the top of `build.py`, a kernel tree in `kernel/` with `orbit.config`, then `python3 build.py`. `g.py` and the scripts beside it are the tests: they start the ISO in QEMU, press keys, move the mouse and compare.

Own work: init and package system (Rust), desktop and all programs named Vatra (C), Fillo, the mark, icons, pictures. From others: Linux 6.8, wlroots, cairo, pango, PulseAudio, foot, bash, busybox, GRUB, the fonts Familjen Grotesk and JetBrains Mono, and the libraries of Ubuntu 24.04, each under its own licence. The texts are in `/usr/share/orbit/licences`; the sources of all of them are in the Ubuntu 24.04 archive and at kernel.org.
