# Vatra OS 0.7

## Update 4

**Repaired**

- A program that was opened while Settings was open came up underneath it, and the keyboard stayed with Settings. A terminal then looked empty and took no keys, because its first line was covered. Now Settings closes as soon as a window opens, is called from the bar or is clicked.
- The bar went on marking the program from before after a click into another window.
- The icons of Notes, Calendar and Signs were not drawn to the end.

## Update 3

**Styles.** Settings, Style changes the whole desktop with one click: Vatra as it was, Dock (a slim bar with a dock below, whose signs grow under the mouse), Centred (programs in the middle of a bar at the bottom) and Island (a bar that floats). Every part can also be changed by itself: height and shape of the bar, how solid it is, the side and the drawing of the window buttons, round corners, shadows, height of the titles, the launcher at the side or in the middle, size and hiding of the dock, and four tones for the surfaces. A mix of one's own can be kept, put into a file and used on another computer.

**The assistant learns.** Under each answer stand Right and Wrong, and it trains on that at once: a small ranker over the words of the question, in a fraction of a second. Tell it what is right and it keeps the answer. "Remember that my server is 192.168.1.20" is used later, also by the language model. It reads the help of the programs on the computer, in a box without files and network, and answers questions about their options. Learned shows all of it and deletes what is not wanted. Nothing leaves the computer. The weights of the language model are not changed.

**Security.** A page of its own. The firewall is on from the start and lets nobody in. Every wrong password makes the next answer take longer. Programs can run in a box: no files, no screen, no clipboard, and the internet only if allowed. A private folder is encrypted with a password of its own (gocryptfs) and closes when the screen locks. A check looks at all of it, at what listens, at updates and at the files of the system. Five programs of Ubuntu that could act with all rights without needing to do not any more.

**Calendar, notes, signs.** Reminders written as one says them, which survive a restart. Birthdays. Commands at a set time. Notes that save themselves. 1870 emoji and signs with Super and the full stop.

**Windows.** Rest on the maximize button, or Super and Z, for a board of places. Quarters by dragging into a corner of the screen. Pictures of the windows over the bar, in Alt Tab and in the overview. Something can happen when the mouse is pushed into a corner. Shortcuts as in Windows or macOS, all at once. Super as Ctrl for people from a Mac.

**Files and pictures.** Space looks inside a file. Pictures can be drawn on, cut, and have parts hidden. A picture of the screen is also in the clipboard. Copies of all files go to another disk or a folder of Windows, by hand or every evening, and come back whole or one by one. The launcher shows files used last and converts units.

**The terminal.** Ctrl R and Ctrl T search while you type. The prompt shows the branch of a git project. fzf, ripgrep, jq, tmux and tree are inside.

**Help.** Check this computer looks for what is wrong and offers what helps. Quiet hours.

**Repaired**

- Shared folders of VirtualBox did not open by themselves on a real computer.
- The language model wrote one word in ten seconds with six processors. Its threads waited for each other. Now 10 to 16 words a second on the same machine.
- Ctrl V in the terminal pasted nothing.
- A script from the language model came apart into single lines. It stays whole now and opens in the Editor.
- The clock was wrong after a restart from inside VirtualBox, and after the computer around it had slept. It now follows the clock of that computer.
- A program that hangs can no longer keep Vatra from restarting or turning off.
- Times in the Timeline were those of Greenwich.
- Files said "Today" to things of last night, and showed a disc in an empty drive.
- The start waited 12 seconds for disks that VirtualBox does not have.
- A single timer or reminder was lost when the computer was turned off.

## Update 2

**Ask.** An assistant inside Vatra: Super and /, the launcher, or `ask` in the terminal. It answers from a handbook of 127 subjects and 120 commands that is part of the system, looks at this computer ("what is my ip"), explains a whole command line, and warns of dangerous ones. It can also act: timers and reminders, dark and light, sound, opening programs. A command it shows is put into a terminal, but only runs when you press Enter. Nothing leaves the computer. Whoever wants free answers can fetch a language model (Qwen2.5 1.5B, 1.1 GB, Apache 2.0), which also runs only on this computer.

