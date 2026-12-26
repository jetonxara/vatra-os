/* ---------- settings ---------- */
enum { R_TITLE, R_PICK, R_FLAG, R_SLIDE, R_STEP, R_COLOR, R_WALL, R_KEY, R_DO, R_TEXT, R_LOOKS };
struct row { int kind; char name[72], note[110]; int *num; char *str; const char *const *names, *const *codes; const int *vals; int n, lo, hi, step; char run[300], label[64]; int id; bool sure; };
static struct row row[150]; static int rown, page, picked = -1, catching = -1, scroll, tall, armed = -1, sliding = -1; static struct { double x, y, w, h; int row, part; } spot[420]; static int spots;
static const char *const pages[] = {"Look", "Bar", "Windows", "Shortcuts", "Keyboard and mouse", "Screen", "Sound", "Network", "Programs", "Storage", "System", "Style", "Security"};
static const int page_order[] = {11, 0, 1, 2, 3, 4, 5, 6, 7, 12, 8, 9, 10}; static int page_next(int p, int by) { for (int i = 0; i < 13; i++) if (page_order[i] == p) return page_order[(i + by + 13) % 13]; return 0; }
#define PAGES 13
#define LSIDE 214
static double sheet_w(void) { return fmin(840, d.w / K); }
static const char *const kb_code[] = {"", "us(intl)", "al(plisi)", "de(nodeadkeys)", "us(dvorak)", "us(colemak)", "us", "al", "gb", "de", "it", "fr", "es", "gr", "mk", "me", "rs", "tr", "ro", "bg", "pl", "ch", "at", "se", "no", "dk", "nl", "be", "pt", "ua", "ru"}, *const kb_name[] = {"As the system says", "English, US with accents", "Albanian, Plisi", "German, no dead keys", "English, Dvorak", "English, Colemak", "English, US", "Albanian", "English, UK", "German", "Italian", "French", "Spanish", "Greek", "Macedonian", "Montenegrin", "Serbian", "Turkish", "Romanian", "Bulgarian", "Polish", "Swiss", "Austrian", "Swedish", "Norwegian", "Danish", "Dutch", "Belgian", "Portuguese", "Ukrainian", "Russian"};
#define KBS 31
static const char *kb_second[KBS];
static const char *const accents[] = {"e8582d", "f4a340", "c2452d", "3f9b6c", "1f9aa5", "3b7dd8", "8a63d2", "a8b3b6"};
static struct { char path[256]; cairo_surface_t *img; } thumb[24]; static int thumbs; static struct { int w, h; bool own; } sizes[48]; static int size_n;
static bool try_size(struct wlr_output *w, int ww, int hh, bool real); static void size_trial(const char *);

