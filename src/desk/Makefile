P=$(shell pkg-config --variable=pkgdatadir wayland-protocols)
LIBS=wlroots wayland-server xkbcommon cairo pangocairo pixman-1 libdrm libinput libjpeg xcb
orbit-desk: orbit-desk.c $(filter-out xdg-shell-protocol.h,$(wildcard *.h)) xdg-shell-protocol.h
	$(CC) -O2 -Wall -Wno-unused-parameter -Wno-misleading-indentation -DWLR_USE_UNSTABLE -I. $(shell pkg-config --cflags $(LIBS)) -o $@ $< $(shell pkg-config --libs $(LIBS)) -lm
xdg-shell-protocol.h:
	wayland-scanner server-header $(P)/stable/xdg-shell/xdg-shell.xml $@
