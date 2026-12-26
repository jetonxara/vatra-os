/* ---------- whole styles: a set of choices that go together, ready-made or a person's own ---------- */
static const char *const look_keys[] = {"bar-style", "bar-at-bottom", "bar-size", "bar-solid", "bar-tasks", "task-titles", "bar-title", "bar-spaces", "bar-layout", "bar-network", "bar-sound", "bar-processor", "bar-memory", "clock-middle", "clock-24", "clock-seconds", "clock-date", "title-bars", "title-size", "buttons-left", "buttons-dots", "accent-line", "round-corners", "shadows", "gap", "layout", "motion", "launcher-middle", "dock-size", "dock-grows", "dock-hides", "theme", "tone", "accent", "wallpaper", "wallpaper-fit", "font", "terminal", "terminal-font", "terminal-size", "terminal-solid", NULL};
#define LOOKS 4
static const char *const look_names[] = {"Vatra", "Dock", "Centred", "Island"};
static const char *const look_text[] = {
	"bar-style 0\nbar-at-bottom 0\nbar-size 40\nbar-solid 100\nbar-title 0\ntitle-size 34\nbuttons-left 0\nbuttons-dots 0\naccent-line 1\nround-corners 0\nshadows 0\ngap 10\nlayout 0\nlauncher-middle 0\nclock-middle 0\n",
	"bar-style 1\nbar-at-bottom 0\nbar-size 32\nbar-solid 92\nbar-title 0\ntitle-size 34\nbuttons-left 1\nbuttons-dots 1\naccent-line 0\nround-corners 12\nshadows 1\ngap 10\nlayout 4\nlauncher-middle 1\nclock-middle 0\ndock-size 46\ndock-grows 1\n",
	"bar-style 2\nbar-at-bottom 1\nbar-size 46\nbar-solid 96\nbar-title 0\ntitle-size 34\nbuttons-left 0\nbuttons-dots 0\naccent-line 0\nround-corners 8\nshadows 1\ngap 8\nlayout 4\nlauncher-middle 1\nclock-middle 0\ntask-titles 0\n",
	"bar-style 3\nbar-at-bottom 0\nbar-size 42\nbar-solid 94\nbar-title 0\ntitle-size 34\nbuttons-left 0\nbuttons-dots 1\naccent-line 0\nround-corners 14\nshadows 1\ngap 12\nlayout 0\nlauncher-middle 1\nclock-middle 0\n"};
static bool look_key(const char *l) { size_t n = strcspn(l, " "); for (int i = 0; look_keys[i]; i++) if (strlen(look_keys[i]) == n && !strncmp(look_keys[i], l, n)) return true; return false; }
// Puts these lines into the settings, all at once. Only lines about the look are taken, whoever wrote them
static bool look_put(const char *t) {
	char p[340], q[340]; snprintf(p, 340, "%s/settings", settings_dir()); snprintf(q, 340, "%s/.settings", settings_dir()); char *b = slurp(p), *s = b, *l, *mine = strdup(t); FILE *f = fopen(q, "w"); if (!f) { free(b); free(mine); return false; }
	while (s && (l = strsep(&s, "\n"))) { if (!s && !*l) break; size_t n = strcspn(l, " "); bool new_ = false; for (const char *m = t; m && *m; m = strchr(m, '\n') ? strchr(m, '\n') + 1 : NULL) if (!strncmp(m, l, n + 1) && l[n] == ' ') { new_ = true; break; } if (!new_ || !look_key(l)) fprintf(f, "%s\n", l); }
	s = mine; while (s && (l = strsep(&s, "\n"))) { l[strcspn(l, "\r")] = 0; if (*l && look_key(l) && strlen(l) < 300) fprintf(f, "%s\n", l); }
	fflush(f); fsync(fileno(f)); fclose(f); rename(q, p); free(b); free(mine); return true;
}
static void look_dir(char *p) { snprintf(p, 340, "%s/styles", settings_dir()); }
static bool look_name_ok(const char *n) { if (!*n || *n == '.' || strlen(n) > 40) return false; for (; *n; n++) if (*n == '/' || *n == '\'' || *n == '"' || (unsigned char)*n < 32) return false; return true; }
static bool look_save_to(const char *path) { FILE *f = fopen(path, "w"); if (!f) return false; fprintf(f, "# A style of Vatra OS\n"); for (int k = 0; look_keys[k]; k++) for (int i = 0; i < OPTIONS; i++) if (!strcmp(options[i].key, look_keys[k])) { if (options[i].num) fprintf(f, "%s %d\n", options[i].key, *options[i].num); else fprintf(f, "%s %s\n", options[i].key, *options[i].str ? options[i].str : "-"); } return !fclose(f); }
static bool look_save(const char *name) { char p[340], q[400]; look_dir(p); mkdir(p, 0755); snprintf(q, 400, "%s/%s", p, name); return look_name_ok(name) && look_save_to(q); }
static bool look_use(const char *name) { for (int i = 0; i < LOOKS; i++) if (!strcasecmp(name, look_names[i])) return look_put(look_text[i]); if (!look_name_ok(name)) return false; char p[340], q[400]; look_dir(p); snprintf(q, 400, "%s/%s", p, name); char *b = slurp(q); bool ok = b && look_put(b); free(b); return ok; }
