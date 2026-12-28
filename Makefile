# padpuppet — UI test harness for driving Luanti menus with a virtual gamepad.
#
# Builds the C tools into bin/. The Python probes under probes/ and tools/
# need no build step.
#
# Requirements: cc, pkg-config, SDL2 (for the probes), X11 (for xtool),
# write access to /dev/uinput (for vpad).

CC     ?= cc
CFLAGS ?= -O2 -Wall
SDL    := $(shell pkg-config --cflags --libs sdl2)
X11    := $(shell pkg-config --cflags --libs x11)

BIN := bin

.PHONY: all clean
all: $(BIN)/vpad $(BIN)/padprobe $(BIN)/padprobe2 $(BIN)/sdl_pad_test $(BIN)/xtool

$(BIN):
	mkdir -p $(BIN)

$(BIN)/vpad: src/vpad.c | $(BIN)
	$(CC) $(CFLAGS) -o $@ $<

$(BIN)/padprobe: src/padprobe.c | $(BIN)
	$(CC) $(CFLAGS) -o $@ $< $(SDL)

$(BIN)/padprobe2: src/padprobe2.c | $(BIN)
	$(CC) $(CFLAGS) -o $@ $< $(SDL)

$(BIN)/sdl_pad_test: src/sdl_pad_test.c | $(BIN)
	$(CC) $(CFLAGS) -o $@ $< $(SDL)

$(BIN)/xtool: src/xtool.c | $(BIN)
	$(CC) $(CFLAGS) -o $@ $< $(X11)

clean:
	rm -rf $(BIN)