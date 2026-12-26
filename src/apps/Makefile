LIBS=wayland-client wayland-cursor xkbcommon cairo pangocairo libjpeg dbus-1
vatra: vatra.c $(wildcard *.h) ../desk/draw.h ../desk/icons.h ../desk/options.h ../desk/brand.h
	$(CC) -O2 -Wall -Wno-unused-function -Wno-misleading-indentation -Wno-format-truncation -Wno-unused-variable -o $@ vatra.c xdg-shell.c xdg-decoration.c $(shell pkg-config --cflags --libs $(LIBS)) -lm -lpthread
