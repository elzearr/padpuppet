# padpuppet

A UI test harness for driving and observing [Luanti](https://github.com/luanti-org/luanti)
menus with a **virtual gamepad**. Built to develop and verify gamepad menu
navigation (the FocusNavigator work toward [luanti-org/luanti#4153]), but
anything that needs "press buttons on a running Luanti window without a
human at the keyboard" can use it.

The core idea: create a kernel-level virtual gamepad (uinput) that SDL
recognises as a standard controller, feed it press/release commands from a
FIFO, and observe the application through its logs and window captures —
no physical pad and no X11 input injection into the app's window needed.

## Part of the Luanti gamepad solution

One of three repos that together add gamepad menu navigation and local
two-player hotseat to Luanti:

- **luanti-engine** (branch `gamepad-menu-nav`) — the patched engine:
  FocusNavigator gamepad menu navigation plus `gamepad_unfocused_input`
  (pads keep working while their window is unfocused). See its
  `doc/gamepad-menu-nav.md`.
- **padpuppet** (this repo) — the virtual-gamepad test harness used to
  develop and verify that navigation without a human at the keyboard.
- **luanti-hotseat** — the two-player hotseat orchestrator for one machine
  (one dedicated server, two clients with hard-isolated gamepads).

All three are built and verified in one pass by **`install.sh`** (lives in the
`luanti-hotseat` repo): a one-shot installer/TUI that compiles the engine, the
input shim, and this harness, then runs the engine unit tests, the
focusnavigator suite, and a vpad lifecycle smoke. See `luanti-hotseat/install.sh`.

## Components

### `src/` — C tools

| Tool | What it does |
|------|--------------|
| `vpad` | The heart of the harness. Creates a uinput virtual gamepad ("OpenCode Virtual Pad": D-pad, A/B/X/Y, left stick) that SDL2 recognises as a controller, then executes one-line commands read from a FIFO (default `/tmp/opencode/vpad/cmd`, overridable as `argv[1]`). |
| `padprobe` | Prints every SDL joystick/gamepad event for N seconds — reveals how a connected pad reports its D-pad (buttons vs hats vs axes). Uses the old-style SDL2 API that IrrlichtMt maps `SDL_OpenGamepad` to, so it sees exactly what the engine sees. |
| `padprobe2` | Same capture, timestamped, plus a full GameController mapping dump. |
| `sdl_pad_test` | Exact replica of Irrlicht's controller-open flow (same `SDL_Init` flags, same event-drain order, same `SDL_GameControllerOpen` sequence) — answers SDL device-announcement timing questions (does SDL emit `CONTROLLERDEVICEADDED` for pre-connected pads?). |
| `xtool` | Minimal X11 helper: `list` (enumerate windows), `focus <winid>`, `shot <winid\|root> <file.ppm>` (window capture without a screenshot tool). |

### `probes/` — Python SDL diagnostics (no build step)

| Probe | Question it answers |
|-------|---------------------|
| `sdl_test.py` | Which joysticks does SDL enumerate? (verifies pad isolation setups) |
| `gc_test.py` | Is each joystick a GameController, and what is its mapping? |
| `event_test.py` | Does SDL announce pre-connected pads with `CONTROLLERDEVICEADDED` / `JOYDEVICEADDED` events after init? |

### `tools/`

| Tool | What it does |
|------|--------------|
| `nav_bfs.py` | Parses `[focusnav]` geometry dumps from a Luanti debug log, replays the navigator's spatial selection in Python, and BFS-searches for the button sequence that reaches a target focus index. **Requires a Luanti build with `gamepad_menu_nav_debug = true`** — the dump format belongs to the development branch and is deliberately not part of the upstream PR branch. |

## Build

```sh
make            # builds src/*.c into bin/
make clean
```

Requires `cc`, `pkg-config`, SDL2 (probes), X11 (`xtool`), and write access
to `/dev/uinput` (`vpad`; typically root or the `input` group).

## Workflow

1. **Build:** `make`

2. **Start the virtual pad** (bounded lifetime — see safety rules):

   ```sh
   mkfifo -m 600 /tmp/vpad-cmd
   ./bin/vpad /tmp/vpad-cmd &
   ```

   SDL now reports a second controller named "OpenCode Virtual Pad".

3. **Launch the app under test** with a sandboxed HOME, background-event
   permission, and a hard `timeout` (never rely on killing a running
   instance):

   ```sh
   HOME=/tmp/luanti-sandbox SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1 \
     timeout 3600 luanti --info > /tmp/luanti.log 2>&1 &
   ```

4. **Drive it** by writing commands to the FIFO:

   ```sh
   echo "press 304"    > /tmp/vpad-cmd   # BTN_SOUTH  — A (activate)
   echo "press 305"    > /tmp/vpad-cmd   # BTN_EAST   — B (back)
   echo "press 307"    > /tmp/vpad-cmd   # BTN_NORTH  — X (right click)
   echo "press 308"    > /tmp/vpad-cmd   # BTN_WEST   — Y
   echo "press 544"    > /tmp/vpad-cmd   # BTN_DPAD_UP
   echo "press 545"    > /tmp/vpad-cmd   # BTN_DPAD_DOWN
   echo "press 546"    > /tmp/vpad-cmd   # BTN_DPAD_LEFT
   echo "press 547"    > /tmp/vpad-cmd   # BTN_DPAD_RIGHT
   echo "axis 1 -32767" > /tmp/vpad-cmd  # left stick up (axis 0 = X, 1 = Y)
   echo "sleep 500"    > /tmp/vpad-cmd   # wait
   echo "quit"         > /tmp/vpad-cmd   # destroy the device
   ```

   `press <code>` holds the button down for 60 ms, then releases it.

5. **Observe:**
   - the app log (`[focusnav]` lines on a debug build),
   - `./bin/xtool list` to find the window id,
   - `./bin/xtool shot <winid> /tmp/shot.ppm` for a capture.

6. **Stop:** `echo quit > /tmp/vpad-cmd`, then wait for the app's `timeout`
   to expire before the next launch.

## Safety rules (learned the hard way)

- **Bounded lifetimes only.** Every app launch goes behind `timeout`; never
  `pkill`/`kill` a running instance — wait for the timeout to expire.
- **One instance at a time.** Launching a second instance while one runs
  corrupts the observation (shared singleton locks, duplicate event
  sources).
- **The virtual pad is a second input device.** A physical pad may still be
  connected; `padprobe2`/`gc_test.py` tell the two apart by name.

## Notes

- `vpad` sets axis minimum to -32768 (not -32767): SDL normalises axes to
  [-32768, 32767]; a symmetric-odd range makes raw centre (0) report as -1,
  which matches MINUS bindings and re-arms the wrong stepper. The comment
  in `src/vpad.c` explains it.
- Some controller/SDL stacks deliver one physical press as two identical
  events in the same millisecond. When testing activation behaviour, check
  the event stream first (`padprobe2`) before blaming the application.

## License

MIT — see [LICENSE](LICENSE).