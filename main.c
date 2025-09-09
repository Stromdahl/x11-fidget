#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <stdio.h>
#include <stdlib.h>
#include <X11/Xatom.h>

int main(void) {
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr, "no display\n"); return 1; }

    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);

    XSetWindowAttributes swa = {0};
    swa.event_mask = ExposureMask | KeyPressMask | StructureNotifyMask;
    unsigned long valuemask = CWEventMask;

    Window win = XCreateWindow(
        dpy, root, 100, 100, 640, 400, 0,
        DefaultDepth(dpy, screen),
        InputOutput,
        DefaultVisual(dpy, screen),
        valuemask, &swa);

    XStoreName(dpy, win, "Xlib demo");
    XMapWindow(dpy, win);

    GC gc = XCreateGC(dpy, win, 0, NULL);

    int running = 1;
    while (running) {
        XEvent e;
        XNextEvent(dpy, &e);
        switch (e.type) {
        case Expose:
            XClearWindow(dpy, win);
            XDrawLine(dpy, win, gc, 10, 10, 200, 200);
            XDrawRectangle(dpy, win, gc, 220, 20, 100, 60);
            XDrawString(dpy, win, gc, 20, 240, "Hello Xlib", 10);
            break;
        case KeyPress: {
            KeySym ks = XLookupKeysym(&e.xkey, 0);
            if (ks == XK_Escape || ks == XK_q) running = 0;
            break;
        }
        case DestroyNotify:
            running = 0;
            break;
        }
    }

    XFreeGC(dpy, gc);
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
    return 0;
}