static struct row *add(int kind, const char *name, const char *note) { struct row *r = &row[rown < 149 ? rown++ : 149]; memset(r, 0, sizeof *r); r->kind = kind; snprintf(r->name, 72, "%s", name); snprintf(r->note, 110, "%s", note); return r; }
static void flag(const char *name, const char *note, int *at) { add(R_FLAG, name, note)->num = at; }
static void slide(const char *name, const char *note, int *at, int lo, int hi, int step) { struct row *r = add(R_SLIDE, name, note); r->num = at; r->lo = lo; r->hi = hi; r->step = step; }
static void choose(const char *name, const char *note, int *at, const char *const *names, int n) { struct row *r = add(R_PICK, name, note); r->num = at; r->names = names; r->n = n; }
static void pick_of(const char *name, const char *note, int *at, const char *const *names, const int *vals, int n) { struct row *r = add(R_PICK, name, note); r->num = at; r->names = names; r->vals = vals; r->n = n; }
static void step(const char *name, const char *note, char *at, const char *const *names, const char *const *codes, int n) { struct row *r = add(R_STEP, name, note); r->str = at; r->names = names; r->codes = codes; r->n = n; }
static void run_row(const char *name, const char *note, const char *label, bool sure, const char *cmd) { struct row *r = add(R_DO, name, note); snprintf(r->label, 64, "%s", label); snprintf(r->run, 300, "%s", cmd); r->sure = sure; }
static int ours_first(const struct dirent **a, const struct dirent **b) { bool x = isdigit((unsigned char)(*a)->d_name[0]), y = isdigit((unsigned char)(*b)->d_name[0]); return x != y ? x - y : alphasort(a, b); }
static int find_thumbs(const char *dir, const char *prefix, bool small) {
	struct dirent **q; int n = scandir(dir, &q, NULL, ours_first);
	for (int i = 0; i < n; i++) { if (is_picture(q[i]->d_name) && thumbs < 24) { char p[600]; snprintf(p, sizeof p, small ? "%s/.small/%s" : "%s/%s", dir, q[i]->d_name); cairo_surface_t *full = picture(p); double w = cairo_image_surface_get_width(full), h = cairo_image_surface_get_height(full);
			if (cairo_surface_status(full) == CAIRO_STATUS_SUCCESS && w > 0 && h > 0) { snprintf(thumb[thumbs].path, 256, "%.120s%.130s", prefix, q[i]->d_name); cairo_surface_t *t = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 360, 226); cairo_t *cr = cairo_create(t); double k = fmax(360 / w, 226 / h); cairo_translate(cr, (360 - w * k) / 2, (226 - h * k) / 2); cairo_scale(cr, k, k); cairo_set_source_surface(cr, full, 0, 0); cairo_paint(cr); cairo_destroy(cr); thumb[thumbs++].img = t; }
			cairo_surface_destroy(full); } free(q[i]); }
	if (n >= 0) free(q); return n;
}
static void lines_of(const char *cmd, void (*each)(char *)) { FILE *f = popen(cmd, "r"); char b[300]; if (!f) return; while (fgets(b, 300, f)) { b[strcspn(b, "\n")] = 0; each(b); } pclose(f); }
static void one_package(char *l) {
	char n[64], v[40], z[24], u[8]; if (sscanf(l, "%63s %39s %23s %7s", n, v, z, u) != 4 || strlen(l) < 40 || strstr(l, " in all.")) return; static const char *own_[] = {"base", "core", "hardware", "desktop", "fillo", "tools", "sound", "mind"}; for (int i = 0; i < 8; i++) if (!strcmp(n, own_[i])) return;
	char note[110], cmd[300]; snprintf(note, 110, "%s, %s %s", v, z, u); snprintf(cmd, 300, "vatra store show '%s'", n); run_row(n, note, "Show", false, cmd);
}
static void one_line(char *l) { char *v = strchr(l, '\t'); if (!v) return; *v++ = 0; struct row *r = add(R_TEXT, l, ""); snprintf(r->label, sizeof r->label, "%s", v); }
static void find_sizes(void) { // asks the driver about every size, nothing is listed that it does not accept
	static int for_w; static double at; if (size_n && seconds() - at < 30 && for_w == d.w) return; at = seconds(); for_w = d.w; size_n = 0; if (wl_list_empty(&d.outputs)) return; struct output *q = wl_container_of(d.outputs.prev, q, link); struct wlr_output_mode *m;
	static const int usual[][2] = {{1024, 768}, {1280, 720}, {1280, 800}, {1366, 768}, {1440, 900}, {1600, 900}, {1600, 1200}, {1680, 1050}, {1920, 1080}, {1920, 1200}, {2256, 1504}, {2560, 1440}, {2560, 1600}, {2880, 1800}, {3840, 2160}};
	for (int pass = 0; pass < 2; pass++) { int n = 0; struct { int w, h; } all[200]; if (!pass) { wl_list_for_each(m, &q->out->modes, link) if (n < 200) { all[n].w = m->width; all[n++].h = m->height; } } else for (; n < 15; n++) { all[n].w = usual[n][0]; all[n].h = usual[n][1]; }
		for (int i = 0; i < n && size_n < 47; i++) { bool had = all[i].w < 800 || all[i].h < 600 || ((all[i].w & 7) && all[i].w != 1366); for (int k = 0; k < size_n; k++) had |= sizes[k].w == all[i].w && sizes[k].h == all[i].h; if (had || (pass && !try_size(q->out, all[i].w, all[i].h, false))) continue; int k = size_n++; while (k > 0 && (long)sizes[k - 1].w * sizes[k - 1].h > (long)all[i].w * all[i].h) { sizes[k] = sizes[k - 1]; k--; } sizes[k].w = all[i].w; sizes[k].h = all[i].h; sizes[k].own = pass; } }
}
static void security_page(void);
static void build(void) {
	rown = 0; for (int i = 0; i < KBS; i++) kb_second[i] = i ? kb_name[i] : "None"; static const char *const themes[] = {"Light", "Dark"}, *const motions[] = {"None", "Calm", "Quick"}, *const heads[] = {"Full", "Thin line"}, *const lows[] = {"Top", "Bottom"}, *const starts[] = {"Monday", "Sunday"}, *const names_[] = {"Signs", "Signs and titles"}, *const clocks[] = {"12 hours", "24 hours"}, *const terms[] = {"Dark", "Light", "As the theme", "My foot.ini"}, *const zooms[] = {"Automatic", "100", "125", "150", "175", "200"}, *const fits[] = {"Filled", "Whole", "Stretched", "As it is", "Tiled"}, *const hands[] = {"Right hand", "Left hand"}, *const capss[] = {"Caps Lock", "Ctrl", "Escape", "Nothing"}, *const powers[] = {"Ask", "Turn off", "Lock", "Nothing"}; static const int zoom[] = {0, 100, 125, 150, 175, 200}; char now_[72];
	switch (page) {
	case 11: {
		static const char *const styles_[] = {"Wide", "Dock", "Centred", "Island"}, *const sides[] = {"Right", "Left"}, *const shapes[] = {"Signs", "Dots"}, *const wheres[] = {"At the side", "In the middle"}, *const tones_[] = {"Vatra", "Warm", "Cool", "Plain"};
		add(R_LOOKS, "", ""); add(R_TITLE, "Your own", "everything of the look in one file"); { char p[340]; look_dir(p); struct dirent **q; int n = scandir(p, &q, NULL, alphasort); for (int i = 0; i < n; i++) { if (look_name_ok(q[i]->d_name) && rown < 60) { char c[120]; snprintf(c, 120, ":look %.60s", q[i]->d_name); run_row(q[i]->d_name, "", "Use", false, c); } free(q[i]); } if (n >= 0) free(q); } run_row("Keep the look you have now", "or carry it to another computer, or bring one", "Open", false, "vatra style");
		add(R_TITLE, "The bar", ""); choose("Shape", "", &o.style, styles_, 4); if (o.style != S_DOCK_) choose("Place", "", &o.bar_low, lows, 2); slide("Height", "", &o.bar_h, 28, 64, 2); slide("How solid", "the picture shines through", &o.solid, 40, 100, 2); flag("Workspaces", "", &o.bar_spaces); if (o.style == S_DOCK_) flag("Clock in the middle", "", &o.clock_mid);
		if (o.style == S_DOCK_) { add(R_TITLE, "The dock", ""); slide("Size", "", &o.dock_size, 30, 80, 2); flag("Grows under the mouse", "", &o.grow); flag("Hides itself", "push the mouse against the lower edge", &o.hide); }
		add(R_TITLE, "Windows", ""); choose("Buttons", "", &o.btn_left, sides, 2); choose("Drawn as", "", &o.dots, shapes, 2); slide("Height of the title", "", &o.title_h, 26, 48, 2); slide("Round corners", "0 is square", &o.round, 0, 18, 1); flag("Shadows", "", &o.shadow); flag("Coloured line on the active window", "", &o.line);
		add(R_TITLE, "More", "the rest is under Look, Bar and Windows"); choose("The launcher opens", "", &o.launch, wheres, 2); choose("Tone of the surfaces", "programs follow when they start", &o.tone, tones_, 4); break; }
	case 12: security_page(); break;
	case 0:
		choose("Theme", "programs follow when they start", &o.theme, themes, 2); add(R_COLOR, "Accent", "")->str = o.accent; run_row("Another accent", "any colour you like", "Choose", false, "vatra colour"); add(R_WALL, "Wallpaper", "from any folder: right click on it in Files")->str = o.wall; choose("The picture is", "", &o.fit, fits, 5);
		choose("Motion", "", &o.motion, motions, 3); snprintf(now_, 72, "now %s", o.font); run_row("Letters", now_, "Choose", false, "vatra font"); slide("Size of the pointer", "", &o.cursor, 16, 64, 4);
		run_row("Light on this computer", "no motion, solid windows, a plain background", "Set", false, ":light"); add(R_TITLE, "Terminal", ""); choose("Colours", "for the next one you open", &o.term, terms, 4); snprintf(now_, 72, "now %s", o.mono); run_row("Letters of the terminal", now_, "Choose", false, "vatra font terminal"); slide("Letter size", "", &o.term_size, 6, 28, 1); slide("How solid", "", &o.term_alpha, 40, 100, 5); break;
	case 1:
		choose("Place", "", &o.bar_low, lows, 2); choose("Clock", "", &o.clock24, clocks, 2); flag("Seconds", "", &o.seconds); flag("Date", "", &o.date); choose("The week starts on", "", &o.day, starts, 2);
		add(R_TITLE, "Shown in the bar", ""); flag("Programs", "a right click keeps one there", &o.tasks); choose("They show", "", &o.titles, names_, 2); flag("Title of the active window", "", &o.bar_title); flag("Layout", "a click changes it", &o.bar_layout); flag("Network", "", &o.bar_net); flag("Sound", "turn the wheel over it", &o.bar_sound); flag("Quiet", "messages wait in the panel", &o.quiet); flag("Processor", "", &o.bar_cpu); flag("Memory", "", &o.bar_mem); flag("Pictures of the windows", "over the bar, with Alt Tab and in the overview", &o.previews); add(R_TITLE, "Quiet hours", "reminders come all the same"); slide("From", "the same hour in both turns them off", &o.quiet_from, 0, 23, 1); slide("To", "o'clock", &o.quiet_to, 0, 23, 1); break;
	case 2: {
		struct row *r = add(R_PICK, "On this workspace", ""); r->num = &d.how[d.now]; r->names = layout_names; r->n = LAYOUTS; r->id = 1; choose("On new workspaces", "at the next start", &o.layout, layout_names, LAYOUTS); slide("Room between windows", "", &o.gap, 0, 60, 2); choose("Title bars", "", &o.head, heads, 2); flag("Coloured line on the active window", "", &o.line); flag("The mouse alone chooses the window", "without a click", &o.follow); slide("Workspaces", "", &o.spaces, 1, 9, 1); flag("Small tools keep their own size", "calculator, monitor, help and such", &o.small); add(R_TITLE, "Corners of the screen", "push the mouse into one"); step("Top left", "", o.corner[0], corner_names, corner_codes, 8); step("Top right", "", o.corner[1], corner_names, corner_codes, 8); step("Bottom left", "", o.corner[2], corner_names, corner_codes, 8); step("Bottom right", "", o.corner[3], corner_names, corner_codes, 8);
		add(R_TITLE, "Good to know", ""); add(R_TEXT, "Pull an edge of a window", "makes it larger or smaller, and lets it float"); add(R_TEXT, "Hold Super and drag", "moves a window from anywhere"); add(R_TEXT, "Hold Super and drag with the right button", "makes it larger or smaller"); add(R_TEXT, "Rest on the maximize button", "shows places to choose from"); add(R_TEXT, "Drag to an edge or a corner in the layout Free", "fills that half or quarter, or everything at the top"); break; }
	case 3:
		like_now = like_which(); choose("Shortcuts like", "sets them all, each can still be changed", &like_now, like_names, 3); flag("Super works like Ctrl too", "Super C copies, Super V pastes, as on a Mac", &o.cmdkeys); for (int i = 0; i < ACTIONS; i++) add(R_KEY, keys[i].name, "")->id = i;
		add(R_TITLE, "Your own", owns ? "click, then press the keys. Backspace removes it" : ""); for (int i = 0; i < owns; i++) add(R_KEY, own[i].run, "")->id = ACTIONS + i; run_row("Another one", "opens a program or runs a command", "Add", false, "vatra bind");
		run_row("Edit the settings file", "~/.config/orbit/settings", "Open", false, "vatra edit ~/.config/orbit/settings"); break;
	case 4:
		step("Keyboard", "", o.keyboard, kb_name, kb_code, KBS); step("Second layout", "change with the shortcut", o.keyboard2, kb_second, kb_code, KBS); slide("Repeats per second", "", &o.repeat, 5, 80, 1); slide("Waits before repeating", "thousandths of a second", &o.delay, 150, 1000, 10);
		choose("The key Caps Lock is", "", &o.caps, capss, 4); flag("Number keys on at the start", "Num Lock", &o.numlock); add(R_TITLE, "Mouse and touchpad", ""); choose("The mouse is for the", "the buttons change sides", &o.left, hands, 2); slide("Wheel", "in percent", &o.wheel, 25, 400, 25); slide("Speed", "", &o.speed, -10, 10, 1); flag("Turn the wheel the other way", "the page follows your fingers", &o.natural); flag("Tap to click", "", &o.tap); break;
	case 5: {
		snprintf(now_, 72, o.size ? "in percent" : "now %d percent", o.scale); pick_of("Size of everything", now_, &o.size, zooms, zoom, 6); slide("Warm light", "less blue, easier for the eyes", &o.warm, 0, 60, 5); flag("Only in the evening", "from 19 to 7 o'clock", &o.warm_late); add(R_TITLE, "Sizes this screen accepts", "each is on trial for 15 seconds"); find_sizes(); char t[80], c[60]; bool auto_ = !*o.screen;
		if (auto_) snprintf(add(R_TEXT, "Automatic", d.fit_w ? "follows the window of the virtual machine" : "what the screen recommends")->label, 64, "in use, %d x %d", d.w, d.h); else run_row("Automatic", d.fit_w ? "follows the window of the virtual machine" : "what the screen recommends", "Use", false, ":size ");
		for (int i = 0; i < size_n; i++) { snprintf(t, 80, "%d x %d", sizes[i].w, sizes[i].h); snprintf(c, 60, "%dx%d", sizes[i].w, sizes[i].h); if (!strcmp(c, o.screen)) snprintf(add(R_TEXT, t, "")->label, 64, "in use"); else { char q[80]; snprintf(q, 80, ":size %s", c); run_row(t, "", "Try", false, q); } }
		add(R_TITLE, "Lock", ""); slide("Lock after minutes without use", "0 is never", &o.lock, 0, 60, 1); run_row("Lock now", "", "Lock", false, ":lock"); break; }
	case 6: {
		if (d.sound < 0) { add(R_TEXT, "No sound device answers", "in VirtualBox: Settings, Audio, Enable Audio"); break; } slide("Volume", "", &d.sound, 0, 100, 1); run_row(d.mute ? "Sound is off" : "Sound is on", "", d.mute ? "Turn on" : "Turn off", false, ":mute"); run_row("Listen", "a short tone", "Play", false, ":tone"); run_row("One by one", "every program, and the microphone", "Open", false, "vatra mixer"); add(R_TITLE, "Where it comes out", "");
		for (int i = 0; i < out_n; i++) if (!strcmp(outs[i][1], out_name)) snprintf(add(R_TEXT, outs[i][1], "")->label, 64, "in use"); else { char c[300]; snprintf(c, 300, ":out %.120s", outs[i][0]); run_row(outs[i][1], "", "Use", false, c); } break; }
	case 7:
		add(R_TEXT, d.net ? "Connected" : "Not connected", d.net ? "" : "plug in a cable, or look at the network of the virtual machine"); lines_of("for c in /sys/class/net/*; do n=${c##*/}; [ $n = lo ] && continue; [ -e $c/device ] || continue; printf 'Card\\t%s, %s\\n' $n \"$(cat $c/operstate)\"; ip -4 -o a show $n | awk '{print \"Address\\t\" $4}'; done; ip route | awk '/^default/{print \"Router\\t\" $3; exit}'; awk '/^nameserver/{print \"Names from\\t\" $2}' /etc/resolv.conf", one_line);
		run_row("Ask for an address again", "", "Restart", false, "vatra do 'Restart the network' orb restart network"); run_row("Address and name servers", "from the network, or by hand", "Change", false, "vatra network"); add(R_TITLE, "Not in this version", ""); add(R_TEXT, "Wi-Fi, Bluetooth and printing", "Vatra has no drivers and services for them yet"); break;
	case 8:
		run_row("Store", "find, get, renew and remove programs", "Open", false, "vatra store"); run_row("Bring everything up to date", "Vatra and the programs you added", "Look", false, "vatra store updates"); flag("Say when Vatra has an update", "looks once after each start", &o.updates); flag("Remember what was copied", "until the computer is turned off", &o.clips); run_row("What opens what", "browser, pictures, text, music", "Choose", false, "vatra kinds"); run_row("Start with the desktop", "programs that open by themselves", "Choose", false, "vatra start"); run_row("Where updates come from", "", "Change", false, "vatra updates-from"); add(R_TITLE, "Added by you", ""); { int was = rown; lines_of("orb list 2>/dev/null", one_package); if (rown == was) add(R_TEXT, "Nothing yet", ""); } break;
	case 9:
		lines_of("df -h /run/orbit/data | awk 'NR==2{print \"Free\\t\" $4 \" of \" $2}'; du -sh /home 2>/dev/null | awk '{print \"Your files\\t\" $1}'; du -sh /run/orbit/data/orbit/store 2>/dev/null | awk '{print \"Programs, all generations\\t\" $1}'; grep -q ' /run/orbit/data tmpfs' /proc/mounts && printf 'Kept after turning off\\tno, Vatra runs from the medium\\n' || printf 'Kept after turning off\\tyes\\n'", one_line);
		run_row("Copies of your files", "by themselves, on another disk", "Open", false, "vatra copies"); run_row("Delete old generations", "keeps the one in use and the last good one", "Clean up", true, "vatra do 'Clean up' orb clean"); run_row("Disks and folders", "", "Files", false, "vatra files"); run_row("Install Vatra on a disk", "", "Start", false, "vatra install"); break;
	case 10: {
		struct utsname u; uname(&u); char t[110]; double mem = 0; char *b = slurp("/proc/meminfo"); if (b) sscanf(b, "MemTotal: %lf", &mem); free(b); snprintf(t, 110, "Linux %.40s, %.1f GB of memory", u.release, mem / 1048576); char v[72] = "Vatra OS"; b = slurp("/etc/os-release"); char *p = b ? strstr(b, "PRETTY_NAME=\"") : NULL; if (p) { p += 13; snprintf(v, 72, "%.*s", (int)strcspn(p, "\""), p); } free(b);
		run_row(v, t, "About", false, "vatra about"); run_row("Password", "for the lock and for changes to the system", "Set", false, "vatra password"); run_row("Time zone", "", "Change", false, "vatra zone"); run_row("Name of this computer", "", "Change", false, "vatra name"); run_row("Help", "shortcuts and first steps", "Open", false, "vatra help"); run_row("Check this computer", "finds what is wrong and says what helps", "Check", false, "vatra checkup"); run_row("Clock", "by hand or from the network", "Set", false, "vatra clock"); run_row("Services", "what runs behind the desktop", "Open", false, "vatra services"); choose("The power button", "of the computer or of VirtualBox", &o.power, powers, 4); run_row("All settings", "keep a copy, bring one back, begin anew", "Open", false, "vatra settings"); run_row("Turn off or restart", "", "Open", false, ":power");
		add(R_TITLE, "Generations", "every change is one, and each can come back"); run_row("The timeline", "what changed when, and the way back", "Open", false, "vatra store history"); add(R_TITLE, "Language", ""); add(R_TEXT, "English", "the only one in this version. Keyboards exist for 30 layouts"); break; }
	}
}
static const char *pretty(const char *t) { static char q[64]; const char *swap_[][2] = {{"Return", "Enter"}, {"space", "Space"}, {"comma", ","}, {"equal", "="}, {"minus", "-"}, {"XF86AudioRaiseVolume", "Louder key"}, {"XF86AudioLowerVolume", "Quieter key"}, {"XF86AudioMute", "Mute key"}}; const char *k = strrchr(t, '+'); k = k ? k + 1 : t; snprintf(q, 64, "%s", t); for (int i = 0; i < 8; i++) if (!strcmp(k, swap_[i][0])) snprintf(q + (k - t), 64 - (k - t), "%s", swap_[i][1]); if (strlen(k) == 1 && strlen(q) < 60) q[k - t] = toupper(*k); for (char *p = q; *p; p++) if (*p == '+' && p[1]) *p = ' '; return q; }
static const char *key_now(int id) { return id < ACTIONS ? keys[id].now : id - ACTIONS < owns ? own[id - ACTIONS].key : ""; }
static double looks_w(void) { return (sheet_w() - LSIDE - 60 - 36) / 4; }
static double row_h(struct row *r) { if (r->kind == R_LOOKS) return looks_w() * .66 + 50; if (r->kind == R_TITLE) return 58; if (r->kind == R_WALL) { double w = (sheet_w() - LSIDE - 60 - 24) / 3; return 46 + ((thumbs + 2) / 3) * (w * .628 + 12) + 8; } return *r->note && r->kind != R_WALL ? 58 : 50; }
static void at_spot(double x, double y, double w, double h, int r, int part) { if (spots < 420) { spot[spots].x = x; spot[spots].y = y; spot[spots].w = w; spot[spots].h = h; spot[spots].row = r; spot[spots++].part = part; } }
static int step_at(struct row *r) { for (int i = 0; i < r->n; i++) if (!strcmp(r->codes[i], r->str)) return i; return -1; }
static double button_(cairo_t *cr, double right, double y, const char *t, bool full, color c, int r, int part) { cairo_save(cr); cairo_surface_t *q = cairo_image_surface_create(CAIRO_FORMAT_A8, 1, 1); cairo_t *m = cairo_create(q); int w = text(m, t, 0, 0, 15, 620, 0, 0, ink, 1) + 26; cairo_destroy(m); cairo_surface_destroy(q); cairo_restore(cr); double x = right - w; if (full) box(cr, x, y - 16, w, 32, c, 1); else rim(cr, x, y - 16, w, 32, line, 1.5); text(cr, t, x + w / 2.0, y, 15, 620, 1, 0, full ? (c.r == hot.r && c.g == hot.g ? over_hot : paper) : ink, 1); at_spot(x, y - 16, w, 32, r, part); return x; }
static void look_draw(cairo_t *cr, int k, double x, double y, double w, double h) { // a small desktop, drawn as the style would be
	cairo_save(cr); cairo_translate(cr, x, y); cairo_rectangle(cr, 0, 0, w, h); cairo_clip(cr); int t = -1; for (int i = 0; i < thumbs; i++) if (!strcmp(thumb[i].path, o.wall)) t = i; if (t >= 0) { cairo_save(cr); double q = fmax(w / 360, h / 226); cairo_scale(cr, q, q); cairo_set_source_surface(cr, thumb[t].img, 0, 0); cairo_paint(cr); cairo_restore(cr); } else box(cr, 0, 0, w, h, shade, 1);
	double b = 9, r = k == 0 ? 0 : 4; struct { double x, y, w, h; } W[2] = {{5, b + 5, w * .58 - 7, h - b - 10}, {w * .58 + 2, b + 5, w * .42 - 7, h - b - 10}}; if (k == 1) { W[0].x = w * .1; W[0].y = 17; W[0].w = w * .52; W[0].h = h * .5; W[1].x = w * .42; W[1].y = h * .3; W[1].w = w * .48; W[1].h = h * .48; } if (k == 2) { W[0].x = w * .08; W[0].y = 8; W[0].w = w * .55; W[0].h = h * .58; W[1].x = w * .38; W[1].y = h * .22; W[1].w = w * .54; W[1].h = h * .58; } if (k == 3) for (int i = 0; i < 2; i++) { W[i].y += 6; W[i].h -= 6; }
	for (int i = 0; i < 2; i++) { if (r) { round_box(cr, W[i].x - 1, W[i].y + 1, W[i].w + 2, W[i].h + 2, r); fill(cr, (color){0, 0, 0}, .22); cairo_fill(cr); round_box(cr, W[i].x, W[i].y, W[i].w, W[i].h, r); } else cairo_rectangle(cr, W[i].x, W[i].y, W[i].w, W[i].h); fill(cr, paper, 1); cairo_fill(cr); if (!k && i == 0) box(cr, W[i].x, W[i].y, W[i].w, 1.5, hot, 1); box(cr, W[i].x, W[i].y + 8, W[i].w, 1, line, 1); for (int j = 0; j < 3; j++) { double q = k == 1 ? W[i].x + 6 + j * 6 : W[i].x + W[i].w - 6 - j * 6; if (k == 1 || k == 3) { cairo_new_path(cr); cairo_arc(cr, q, W[i].y + 4.5, 1.8, 0, 7); fill(cr, j ? soft : hot, 1); cairo_fill(cr); } else box(cr, q - 1.5, W[i].y + 4, 3, 1.5, soft, 1); } for (int j = 0; j < 3; j++) box(cr, W[i].x + 6, W[i].y + 14 + j * 7, (W[i].w - 12) * (j == 1 ? .6 : .9), 2.5, line, 1); }
	if (k == 0) box(cr, 0, 0, w, b, paper, 1); else if (k == 1) { box(cr, 0, 0, w, 7, paper, 1); round_box(cr, w * .26, h - 17, w * .48, 14, 4); fill(cr, paper, 1); cairo_fill(cr); } else if (k == 2) box(cr, 0, h - 12, w, 12, paper, 1); else { round_box(cr, 5, 4, w - 10, b + 2, 4); fill(cr, paper, 1); cairo_fill(cr); }
	int n = k == 1 ? 6 : 5; double z = k == 1 ? 7 : 5, s0 = k == 1 ? w / 2 - n * 4.7 : k == 2 ? w / 2 - n * 4.5 : 28, yy = k == 0 ? 2 : k == 1 ? h - 13.5 : k == 2 ? h - 8.5 : 7; static const char *const c_[] = {"e8582d", "3b74c4", "17343c", "3f7d5c", "7a5cc2", "d98a2b"}; for (int i = 0; i < n; i++) box(cr, s0 + i * (k == 1 ? 9.5 : 9), yy, z, z, hex(c_[i]), 1); if (k != 2 && k != 1) box(cr, k ? 9 : 4, yy, 14, 5, ink, .8); box(cr, w - (k == 3 ? 24 : 18), k == 1 ? 2 : yy + 1, 13, 3, ink, .7); cairo_restore(cr);
}
static void draw_sheet(void) {
	double W = sheet_w(), H = (d.h - BAR) / K, L = LSIDE + 34, Rr = W - 30; struct canvas *c = canvas_new(px(W), d.h - BAR); cairo_t *cr = pen(c); spots = 0;
	fill(cr, paper, 1); cairo_paint(cr); box(cr, 0, 0, LSIDE, H, shade, 1); box(cr, W - 1, 0, 1, H, line, 1);
	double ph = fmin(44, (H - 34) / PAGES); for (int k_ = 0; k_ < PAGES; k_++) { int i = page_order[k_]; double y = 18 + k_ * ph; if (i == page) box(cr, 0, y, LSIDE, ph, ink, 1); text(cr, pages[i], 26, y + ph / 2, 17, i == page ? 680 : 580, 0, LSIDE - 34, i == page ? paper : ink, 1); at_spot(0, y, LSIDE, ph, -1, i); }
	cairo_save(cr); cairo_rectangle(cr, LSIDE, 0, W - LSIDE - 1, H); cairo_clip(cr);
	double y = 104 - scroll; text(cr, pages[page], L - 1, 58 - scroll, 38, 700, 0, 0, ink, 1);
	for (int i = 0; i < rown; i++) {
		struct row *r = &row[i]; double h = row_h(r), m = y + h / 2; if (y > H || y + h < 0) { y += h; continue; }
		if (r->kind == R_TITLE) { text(cr, r->name, L, y + 36, 21, 700, 0, 0, ink, 1); if (*r->note) text(cr, r->note, Rr, y + 38, 14.5, 480, 2, 0, soft, 1); y += h; continue; }
		if (i == picked) box(cr, LSIDE, y + 6, 4, h - 12, hot, 1); at_spot(LSIDE, y, W - LSIDE, h, i, 100);
		if (r->kind == R_WALL) {
			text(cr, r->name, L, y + 22, 17, 620, 0, 0, ink, 1); text(cr, r->note, Rr, y + 23, 14.5, 480, 2, 0, soft, 1); double w = (Rr - L - 24) / 3, z = w * .628;
			for (int k = 0; k < thumbs; k++) { double x = L + k % 3 * (w + 12), q = y + 46 + k / 3 * (z + 12); cairo_save(cr); cairo_rectangle(cr, x, q, w, z); cairo_clip(cr); cairo_translate(cr, x, q); cairo_scale(cr, w / 360, z / 226); cairo_set_source_surface(cr, thumb[k].img, 0, 0); cairo_paint(cr); cairo_restore(cr); if (!strcmp(thumb[k].path, o.wall)) { rim(cr, x - 4, q - 4, w + 8, z + 8, hot, 3); } at_spot(x, q, w, z, i, k); }
			y += h; continue; }
		if (r->kind == R_LOOKS) { double w = looks_w(), z = w * .66; for (int k = 0; k < LOOKS; k++) { double x = L + k * (w + 12), q = y + 6; look_draw(cr, k, x, q, w, z); bool on = o.style == k; if (on) rim(cr, x - 4, q - 4, w + 8, z + 8, hot, 3); text(cr, look_names[k], x + w / 2, q + z + 20, 15.5, on ? 700 : 580, 1, 0, ink, 1); at_spot(x, q, w, z + 30, i, k); } y += h; continue; }
		double room_ = r->kind == R_PICK && r->n > 4 ? 180 : r->kind == R_PICK || r->kind == R_COLOR ? 220 : r->kind == R_SLIDE ? 250 : 330;
		text(cr, r->name, L, *r->note ? m - 10 : m, 17, 620, 0, r->kind == R_DO || r->kind == R_TEXT ? (int)(Rr - L - 130) : (int)room_, ink, 1); if (*r->note) text(cr, r->note, L, m + 11, 14, 480, 0, (int)(Rr - L - 130) > room_ && r->kind != R_DO && r->kind != R_TEXT && r->kind != R_FLAG ? (int)room_ : (int)(Rr - L - 130), soft, 1);
		switch (r->kind) {
		case R_FLAG: { double x = Rr - 46; bool on = *r->num; if (on) box(cr, x, m - 12, 46, 24, hot, 1); else rim(cr, x, m - 12, 46, 24, soft, 2); box(cr, on ? x + 26 : x + 5, m - 7, 15, 14, on ? over_hot : soft, 1); break; }
		case R_PICK: { double x = Rr; for (int k = r->n - 1; k >= 0; k--) x = button_(cr, x, m, r->names[k], *r->num == (r->vals ? r->vals[k] : k), ink, i, k) - 6; break; }
		case R_SLIDE: { char t[16]; snprintf(t, 16, "%d", *r->num); double x = Rr - 260, w = 200, f = (double)(*r->num - r->lo) / (r->hi - r->lo); text(cr, t, Rr, m, 17, 660, 2, 0, ink, 1); box(cr, x, m - 1.5, w, 3, line, 1); box(cr, x, m - 1.5, w * f, 3, hot, 1); box(cr, x + w * f - 6, m - 10, 12, 20, ink, 1); at_spot(x - 10, m - 18, w + 20, 36, i, 0); break; }
		case R_STEP: { int k = step_at(r); const char *t = k >= 0 ? r->names[k] : r->str; button_(cr, Rr, m, "›", false, ink, i, 1); text(cr, t, Rr - 130, m, 16, 640, 1, 180, ink, 1); button_(cr, Rr - 228, m, "‹", false, ink, i, 0); break; }
		case R_COLOR: for (int k = 0; k < 8; k++) { double x = Rr - 8 * 36 + k * 36 + 4; box(cr, x, m - 14, 28, 28, hex(accents[k]), 1); if (!strcasecmp(accents[k], o.accent)) rim(cr, x - 4, m - 18, 36, 36, ink, 2); at_spot(x - 4, m - 18, 36, 36, i, k); } break;
		case R_KEY: { bool on = catching == r->id; button_(cr, Rr, m, on ? "Press the new keys" : *key_now(r->id) && strcmp(key_now(r->id), "none") ? pretty(key_now(r->id)) : "none", on, hot, i, 0); break; }
		case R_DO: { bool on = armed == i; button_(cr, Rr, m, on ? "Click again" : r->label, on, hot, i, 0); break; }
		case R_TEXT: if (*r->label) text(cr, r->label, Rr, m, 15, 600, 2, 0, soft, 1); break;
		}
		y += h; box(cr, L, y - .5, Rr - L, 1, line, .8);
	}
	tall = (int)(y + scroll + 24); cairo_restore(cr);
	if (tall > H) { double k = H / tall; box(cr, W - 6, scroll * k, 4, H * k, soft, .5); }
	canvas_show(c, cr, d.sheet);
}
static void apply(bool); static void changed(void *at) { if (at == &d.sound) { d.mute = false; draw_bar(); if (sliding < 0) side_let_go(S_VOL); return; } keep(at); if (at == &d.how[d.now]) { arrange(d.now); if (d.focus[d.now]) focus(d.focus[d.now]); } apply(true); }
static void sheet_open(int p) {
	if (p < 0) p = page; if (p >= PAGES) p = 0; if (d.settings && p == page) { draw_sheet(); return; } if (d.open) panel_open(false);
	if (!thumbs) { find_thumbs(SHARE "/walls", "", true); char q[300]; const char *h = getenv("HOME"); snprintf(q, sizeof q, "%s/Pictures/", h ? h : ""); char dir[300]; snprintf(dir, sizeof dir, "%s/Pictures", h ? h : ""); if (strlen(q) < 120) find_thumbs(dir, q, false); }
	side_set(false); overview_set(false); menu_hide(); page = p; scroll = 0; picked = armed = catching = -1; build(); d.settings = true; draw_sheet(); wlr_scene_node_set_enabled(&d.sheet->node, true); draw_bar(); d.moving = true; redraw();
}
static void sheet_close(void) { if (!d.settings) return; d.settings = false; catching = -1; sliding = -1; for (int i = 0; i < thumbs; i++) cairo_surface_destroy(thumb[i].img); thumbs = 0; draw_bar(); d.moving = true; redraw(); }
static void slide_to(double x) { struct row *r = &row[sliding]; double f = (x - (sheet_w() - 30 - 260)) / 200; int v = r->lo + (int)lround(fmin(1, fmax(0, f)) * (r->hi - r->lo) / r->step) * r->step; if (v > r->hi) v = r->hi; if (v == *r->num) return; *r->num = v; if (r->num == &o.scale || r->num == &d.sound) draw_sheet(); else changed(r->num); }
static void row_do(int i, int part) {
	struct row *r = &row[i]; if (armed != i) armed = -1;
	switch (r->kind) {
	case R_FLAG: *r->num = !*r->num; changed(r->num); break;
	case R_PICK: if (r->num == &like_now) { if (part < 3) { like_set(part); free(d.text); d.text = NULL; build(); apply(true); } break; } if (part < r->n) { *r->num = r->vals ? r->vals[part] : part; changed(r->num); if (r->vals) { build(); } } break;
	case R_STEP: { int k = step_at(r); k = (k < 0 ? 0 : k + (part ? 1 : -1) + r->n) % r->n; snprintf(r->str, r->str == o.font ? 64 : r->str == o.screen ? 24 : 16, "%s", r->codes[k]); changed(r->str); break; }
	case R_COLOR: if (part < 8) { snprintf(o.accent, 16, "%s", accents[part]); changed(o.accent); } break;
	case R_WALL: if (part < thumbs) { snprintf(o.wall, 256, "%s", thumb[part].path); changed(o.wall); } break;
	case R_LOOKS: style_set(part); build(); break;
	case R_KEY: catching = catching == r->id ? -1 : r->id; break;
	case R_DO: if (r->sure && armed != i) { armed = i; break; } armed = -1; { char run[300]; snprintf(run, 300, "%s", r->run); if (!strncmp(run, ":size ", 6)) { size_trial(run + 6); return; } if (!strcmp(run, ":mute")) { act(DO_MUTE); d.mute = !d.mute; build(); break; } if (!strcmp(run, ":tone")) { spawn("paplay /usr/share/orbit/tone.wav"); break; } if (!strncmp(run, ":out ", 5)) { char t[260]; snprintf(t, 260, "pactl set-default-sink '%.200s'", run + 5); sound(t); side_ask(); break; }
		if (!strncmp(run, ":look ", 6)) { if (look_use(run + 6)) { load_settings(); free(d.text); d.text = NULL; apply(true); style_took(); build(); } break; }
		if (!strncmp(run, ":do ", 4)) { spawn(run + 4); side_ask(); break; }
		if (!strcmp(run, ":light")) { o.motion = 0; o.term_alpha = 100; snprintf(o.wall, 256, o.theme ? "Slate.png" : "Ash.png"); keep(&o.motion); keep(&o.term_alpha); keep(o.wall); apply(true); break; }
		sheet_close(); if (!strcmp(run, ":lock")) lock_now(); else if (!strcmp(run, ":power")) power_menu(); else spawn(run); } return;
	}
	if (d.settings) draw_sheet();
}
static void sheet_click(double x, double y) {
	for (int k = spots - 1; k >= 0; k--) if (x >= spot[k].x && x < spot[k].x + spot[k].w && y >= spot[k].y && y < spot[k].y + spot[k].h) {
		int r = spot[k].row, p = spot[k].part; if (r < 0) { sheet_open(p); return; } picked = r;
		if (row[r].kind == R_SLIDE && p == 0) { sliding = r; d.hold = HOLD_SLIDER; slide_to(x); draw_sheet(); return; }
		if (p == 100 && row[r].kind != R_FLAG && row[r].kind != R_LOOKS && row[r].kind != R_DO && row[r].kind != R_KEY) { draw_sheet(); return; } row_do(r, p == 100 ? 0 : p); return; }
}
static void sheet_scroll(double by) { int H = (int)((d.h - BAR) / K); scroll = (int)fmax(0, fmin(tall - H, scroll + by)); if (tall <= H) scroll = 0; draw_sheet(); }
static void sheet_side(int by) { // left and right change the chosen line
	if (picked < 0) return; struct row *r = &row[picked]; if (r->kind == R_SLIDE) { int v = *r->num + by * r->step; if (v >= r->lo && v <= r->hi) { *r->num = v; changed(r->num); } } else if (r->kind == R_PICK) { int k = *r->num; if (r->vals) for (k = r->n - 1; k > 0 && r->vals[k] != *r->num; k--) {} row_do(picked, (k + by + r->n) % r->n); } else if (r->kind == R_STEP) row_do(picked, by > 0); else if (r->kind == R_FLAG) row_do(picked, 0);
	else if (r->kind == R_COLOR) { int k = 0; for (int i = 0; i < 8; i++) if (!strcasecmp(accents[i], o.accent)) k = i; row_do(picked, (k + by + 8) % 8); } else if (r->kind == R_WALL && thumbs) { int k = 0; for (int i = 0; i < thumbs; i++) if (!strcmp(thumb[i].path, o.wall)) k = i; row_do(picked, (k + by + thumbs) % thumbs); } draw_sheet();
}
static void combo_text(char *out, size_t n, uint32_t mods, xkb_keysym_t sym) { char k[32]; xkb_keysym_get_name(sym, k, sizeof k); snprintf(out, n, "%s%s%s%s%s", mods & WLR_MODIFIER_LOGO ? "Super+" : "", mods & WLR_MODIFIER_CTRL ? "Ctrl+" : "", mods & WLR_MODIFIER_ALT ? "Alt+" : "", mods & WLR_MODIFIER_SHIFT ? "Shift+" : "", k); }
static bool sheet_key(xkb_keysym_t k, xkb_keysym_t raw, uint32_t mods) {
	if (catching >= 0) {
		if ((k >= XKB_KEY_Shift_L && k <= XKB_KEY_Hyper_R) || k == XKB_KEY_ISO_Level3_Shift) return true; char name[64]; int me = catching; catching = -1;
		if (k == XKB_KEY_Escape) { draw_sheet(); return true; } if (k == XKB_KEY_BackSpace && !mods) *name = 0; else combo_text(name, sizeof name, mods, raw);
		bool plain = !(mods & (WLR_MODIFIER_LOGO | WLR_MODIFIER_CTRL | WLR_MODIFIER_ALT)) && raw < 0xff00 && *name; bool digit = (mods & WLR_MODIFIER_LOGO) && raw >= XKB_KEY_1 && raw <= XKB_KEY_9;
		if (plain) toast("A shortcut needs Super, Ctrl or Alt"); else if (digit) toast("Super and a number belongs to the workspaces");
		else { char q[64]; for (int i = 0; i < ACTIONS; i++) if (i != me && *name && !strcasecmp(keys[i].now, name)) { snprintf(q, 64, "key.%s", keys[i].key); store(q, ""); char t[120]; snprintf(t, 120, "%s has no shortcut now", keys[i].name); toast(t); } for (int i = 0; i < owns; i++) if (i != me - ACTIONS && *name && !strcasecmp(own[i].key, name)) { char l[330]; snprintf(l, 330, "bind none %s", own[i].run); store_nth("bind", i, l); toast("Your other shortcut has no keys now"); }
			if (me >= ACTIONS) { char l[330]; snprintf(l, 330, "bind %s %s", name, own[me - ACTIONS].run); store_nth("bind", me - ACTIONS, *name ? l : ""); } else { snprintf(q, 64, "key.%s", keys[me].key); store(q, name); } load_settings(); theme(); build(); }
		draw_sheet(); return true; }
	switch (k) {
	case XKB_KEY_Escape: sheet_close(); return true; case XKB_KEY_Tab: case XKB_KEY_Page_Down: sheet_open(page_next(page, 1)); return true; case XKB_KEY_ISO_Left_Tab: case XKB_KEY_Page_Up: sheet_open(page_next(page, -1)); return true;
	case XKB_KEY_Down: case XKB_KEY_Up: { int by = k == XKB_KEY_Down ? 1 : -1, i = picked; do i += by; while (i >= 0 && i < rown && (row[i].kind == R_TITLE)); if (i >= 0 && i < rown) picked = i; double y = 104; for (int j = 0; j < picked; j++) y += row_h(&row[j]); double H = (d.h - BAR) / K, h = picked >= 0 ? row_h(&row[picked]) : 0; if (y - scroll < 90) scroll = (int)fmax(0, y - 110); if (y + h - scroll > H - 20) scroll = (int)(y + h - H + 24); draw_sheet(); return true; }
	case XKB_KEY_Left: sheet_side(-1); return true; case XKB_KEY_Right: sheet_side(1); return true;
	case XKB_KEY_Return: case XKB_KEY_space: case XKB_KEY_KP_Enter: if (picked >= 0) { if (row[picked].kind == R_FLAG || row[picked].kind == R_DO || row[picked].kind == R_KEY) row_do(picked, 0); else sheet_side(1); } return true;
	}
	return true;
}

