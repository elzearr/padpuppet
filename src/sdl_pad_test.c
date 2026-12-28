/* Exact replica of Irrlicht's gamepad flow, using real SDL2 headers.
 * Prints event constants, drains the queue after init (does SDL announce
 * pre-connected pads?), and opens controllers like CIrrDeviceSDL does. */
#include <SDL2/SDL.h>
#include <stdio.h>

int main(void) {
    printf("CONTROLLERDEVICEADDED=0x%x JOYDEVICEADDED=0x%x\n",
           SDL_CONTROLLERDEVICEADDED, SDL_JOYDEVICEADDED);
    /* Exact flags Irrlicht uses (CIrrDeviceSDL.cpp:405-415): EVENTS|TIMER|VIDEO|JOYSTICK|GAMEPAD */
    if (SDL_Init(SDL_INIT_EVENTS | SDL_INIT_TIMER | SDL_INIT_VIDEO |
                 SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) < 0) {
        printf("SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    printf("NumJoysticks=%d\n", SDL_NumJoysticks());

    /* Drain events for 5s — Irrlicht's run loop would see these */
    SDL_Event e;
    int n = 0;
    Uint32 deadline = SDL_GetTicks() + 5000;
    while (SDL_GetTicks() < deadline) {
        while (SDL_PollEvent(&e)) {
            n++;
            const char *name = "?";
            switch (e.type) {
                case SDL_CONTROLLERDEVICEADDED: name = "CONTROLLERDEVICEADDED"; break;
                case SDL_CONTROLLERDEVICEREMOVED: name = "CONTROLLERDEVICEREMOVED"; break;
                case SDL_JOYDEVICEADDED: name = "JOYDEVICEADDED"; break;
                case SDL_JOYDEVICEREMOVED: name = "JOYDEVICEREMOVED"; break;
                case SDL_CONTROLLERBUTTONDOWN: name = "CONTROLLERBUTTONDOWN"; break;
                case SDL_CONTROLLERBUTTONUP: name = "CONTROLLERBUTTONUP"; break;
                case SDL_CONTROLLERAXISMOTION: name = "CONTROLLERAXISMOTION"; break;
                default: continue; /* skip non-input noise */
            }
            if (e.type == SDL_CONTROLLERDEVICEADDED || e.type == SDL_JOYDEVICEADDED)
                printf("EVENT 0x%x %s which=%d\n", e.type, name, e.cdevice.which);
            else
                printf("EVENT 0x%x %s\n", e.type, name);
        }
    }
    printf("input events in 5s: %d\n", n);

    /* Open controllers like Irrlicht does on GAMEPAD_ADDED */
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        SDL_GameController *gc = SDL_GameControllerOpen(i);
        if (!gc) { printf("[%d] open FAILED: %s\n", i, SDL_GetError()); continue; }
        printf("[%d] '%s' mapping=%s\n", i, SDL_GameControllerName(gc),
               SDL_GameControllerMapping(gc) ? "yes" : "NO");
        SDL_GameControllerClose(gc);
    }

    /* Part 2: attach a VIRTUAL joystick -> does SDL fire device-added events
     * when a device appears at runtime? (proves the hotplug path works) */
    if (SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 2, 4, 1) == 0) {
        printf("virtual joystick attached\n");
        deadline = SDL_GetTicks() + 2000;
        while (SDL_GetTicks() < deadline) {
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_JOYDEVICEADDED)
                    printf("EVENT JOYDEVICEADDED (virtual) which=%d\n", e.jdevice.which);
                else if (e.type == SDL_CONTROLLERDEVICEADDED)
                    printf("EVENT CONTROLLERDEVICEADDED (virtual) which=%d\n", e.cdevice.which);
            }
        }
        SDL_JoystickClose(SDL_JoystickOpen(0));
    } else {
        printf("virtual attach failed: %s\n", SDL_GetError());
    }
    SDL_Quit();
    return 0;
}