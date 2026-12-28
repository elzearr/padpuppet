#!/usr/bin/env python3
"""Drain SDL event queue after init — do pre-connected pads generate
CONTROLLERDEVICEADDED / JOYDEVICEADDED events? (Irrlicht relies on these.)"""
import ctypes, time

sdl = ctypes.CDLL("libSDL2-2.0.so.0")
sdl.SDL_Init.restype = ctypes.c_int
sdl.SDL_PollEvent.restype = ctypes.c_int
sdl.SDL_PollEvent.argtypes = [ctypes.POINTER(ctypes.c_ubyte)]

rc = sdl.SDL_Init(0xB00)  # EVENTS | JOYSTICK | GAMECONTROLLER
print("init rc:", rc)

NAMES = {
    0x650: "CONTROLLER_AXIS_MOTION", 0x651: "CONTROLLER_BUTTON_DOWN",
    0x652: "CONTROLLER_BUTTON_UP", 0x655: "CONTROLLER_DEVICE_ADDED",
    0x657: "CONTROLLER_DEVICE_REMOVED", 0x658: "JOY_DEVICE_ADDED",
    0x659: "JOY_DEVICE_REMOVED",
}

buf = (ctypes.c_ubyte * 64)()
deadline = time.time() + 3.0
seen = {}
n = sdl.SDL_NumJoysticks()
print(f"NumJoysticks after init: {n}")
while time.time() < deadline:
    r = sdl.SDL_PollEvent(buf)
    if r:
        t = int.from_bytes(bytes(buf[:4]), "little")
        seen[t] = seen.get(t, 0) + 1

print("events drained in 3s:", len(seen), "distinct types")
for t, c in sorted(seen.items()):
    print(f"  0x{t:03x} {NAMES.get(t, '?'):28s} x{c}")
if not any(t in NAMES for t in seen):
    print(">>> NO device-added events for pre-connected pads!")