// So that the launcher finds single settings
static void deep_entries(void) {
	static const struct { const char *name; int page; } deep[] = {{"Theme, light or dark", 0}, {"Accent colour", 0}, {"Wallpaper", 0}, {"Font", 0}, {"Motion and animation", 0}, {"Terminal colours", 0}, {"Light on this computer", 0}, {"Bar and clock", 1}, {"Clock with seconds", 1}, {"Quiet, no messages", 1}, {"Window layout and tiling", 2}, {"Title bars", 2}, {"Room between windows", 2}, {"Workspaces", 2}, {"Shortcuts", 3}, {"Keyboard layout", 4}, {"Key repeat", 4}, {"Mouse speed", 4}, {"Touchpad", 4}, {"Screen size and resolution", 5}, {"Scaling, size of everything", 5}, {"Lock after a while", 5}, {"Volume", 6}, {"Sound output", 6}, {"Network and address", 7}, {"Installed programs", 8}, {"Storage and disk usage", 9}, {"Clean up", 9}, {"Password", 10}, {"Time zone", 10}, {"Name of this computer", 10}, {"Generations and rollback", 10}, {"Language", 10}, {"Accent, any colour", 0}, {"Letters, fonts", 0}, {"Size of the pointer", 0}, {"Default programs", 8}, {"Programs at the start", 8}, {"Microphone", 6}, {"Volume of one program", 6}, {"Fixed address, DNS", 7}, {"Clock", 10}, {"Services", 10}, {"Power button", 10}, {"Reset all settings", 10}, {"Backup of the settings", 10}, {"Left-handed mouse", 4}, {"Wheel speed", 4}, {"Caps Lock", 4}, {"Own shortcut", 3}, {"Warm light, night light", 5}, {"Clipboard history", 8}, {"Style of the desktop", 11}, {"Dock", 11}, {"Bar in the middle", 11}, {"Round corners and shadows", 11}, {"Window buttons left or right", 11}, {"Tone, warm or cool", 11}, {"Security", 12}, {"Firewall", 12}, {"Programs in a box", 12}, {"Private folder", 12}, {"Updates for security", 12}, {"Corners of the screen", 2}, {"Quiet hours", 1}, {"Shortcuts like Windows or macOS", 3}, {"Copies of your files", 9}, {"Check this computer", 10}};
	for (size_t i = 0; i < sizeof deep / sizeof *deep; i++) { char r[20]; snprintf(r, 20, ":settings %d", deep[i].page); add_entry(deep[i].name, "in Settings", r, false, true); }
}

