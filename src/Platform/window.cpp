#include "window.h"
#include "../Graphics/framebuffer.h"
#include "../Graphics/renderer.h"
#include <X11/X.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <cstdlib>
#include <cstring>

//Size of window
const int width = 800;
const int height = 600;
const uint32_t BgColor = rgb(120, 240, 129, 124);

//Initializing his features
Display *display;
int screen;
Window window;
GC gc;

//Some other functions
Framebuffer *framebuffer;
Renderer *renderer;
XImage *image;

//Birth of window detail
void initialize_window() {
  // Initializing variable
  display = XOpenDisplay(NULL);
  screen = DefaultScreen(display);

  // Creating Window
  window = XCreateSimpleWindow(display, RootWindow(display, screen), 0, 0, width, height, 0, 0x00000000, BgColor);

  // X properties
  XStoreName(display, window, "Silt.");
  XSelectInput(display, window, ExposureMask | KeyPressMask);
  XMapWindow(display, window);

  // Initializing the Pen that'll be used for drawing
  gc = XCreateGC(display, window, 0, NULL);

  // Frame buffer
  framebuffer = new Framebuffer(width, height);
  renderer = new Renderer(framebuffer);

  // Data in local mem
  image = XCreateImage(display, DefaultVisual(display, screen), DefaultDepth(display, screen), ZPixmap, 0, reinterpret_cast<char *>(framebuffer->pixels), width, height, 32, 0);
}

//The window is running :p
void run_window() {
  // Main Loop
  bool quit = false;
  while (!quit) {
    XEvent event;
    XNextEvent(display, &event);

    //What is happening inside the window
    if (event.type == Expose && event.xexpose.count == 0) {

      renderer->clear(BgColor);
      renderer->draw_line(500, 420,  100,  420, rgb(124,25,52,124));
      renderer->draw_line(10, 10,  350,  420, 0xFF00FF00);
      renderer->draw_ellipse(200, 200, 80, 40, 0xFF00FF00, false);
      renderer->draw_ellipse(400, 200, 80, 40, 0xFF00FF00, true);
      renderer->draw_square(120, 120, 100, 0xFF00FF00, true);
      renderer->draw_square(300, 300, 200, 0xFF00FF00, false);
      renderer->draw_rectanlge(500, 10, 150, 200, 0xFF00FF00, true);
      renderer->draw_rectanlge(500, 200, 150, 280, 0xFF00FF00, false);
      renderer->draw_circle(350, 250, 50, 0xFF0000, false);
      renderer->draw_circle(350, 50, 50, 0xFF0000, true);
      renderer->draw_triangle(300, 310, 192, 570, 408, 670, 0xFF0000, false);
      renderer->draw_triangle(200, 210, 92, 470, 308, 570, rgb(232, 124, 63,0), true );
      renderer->draw_rounded_box(100, 200, 100, 200, 0xFF00FF00, false, 10);


      XPutImage(display, window, gc, image, 0, 0, 0, 0, width, height);
      XFlush(display);
    }
  }
}

//The death of window x_x
void destroy_window() {

  if (image) {
    image->data = nullptr;
    XDestroyImage(image);
    image = nullptr;
  }

  delete renderer;
  renderer = nullptr;

  delete framebuffer;
  framebuffer = nullptr;

  if (display) {

    if (gc) {
      XFreeGC(display, gc);
      gc = nullptr;
    }

    XDestroyWindow(display, window);
    XCloseDisplay(display);

    display = nullptr;
  }
}