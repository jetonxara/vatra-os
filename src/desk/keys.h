/* ---------- shortcuts ---------- */
enum { DO_TERMINAL, DO_FIND, DO_SETTINGS, DO_CLOSE, DO_FULL, DO_FLOAT, DO_LAYOUT, DO_NEXT, DO_PREV, DO_SWAP_NEXT, DO_SWAP_PREV, DO_WIDER, DO_NARROWER, DO_NEXT_SPACE, DO_PREV_SPACE, DO_KEYBOARD, DO_PICTURE, DO_LOCK, DO_LOUDER, DO_QUIETER, DO_MUTE, DO_MIN, DO_MAX, DO_LEFT, DO_RIGHT, DO_DESKTOP, DO_AREA, DO_FILES, DO_SIDE, DO_POWER, DO_OVERVIEW, DO_ASK, DO_CLIPS, DO_SIGNS, DO_NOTES, DO_BOARD, DO_MONITOR, DO_DAYS, ACTIONS };
struct shortcut { const char *key, *name, *first; char now[48]; uint32_t mods; xkb_keysym_t sym; };
static struct shortcut keys[ACTIONS] = {
	{"terminal", "Terminal", "Super+Return"}, {"find", "Find and open", "Super+space"}, {"settings", "Settings", "Super+comma"}, {"close", "Close the window", "Super+q"}, {"full", "Whole screen", "Super+f"}, {"float", "Let the window float", "Super+v"},
	{"layout", "Next layout", "Super+g"}, {"next", "Next window", "Super+Right"}, {"previous", "Previous window", "Super+Left"}, {"swap-next", "Move the window on", "Super+Shift+Right"}, {"swap-previous", "Move the window back", "Super+Shift+Left"},
	{"wider", "Wider", "Super+equal"}, {"narrower", "Narrower", "Super+minus"}, {"next-space", "Next workspace", "Super+Down"}, {"previous-space", "Previous workspace", "Super+Up"}, {"keyboard", "Other keyboard layout", "Super+k"},
	{"picture", "Picture of the screen", "Print"}, {"lock", "Lock", "Super+l"}, {"louder", "Louder", "XF86AudioRaiseVolume"}, {"quieter", "Quieter", "XF86AudioLowerVolume"}, {"mute", "Sound off and on", "XF86AudioMute"},
	{"minimize", "Minimize", "Super+n"}, {"maximize", "Maximize and restore", "Super+m"}, {"left-half", "Left half", "Super+Ctrl+Left"}, {"right-half", "Right half", "Super+Ctrl+Right"}, {"desktop", "Show the desktop", "Super+d"}, {"area", "Picture of an area", "Shift+Print"}, {"files", "Files", "Super+e"}, {"panel", "Calendar, sound and messages", "Super+a"}, {"power", "Turn off or restart", "Super+Escape"}, {"overview", "All workspaces", "Super+Tab"}, {"ask", "Ask the assistant", "Super+slash"}, {"clips", "What was copied before", "Super+Shift+v"}, {"signs", "Emoji and signs", "Super+period"}, {"notes", "Notes", "Super+Shift+n"}, {"board", "A place for the window", "Super+z"}, {"monitor", "Monitor", "Ctrl+Shift+Escape"}, {"days", "Calendar", "Super+Shift+c"},
};
static struct { char key[48], run[256]; uint32_t mods; xkb_keysym_t sym; } own[48]; static int owns;
static bool read_combo(const char *t, uint32_t *mods, xkb_keysym_t *sym) {
	char b[48]; snprintf(b, sizeof b, "%s", t); *mods = 0; *sym = 0;
	for (char *p = b, *e; p; p = e) {
		e = p[0] == '+' && !p[1] ? NULL : strchr(p, '+'); if (e) *e++ = 0;
		if (!strcasecmp(p, "super")) *mods |= WLR_MODIFIER_LOGO; else if (!strcasecmp(p, "shift")) *mods |= WLR_MODIFIER_SHIFT; else if (!strcasecmp(p, "ctrl")) *mods |= WLR_MODIFIER_CTRL; else if (!strcasecmp(p, "alt")) *mods |= WLR_MODIFIER_ALT;
		else *sym = xkb_keysym_to_lower(xkb_keysym_from_name(p, XKB_KEYSYM_CASE_INSENSITIVE));
	}
	return *sym != 0;
}