/* ---------- the page about security ---------- */
static bool has_password(void);
static void security_page(void) {
	char t[90], q[340]; char *b = slurp("/run/orbit/firewall"), *f = slurp("/etc/vatra/firewall"); bool on = b && !strncmp(b, "on", 2); int n = 0; for (char *p = f; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL) n += !strncmp(p, "allow ", 6); free(b); free(f);
	run_row("Check now", "firewall, passwords, updates, files of the system, what listens", "Check", false, "vatra checkup safety"); snprintf(t, 90, on ? n ? "on, %d opening%s" : "on, nobody comes in from outside" : "off, everybody can knock", n, n == 1 ? "" : "s"); run_row("Firewall", t, "Open", false, "vatra firewall");
	add(R_TITLE, "Lock", "every wrong password makes the next wait longer"); run_row("Password", has_password() ? "set" : "none", has_password() ? "Change" : "Set", false, "vatra password"); slide("Lock after minutes without use", "0 is never", &o.lock, 0, 60, 1); run_row("Lock now", "", "Lock", false, ":lock");
	add(R_TITLE, "Your files", ""); struct stat s; snprintf(q, 340, "%s/.local/share/vatra/private/gocryptfs.conf", getenv("HOME") ? getenv("HOME") : ""); run_row("Private folder", stat(q, &s) ? "encrypted with a password of its own. You have none yet" : "encrypted with a password of its own", stat(q, &s) ? "Make" : "Open", false, "vatra vault"); flag("Close it when the screen locks", "", &o.vault_shut); run_row("Copies of your files", "on another disk", "Open", false, "vatra copies"); run_row("Forget what was copied", "the list of the clipboard", "Forget", true, ":do vatra clips forget");
	add(R_TITLE, "Programs", ""); run_row("Programs in a box", "they see neither your files nor each other", "Choose", false, "vatra boxes"); run_row("Look for updates", "Vatra and the programs you added", "Look", false, "vatra store updates"); flag("Say when Vatra has an update", "looks once after each start", &o.updates);
}
