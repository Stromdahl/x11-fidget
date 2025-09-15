#define _POSIX_C_SOURCE 199309L
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define WIDTH 800
#define HEIGHT 600
static const size_t PIXEL_COUNT = (size_t)WIDTH * HEIGHT;

static uint32_t *pixels;

static inline uint8_t clamp8(int x) {
    if (x < 0)
        return 0;
    if (x > 255)
        return 255;
    return (uint8_t)x;
}

static inline void setRGB(uint32_t *pixel, uint8_t R, uint8_t G, uint8_t B,
                          uint8_t A) {
    *pixel = (uint32_t)B | ((uint32_t)G << 8) | ((uint32_t)R << 16) |
             ((uint32_t)A << 24);
}

void setHUE(uint32_t *pixel, uint16_t H, uint8_t S, uint8_t V, uint8_t A) {
    uint16_t h = H % 360;
    int v = V, s = S;

    int C = (v * s + 127) / 255;
    int hp = h % 120;
    int d = 60 - (hp > 60 ? hp - 60 : 60 - hp);
    int X = (C * d) / 60;
    int m = v - C;

    int r1, g1, b1;
    if (h < 60) {
        r1 = C;
        g1 = X;
        b1 = 0;
    } else if (h < 120) {
        r1 = X;
        g1 = C;
        b1 = 0;
    } else if (h < 180) {
        r1 = 0;
        g1 = C;
        b1 = X;
    } else if (h < 240) {
        r1 = 0;
        g1 = X;
        b1 = C;
    } else if (h < 300) {
        r1 = X;
        g1 = 0;
        b1 = C;
    } else {
        r1 = C;
        g1 = 0;
        b1 = X;
    }

    uint8_t R = clamp8(r1 + m);
    uint8_t G = clamp8(g1 + m);
    uint8_t B = clamp8(b1 + m);

    setRGB(pixel, R, G, B, A);
}

int main(void) {

    Display *display = XOpenDisplay(NULL);

    if (display == NULL) {
        fprintf(stderr, "ERROR: could not open the default display\n");
        return 1;
    }

    printf("display = %p\n", (void *) display);

    Window window = XCreateSimpleWindow(display, XDefaultRootWindow(display), 0,
                                        0, WIDTH, HEIGHT, 0, 0, 0);
    XWindowAttributes wa = {0};
    XGetWindowAttributes(display, window, &wa);

    printf("window = %ld\n", window);

    pixels = malloc(PIXEL_COUNT * sizeof *pixels);
    if (!pixels) {
        fprintf(stderr, "ERROR: Could not allocate memory for pixels\n");
        return 1;
    }

    XImage *image =
        XCreateImage(display, wa.visual, wa.depth, ZPixmap, 0, (char *)pixels,
                     WIDTH, HEIGHT, 32, WIDTH * sizeof(*pixels));

    printf("image = %p\n", (void *)image);

    GC gc = XCreateGC(display, window, 0, NULL);
    printf("gc = %p\n", (void *)gc);

    Atom wm_delete_window = XInternAtom(display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(display, window, &wm_delete_window, 1);
    XSelectInput(display, window, KeyPressMask | PointerMotionMask);
    XStoreName(display, window, "My Window");
    XMapWindow(display, window);

    struct timespec ts = { 0, 16*1000*1000 }; // ~60 fps
    uint32_t frame_count = 0;
    bool should_redraw = true;
    bool quit = 0;
    while (!quit) {
        while (XPending(display) > 0) {
            XEvent event = {0};
            XNextEvent(display, &event);
            switch (event.type) {

            case Expose: {
              should_redraw = true;
              break;
            }

            case KeyPress: {
                switch (XLookupKeysym(&event.xkey, 0)) {
                case XK_q:
                    quit = true;
                    break;
                }
            } break;

            case ClientMessage: {
                if ((Atom)event.xclient.data.l[0] == wm_delete_window) {
                    quit = true;
                }
            } break;

            default: {}
            }
        }

        if(should_redraw) {
          for (size_t i = 0; i < PIXEL_COUNT; ++i) {
              size_t y = (size_t)i / WIDTH;
              size_t x = (size_t)i % WIDTH;

              // TODO: we should compute hue per column and sat per row.
              size_t hue = (x * 360) / WIDTH + frame_count;
              size_t sat = 255 - (y * 255) / HEIGHT;
              size_t val = 255;

              setHUE(&pixels[i], hue, sat, val, 255);
          }
          XPutImage(display, window, gc, image, 0, 0, 0, 0, WIDTH, HEIGHT);
          if (++frame_count > 360) frame_count = 0;
          XFlush(display);
        }
        nanosleep(&ts, NULL);
    }

    XDestroyImage(image);
    XFreeGC(display, gc);
    XDestroyWindow(display, window);
    XCloseDisplay(display);
    return 0;
}
