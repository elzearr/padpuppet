#!/usr/bin/env python3
"""Enumerate SDL2 joysticks — verifies pad isolation via block_input_dev.so."""
import ctypes, os, sys, time

sdl = ctypes.CDLL("libSDL2-2.0.so.0")
sdl.SDL_Init.restype = ctypes.c_int
sdl.SDL_GetError.restype = ctypes.c_char_p
sdl.SDL_NumJoysticks.restype = ctypes.c_int
sdl.SDL_JoystickNameForIndex.restype = ctypes.c_char_p
sdl.SDL_JoystickOpen.restype = ctypes.c_void_p

rc = sdl.SDL_Init(0xB00)  # EVENTS | JOYSTICK | GAMECONTROLLER
if rc != 0:
    err = sdl.SDL_GetError()
    print(f"SDL_Init failed: {err.decode() if err else '?'}", flush=True)
    sys.exit(1)

n = sdl.SDL_NumJoysticks()
print(f"joysticks visible: {n}", flush=True)
for i in range(n):
    name = sdl.SDL_JoystickNameForIndex(i)
    print(f"  [{i}] {name.decode() if name else '?'}", flush=True)

for i in range(n):
    j = sdl.SDL_JoystickOpen(i)
    if not j:
        err = sdl.SDL_GetError()
        print(f"  open[{i}] FAILED: {err.decode() if err else '?'}", flush=True)
    else:
        print(f"  open[{i}] OK", flush=True)
if os.environ.get("SDL_TEST_HOLD"):
    print(f"HOLDING pid={os.getpid()} for 60s — inspect /proc/{os.getpid()}/fd", flush=True)
    time.sleep(60)

sdl.SDL_Quit()