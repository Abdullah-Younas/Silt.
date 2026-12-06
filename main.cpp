#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>

int main() {
    const int width = 800;
    const int height = 600;

    Display* display = XOpenDisplay(NULL);
    int screen = DefaultScreen(display);

    Window window = XCreateSimpleWindow(
        display,
        RootWindow(display, screen),
        0, 0,
        width, height,
        0,
        0x00000000,
        0x00000000
    );

    XStoreName(display, window, "Silt.");
    XSelectInput(display, window, ExposureMask | KeyPressMask);
    XMapWindow(display, window);

    GC gc = XCreateGC(display, window, 0, NULL);

    uint32_t* framebuffer = (uint32_t*)malloc(width * height * sizeof(uint32_t));

    XImage* image = XCreateImage(
        display,
        DefaultVisual(display, screen),
        DefaultDepth(display, screen),
        ZPixmap,
        0,
        (char*)framebuffer,
        width,
        height,
        32,
        0
    );

    bool quit = false;
    while (!quit) {
        XEvent event;
        XNextEvent(display, &event);

        if (event.type == Expose && event.xexpose.count == 0) {
            memset(framebuffer, 0, width * height * sizeof(uint32_t));

            for (int y = 90; y < 190; y++) {
                for (int x = 10; x < 110; x++) {
                    framebuffer[y * width + x] = 0xFFD966;
                }
            }

            XPutImage(display, window, gc, image, 0, 0, 0, 0, width, height);
            XFlush(display);
        }

        if (event.type == KeyPress) {
            quit = true;
        }
    }

    XDestroyImage(image);
    XFreeGC(display, gc);
    XDestroyWindow(display, window);
    XCloseDisplay(display);
    return 0;
}
