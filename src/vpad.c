// Virtual gamepad for headless-ish menu validation: creates a uinput device
// SDL2 recognises as a standard controller, then executes commands from a FIFO.
// Command lines (one per line):
//   axis <0|1> <value -32767..32767>   move stick (SYN included)
//   press <code>                        key down + up after 60 ms (BTN_*)
//   tap <code>                          alias of press
//   sleep <ms>
//   quit
#include <linux/input.h>
#include <linux/uinput.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/select.h>

static int ufd;

static void emit(int type, int code, int value)
{
	struct input_event ev;
	memset(&ev, 0, sizeof(ev));
	ev.type = type;
	ev.code = code;
	ev.value = value;
	if (write(ufd, &ev, sizeof(ev)) < 0)
		perror("write event");
}

static void syn(void) { emit(EV_SYN, SYN_REPORT, 0); }

static int setup_device(void)
{
	ufd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
	if (ufd < 0) { perror("open /dev/uinput"); return -1; }

	// axes: left stick
	if (ioctl(ufd, UI_SET_EVBIT, EV_KEY) < 0 ||
			ioctl(ufd, UI_SET_EVBIT, EV_ABS) < 0 ||
			ioctl(ufd, UI_SET_EVBIT, EV_SYN) < 0) {
		perror("EVBIT"); return -1;
	}
	ioctl(ufd, UI_SET_KEYBIT, BTN_GAMEPAD);
	ioctl(ufd, UI_SET_KEYBIT, BTN_SOUTH);   // A  = activate
	ioctl(ufd, UI_SET_KEYBIT, BTN_EAST);    // B  = back
	ioctl(ufd, UI_SET_KEYBIT, BTN_NORTH);   // X
	ioctl(ufd, UI_SET_KEYBIT, BTN_WEST);    // Y
	ioctl(ufd, UI_SET_KEYBIT, BTN_DPAD_UP);
	ioctl(ufd, UI_SET_KEYBIT, BTN_DPAD_DOWN);
	ioctl(ufd, UI_SET_KEYBIT, BTN_DPAD_LEFT);
	ioctl(ufd, UI_SET_KEYBIT, BTN_DPAD_RIGHT);
	ioctl(ufd, UI_SET_ABSBIT, ABS_X);
	ioctl(ufd, UI_SET_ABSBIT, ABS_Y);

	// NOTE: minimum must be -32768 (not -32767): SDL normalizes axes to
	// [-32768, 32767]; a symmetric-odd range makes raw center (0) report as
	// -1, which matches the MINUS binding and re-arms the wrong stepper.
	struct uinput_abs_setup ax;
	memset(&ax, 0, sizeof(ax));
	ax.code = ABS_X;
	ax.absinfo.minimum = -32768;
	ax.absinfo.maximum = 32767;
	ax.absinfo.fuzz = 16;
	ax.absinfo.flat = 16;
	ioctl(ufd, UI_ABS_SETUP, &ax);
	memset(&ax, 0, sizeof(ax));
	ax.code = ABS_Y;
	ax.absinfo.minimum = -32768;
	ax.absinfo.maximum = 32767;
	ax.absinfo.fuzz = 16;
	ax.absinfo.flat = 16;
	ioctl(ufd, UI_ABS_SETUP, &ax);

	struct uinput_setup us;
	memset(&us, 0, sizeof(us));
	us.id.bustype = BUS_USB;
	us.id.vendor = 0x1234;
	us.id.product = 0x5678;
	us.id.version = 1;
	strcpy(us.name, "OpenCode Virtual Pad");
	if (ioctl(ufd, UI_DEV_SETUP, &us) < 0 || ioctl(ufd, UI_DEV_CREATE) < 0) {
		perror("UI_DEV_CREATE"); return -1;
	}
	return 0;
}

int main(int argc, char **argv)
{
	const char *fifo = argc > 1 ? argv[1] : "/tmp/opencode/vpad/cmd";
	if (setup_device() < 0)
		return 1;
	fprintf(stderr, "vpad: device created, reading %s\n", fifo);

	// Re-open the FIFO for reading; block until a writer connects each time.
	for (;;) {
		int fd = open(fifo, O_RDONLY);
		if (fd < 0) { perror("open fifo"); return 1; }
		FILE *fp = fdopen(fd, "r");
		if (!fp) { perror("fdopen"); return 1; }
		char line[256];
		while (fgets(line, sizeof(line), fp)) {
			char cmd[32], a[64], b[64];
			if (sscanf(line, "%31s %63s %63s", cmd, a, b) < 1)
				continue;
			if (!strcmp(cmd, "quit")) { fclose(fp); goto done; }
			if (!strcmp(cmd, "sleep")) {
				usleep(atoi(a) * 1000);
			} else if (!strcmp(cmd, "axis")) {
				emit(EV_ABS, atoi(a), atoi(b));
				syn();
			} else if (!strcmp(cmd, "press")) {
				int code = atoi(a);
				emit(EV_KEY, code, 1); syn();
				usleep(60000);
				emit(EV_KEY, code, 0); syn();
			}
		}
		fclose(fp);
	}
done:
	ioctl(ufd, UI_DEV_DESTROY);
	close(ufd);
	fprintf(stderr, "vpad: destroyed\n");
	return 0;
}