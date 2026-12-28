// Minimal X11 helper: list windows, focus one, capture one to PPM.
//   xtool list            — enumerate windows on :0
//   xtool focus <winid>   — XSetInputFocus (RevertToParent)
//   xtool shot <winid> f  — XGetImage window -> PPM file f
//   xtool shot root f     — root window
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Display *dpy;

static void walk(Window parent, int depth)
{
	Window root, parent_ret;
	Window *children = NULL;
	unsigned int nchildren = 0;
	if (!XQueryTree(dpy, parent, &root, &parent_ret, &children, &nchildren))
		return;
	for (unsigned int i = 0; i < nchildren; i++) {
		Window w = children[i];
		char name[256] = "?";
		char *prop = NULL;
		if (XFetchName(dpy, w, &prop) && prop) {
			snprintf(name, sizeof(name), "%s", prop);
			XFree(prop);
		} else {
			Atom net_name = XInternAtom(dpy, "_NET_WM_NAME", False);
			Atom utf8 = XInternAtom(dpy, "UTF8_STRING", False);
			if (XGetWindowProperty(dpy, w, net_name, 0, 256, False, utf8,
					NULL, NULL, NULL, NULL, (unsigned char **)&prop) == Success
					&& prop) {
				snprintf(name, sizeof(name), "%s", prop);
				XFree(prop);
			}
		}
		XWindowAttributes attr;
		int geo_ok = XGetWindowAttributes(dpy, w, &attr) != 0;
		printf("%*swin=0x%lx depth=%d %dx%d+%d+%d map=%d '%s'\n",
			depth * 2, "", w, attr.depth,
			geo_ok ? attr.width : 0, geo_ok ? attr.height : 0,
			geo_ok ? attr.x : 0, geo_ok ? attr.y : 0,
			geo_ok ? attr.map_state : 0, name);
		if (attr.map_state != 0)
			walk(w, depth + 1);
	}
	XFree(children);
}

int main(int argc, char **argv)
{
	if (argc < 2) {
		fprintf(stderr, "usage: xtool list|focus <win>|shot <win|root> <file>\n");
		return 1;
	}
	dpy = XOpenDisplay(NULL);
	if (!dpy) {
		fprintf(stderr, "XOpenDisplay failed\n");
		return 1;
	}
	if (!strcmp(argv[1], "list")) {
		walk(DefaultRootWindow(dpy), 0);
	} else if (!strcmp(argv[1], "focus") && argc > 2) {
		Window w = strtoul(argv[2], NULL, 0);
		XSetInputFocus(dpy, w, RevertToParent, CurrentTime);
		XSync(dpy, False);
		printf("focused 0x%lx\n", w);
	} else if (!strcmp(argv[1], "shot") && argc > 3) {
		Window w = strcmp(argv[2], "root") ? strtoul(argv[2], NULL, 0)
				: DefaultRootWindow(dpy);
		XWindowAttributes attr;
		if (!XGetWindowAttributes(dpy, w, &attr)) {
			fprintf(stderr, "no attrs for 0x%lx\n", w);
			return 1;
		}
		int wpx = attr.width, hpx = attr.height;
		XImage *img = XGetImage(dpy, w, 0, 0, wpx, hpx, AllPlanes, ZPixmap);
		if (!img) {
			fprintf(stderr, "XGetImage failed\n");
			return 1;
		}
		FILE *f = fopen(argv[3], "wb");
		fprintf(f, "P6\n%d %d\n255\n", wpx, hpx);
		for (int y = 0; y < hpx; y++) {
			for (int x = 0; x < wpx; x++) {
				unsigned long px = XGetPixel(img, x, y);
				unsigned char rgb[3] = {
					(px >> 16) & 0xff, (px >> 8) & 0xff, px & 0xff };
				fwrite(rgb, 1, 3, f);
			}
		}
		fclose(f);
		XDestroyImage(img);
		printf("wrote %s (%dx%d)\n", argv[3], wpx, hpx);
	} else {
		fprintf(stderr, "bad args\n");
		return 1;
	}
	XCloseDisplay(dpy);
	return 0;
}