// Throwaway diagnostic v2: timestamped SDL joystick/gamepad event capture +
// game controller mapping dump, to settle how the connected pad reports its
// D-pad (buttons 11-14 vs hat vs axes vs nothing).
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
		else {
			const char *map = SDL_GameControllerMapping(c);
			printf("  [%d] controller mapping: %s\n", i, map ? map : "(null)");
		}
	}
	printf("listening for %d s — press in phases as instructed\n", seconds);
	fflush(stdout);
	Uint32 start = SDL_GetTicks();
	Uint32 end = start + (Uint32)seconds * 1000;
	int events = 0;
	while (SDL_GetTicks() < end) {
		SDL_Event e;
		if (!SDL_PollEvent(&e)) { SDL_Delay(20); continue; }
		Uint32 t = SDL_GetTicks() - start;
		switch (e.type) {
		case SDL_JOYHATMOTION:
			printf("t=%6u HAT      joy=%d hat=%d value=0x%X\n", t, e.jhat.which, e.jhat.hat, (unsigned)e.jhat.value);
			events++; break;
		case SDL_JOYBUTTONDOWN:
			printf("t=%6u BTN_DOWN joy=%d button=%d\n", t, e.jbutton.which, e.jbutton.button); events++; break;
		case SDL_JOYBUTTONUP:
			printf("t=%6u BTN_UP   joy=%d button=%d\n", t, e.jbutton.which, e.jbutton.button); events++; break;
		case SDL_JOYAXISMOTION:
			printf("t=%6u AXIS     joy=%d axis=%d value=%d\n", t, e.jaxis.which, e.jaxis.axis, e.jaxis.value); events++; break;
		case SDL_CONTROLLERBUTTONDOWN:
			printf("t=%6u CPAD_DOWN which=%d button=%d\n", t, e.cbutton.which, e.cbutton.button); events++; break;
		case SDL_CONTROLLERBUTTONUP:
			printf("t=%6u CPAD_UP   which=%d button=%d\n", t, e.cbutton.which, e.cbutton.button); events++; break;
		case SDL_CONTROLLERAXISMOTION:
			printf("t=%6u CPAD_AXIS which=%d axis=%d value=%d\n", t, e.caxis.which, e.caxis.axis, e.caxis.value); events++; break;
		default: break;
		}
	}
	printf("done — captured %d input events\n", events);
	SDL_Quit();
	return 0;
}
