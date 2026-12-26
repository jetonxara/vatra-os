# What Vatra OS 0.7 cannot do, and what nobody has checked

**Not checked by us.**

- Any real computer. Everything was tested in virtual machines.

**Good to know about the language model.** It is a small one and often wrong. On the machine it was tried on (an i9 under VirtualBox) it writes 10 to 16 words a second. The handbook does not need it.

**Not there.**

- Wi-Fi, Bluetooth, printing, webcams, 3D graphics. The processor draws everything, so films and games are not what this is for.
- Suspend and battery display. Meant for virtual and desktop machines.
- Languages other than English. 30 keyboard layouts are there, input methods for Chinese, Japanese and Korean are not.
- One person per computer. There are no accounts to choose from.
- Several screens: windows go to one of them, there are no settings for the others.
- Accounts for mail, calendars that are shared, a cloud: Vatra has none of its own.
- Timers are forgotten when the computer is turned off. Reminders are not.
- Screen reader and magnifier. Text size, contrast and full use by keyboard are there.

**Good to know.**

- The disk is **not encrypted**. The password locks the screen and is asked before the system changes. Who takes the disk out can read it, except for the private folder (Settings, Security).
- What was deleted can leave traces on a disk, most of all on an SSD. The private folder is for what nobody may find.
- A program in a box is kept from files, screen, clipboard and other programs. It still shares the kernel with everything else. It is a strong wall, not a separate computer.
- The assistant learns which answer fits, what it is told and what programs say about themselves. The language model itself is not retrained: that needs far more than one computer.
- Shadows cost some speed on a slow machine. The styles Dock, Centred and Island have them on.
- Without a password, sudo does not ask either. Set one in Settings, System.
- Vatra takes a whole disk. It cannot live beside Windows on one disk. Secure Boot has to be off.
- Security fixes for the kernel and the basic libraries come only with an update of Vatra. They are not automatic: somebody has to build and publish one.
- Updates are signed. The packages on the ISO itself are only compared with a list of fingerprints without a signature. Compare the ISO with `SHA256SUMS`.
- Most programs of the Ubuntu archive were never tried here. Those that need systemd, snap, a system service or 3D will not work.
- A program opened from Vatra keeps the theme it started with.
- The scale (100 to 200 %) counts for Vatra and its own programs, and for the letters of GTK and Qt programs that are started afterwards. Old X11 programs keep their size.
