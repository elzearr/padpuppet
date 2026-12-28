// Throwaway diagnostic: print every SDL joystick/gamepad event so we can see
// how the connected pad reports D-pad presses (buttons vs hats vs axes).
// Uses the old-style SDL2 API (SDL_GameControllerOpen) that IrrlichtMt maps
// SDL_OpenGamepad to, so this sees exactly what the engine sees.
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
	int seconds = (argc > 1) ? atoi(argv[1]) : 300;
	if (SDL_Init(SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) != 0) {
		printf("SDL_Init failed: %s\n", SDL_GetError());
		return 1;
	}
	int n = SDL_NumJoysticks();
	printf("joysticks detected: %d\n", n);
	for (int i = 0; i < n; i++) {
		SDL_Joystick *j = SDL_JoystickOpen(i);
		if (!j) { printf("  joystick open %d failed: %s\n", i, SDL_GetError()); }
		else {
			printf("  [%d] %s — buttons=%d axes=%d hats=%d\n", i,
				SDL_JoystickNameForIndex(i),
				SDL_JoystickNumButtons(j), SDL_JoystickNumAxes(j), SDL_JoystickNumHats(j));
		}
		SDL_GameController *c = SDL_GameControllerOpen(i);
		if (!c) printf("  gamecontroller open %d failed: %s\n", i, SDL_GetError());
		else printf("  [%d] gamecontroller opened (mapping active)\n", i);
	}
	printf("listening for %d s — press D-pad / stick / face buttons NOW\n", seconds);
	fflush(stdout);
	Uint32 end = SDL_GetTicks() + (Uint32)seconds * 1000;
	int events = 0;
	while (SDL_GetTicks() < end) {
		SDL_Event e;
		if (!SDL_PollEvent(&e)) { SDL_Delay(20); continue; }
		switch (e.type) {
		case SDL_JOYHATMOTION:
			printf("HAT      joy=%d hat=%d value=0x%X\n", e.jhat.which, e.jhat.hat, (unsigned)e.jhat.value);
			events++; break;
		case SDL_JOYBUTTONDOWN:
			printf("BTN_DOWN joy=%d button=%d\n", e.jbutton.which, e.jbutton.button); events++; break;
		case SDL_JOYBUTTONUP:
			printf("BTN_UP   joy=%d button=%d\n", e.jbutton.which, e.jbutton.button); events++; break;
		case SDL_JOYAXISMOTION:
			printf("AXIS     joy=%d axis=%d value=%d\n", e.jaxis.which, e.jaxis.axis, e.jaxis.value); events++; break;
		case SDL_CONTROLLERBUTTONDOWN:
			printf("CPAD_DOWN which=%d button=%d\n", e.cbutton.which, e.cbutton.button); events++; break;
		case SDL_CONTROLLERBUTTONUP:
			printf("CPAD_UP   which=%d button=%d\n", e.cbutton.which, e.cbutton.button); events++; break;
		case SDL_CONTROLLERAXISMOTION:
			printf("CPAD_AXIS which=%d axis=%d value=%d\n", e.caxis.which, e.caxis.axis, e.caxis.value); events++; break;
		default: break;
		}
	}
	printf("done — captured %d input events\n", events);
	SDL_Quit();
	return 0;
}