**Everything can be changed from inside.** New in Settings: shortcuts of your own, all fonts, any accent colour, how the wallpaper fills the screen, size of the pointer, left-handed mouse, speed of the wheel, Caps Lock, number keys, warm light in the evening, volume of every program and microphone, fixed address and name servers, what opens what, programs that start with the desktop, services, the clock, what the power button does, where updates come from, and copies of all settings with a way back. The Editor can save files under /etc, and they stay after a restart.

**Repaired**

- The pointer disappeared at the edges and corners of windows, at the divider and while drawing a frame. The desktop had never loaded its own pointers.
- At 150 % the pointer was only a few dots.
- On a large screen everything was tiny. The size now chooses itself, and follows when the window of VirtualBox changes.
- Floating windows vanished behind the others. Calculator, Monitor, Help and Time zone filled the whole screen.
- Welcome cut its own words when a larger size was chosen.
- The power button and "Shut Down" of VirtualBox did nothing. Vatra now asks, a second press turns off.
- Programs could not open links and files in each other.
- A line deleted from the settings file did not bring the usual back.

**New besides.** The launcher finds your files and folders. Super Shift V shows what was copied before. Files packs and unpacks zip and tar. zip, unzip, ssh, wget, nano, rsync, diff and lsusb are inside. A command that does not exist says where it could come from, Tab completes orb. Shared folders of VirtualBox and copy and paste with Windows are built in.

## Update 1

- **Vatra updates itself.** The Store, Renew, shows a new update of 0.7, fetches only what changed and puts it in place. Files, settings and added programs stay, and the Timeline goes back. Every update must carry the signature of Vatra.
- The Store says why something cannot be fetched: no network card, no cable, no address, or the place cannot be reached.
- The sound sign no longer stays away on fast computers.
- An installed Vatra that had never been started was not brought up to date by a newer ISO. It is now.
- The screen following the window was seen working in a real VirtualBox 7.2.

**A face of its own.** A mark (a hearth that is also a V, with an ember in it), a wordmark, charcoal and ember colours, an icon set, seven new wallpapers, and one look from the start menu over the splash, the desktop, the lock and the installer to the About window.

**Windows.** Minimize, maximize, restore and close, double click on the title, drag to move, pull any edge or corner, also when windows overlap. Snap to halves and to the whole screen. Alt Tab, show the desktop, a menu on every title. Tiling is still there, floating windows live beside it, and the first start asks which you like.

**The bar** shows pinned and running programs, minimized ones too. A side panel holds calendar, sound, brightness, network and messages with buttons that work. An overview shows all workspaces.

**The screen** is made to follow the window of VirtualBox. Every size that works is listed, a new one is on trial for 15 seconds. Everything of Vatra scales from 100 to 200 %.

**Programs of our own:** Files (with trash, undo, search, thumbnails, USB sticks), Editor, Images, Calculator, Monitor, Store, Install, Help. All of them together take 0.3 MB.

**The Store** searches the signed Ubuntu archive, shows what a program needs, gets it with progress and a way to stop, and removes and renews it. The Timeline shows every change and goes back to any of them.

**The installer** shows what is on every disk, never writes without a clear yes, and brings an installed 0.6 up to date with everything in it.

**Repaired since 0.6**

- Real sound cards started silent and the desktop said there was none.
- Browsers and editors could not read old encodings: the tables were missing.
- Trying a newer ISO left an entry in the history of the installed system.

**In the terminal:** `orb updates`, `orb info`, several names after `orb add`, and room on the disk is checked before anything is fetched.

Everything 0.6 could do is still there, also the terminal tools micro, btop and nnn, and Fillo.
