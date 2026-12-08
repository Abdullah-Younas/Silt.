#include "window.h"
#include "renderer.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>

const int width = 800;
const int height = 600;

Display *display;
int screen;
Window window;
GC gc;

uint32_t *framebuffer;
XImage *image;

void initialize_window() {
  // Initializing variable
  display = XOpenDisplay(NULL);
  screen = DefaultScreen(display);

  // Creating Window
  window = XCreateSimpleWindow(display, RootWindow(display, screen), 0, 0,
                               width, height, 0, 0x00000000, 0x00000000);

  // X properties
  XStoreName(display, window, "Silt.");
  XSelectInput(display, window, ExposureMask | KeyPressMask);
  XMapWindow(display, window);

  // Initializing the Pen that'll be used for drawing
  gc = XCreateGC(display, window, 0, NULL);

  // Frame buffer
  framebuffer = (uint32_t *)malloc(width * height * sizeof(uint32_t));

  // Data in local mem
  image = XCreateImage(display, DefaultVisual(display, screen),
                       DefaultDepth(display, screen), ZPixmap, 0,
                       (char *)framebuffer, width, height, 32, 0);
}

void run_window() {
  // Main Loop
  bool quit = false;
  while (!quit) {
    XEvent event;
    XNextEvent(display, &event);

    if (event.type == Expose && event.xexpose.count == 0) {

      Initialize_buffer(framebuffer, width, height);
      draw_square(90, 120, 0xFF00FF00, 300);

      XPutImage(display, window, gc, image, 0, 0, 0, 0, width, height);
      XFlush(display);
    }
  }
}

void destroy_window() {
  // Cleaning
  XDestroyImage(image);
  XFreeGC(display, gc);
  XDestroyWindow(display, window);
  XCloseDisplay(display);
}