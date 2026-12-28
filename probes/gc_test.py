#!/usr/bin/env python3
"""Check SDL GameController status for each joystick — what Luanti/Irrlicht needs."""
import ctypes, sys

sdl = ctypes.CDLL("libSDL2-2.0.so.0")
sdl.SDL_Init.restype = ctypes.c_int
sdl.SDL_GetError.restype = ctypes.c_char_p
sdl.SDL_NumJoysticks.restype = ctypes.c_int
sdl.SDL_JoystickNameForIndex.restype = ctypes.c_char_p
sdl.SDL_IsGameController.restype = ctypes.c_int
sdl.SDL_GameControllerOpen.restype = ctypes.c_void_p
sdl.SDL_GameControllerName.restype = ctypes.c_char_p
sdl.SDL_GameControllerName.argtypes = [ctypes.c_void_p]
sdl.SDL_GameControllerMapping.restype = ctypes.c_char_p
sdl.SDL_GameControllerMapping.argtypes = [ctypes.c_void_p]

rc = sdl.SDL_Init(0xB00)  # EVENTS | JOYSTICK | GAMECONTROLLER
if rc != 0:
    print("SDL_Init failed:", sdl.SDL_GetError())
    sys.exit(1)

n = sdl.SDL_NumJoysticks()
print(f"joysticks: {n}")
for i in range(n):
    name = sdl.SDL_JoystickNameForIndex(i)
    is_gc = sdl.SDL_IsGameController(i)
    print(f"  [{i}] '{name.decode() if name else '?'}' IsGameController={is_gc}")
    gc = sdl.SDL_GameControllerOpen(i)
    if gc:
        gname = sdl.SDL_GameControllerName(gc)
        mapping = sdl.SDL_GameControllerMapping(gc)
        print(f"      GameControllerOpen OK -> '{gname.decode() if gname else 'NULL'}'")
        m = mapping.decode() if mapping else ''
        print(f"      mapping ({len(m)} chars): {m[:120]}{'...' if len(m) > 120 else ''}")
    else:
        err = sdl.SDL_GetError()
        print(f"      GameControllerOpen FAILED: {err.decode() if err else '?'}")
sdl.SDL_Quit()