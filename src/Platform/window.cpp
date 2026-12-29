#include "window.h"
#include "../Graphics/framebuffer.h"
#include "../Graphics/renderer.h"
#include "../Graphics/shapes.hpp"
#include <X11/X.h>
#include <X11/Xlib.h>
#include <X11/extensions/XInput2.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <cstdlib>
#include <cstring>
#include <iostream>

// Convert an 8-bit channel into the position and range
unsigned long channel_to_mask(uint8_t value, unsigned long mask) {
    if (mask == 0) return 0;

    unsigned int shift = 0;

    while (((mask >> shift) & 1UL) == 0UL) {
        shift++;
    }

    unsigned long maxValue = mask >> shift;

    unsigned long scaled =
        (static_cast<unsigned long>(value) * maxValue + 127) / 255;

    return (scaled << shift) & mask;
}

// Convert your RRGGBBAA pixel into the X11 visual's pixel format.
unsigned long to_x11_pixel(uint32_t color, Visual* visual) {
  uint8_t r = (color >> 24) & 0xFF;
  uint8_t g = (color >> 16) & 0xFF;
  uint8_t b = (color >> 8) & 0xFF;

  return channel_to_mask(r, visual->red_mask) | channel_to_mask(g, visual->green_mask) | channel_to_mask(b, visual->blue_mask);
}

//Size of window
const int width = 800;
const int height = 600;
const uint32_t BgColor = rgb(255, 255, 255, 255);

//Initializing his features
Display *display;
int screen;
Window window;
GC gc;

//Some other functions
Framebuffer *framebuffer;
Renderer *renderer;
XImage *image;

int xi_opcode;

Rect rectangle(50, 50, 200, 300, rgb(255, 0, 0, 255), true, 5, 2, rgb(0,0,0,255));

int currentScene = 0; //Scenes meaning pages 0 = menu 1 = main screen 2 = settings

//Thanks AI for the help in this function
void present_framebuffer() {
    Visual* visual = DefaultVisual(display, screen);

    for (int y = 0; y < framebuffer->height; y++) {
        for (int x = 0; x < framebuffer->width; x++) {

            uint32_t color =
                framebuffer->pixels[y * framebuffer->width + x];

            unsigned long pixel = to_x11_pixel(color, visual);

            XPutPixel(image, x, y, pixel);
        }
    }

    XPutImage(
        display, window, gc, image,
        0, 0, 0, 0,
        framebuffer->width,
        framebuffer->height
    );

    XFlush(display);
}

//Birth of window detail
void initialize_window() {
  // Initializing variable
  display = XOpenDisplay(nullptr);

  if (!display) {
    return;
  }

  int event, error;
  if (!XQueryExtension(display, "XInputExtension", &xi_opcode, &event, &error)) {
    std::cerr << "XInputExtension not available\n";
    XCloseDisplay(display);
    display = nullptr;
    return;
  }

  // 2. Verify XInput 2.0+ support
  int major = 2, minor = 0;
  if (XIQueryVersion(display, &major, &minor) != Success) {
    std::cerr << "XInput2 not supported\n";
    XCloseDisplay(display);
    display = nullptr;
    return;
  }
  screen = DefaultScreen(display);

  // Creating Window
  Window root = DefaultRootWindow(display);
  window = XCreateSimpleWindow(display, RootWindow(display, screen), 0, 0, width, height, 0, BlackPixel(display, screen), BlackPixel(display, screen));
  
  // X properties
  XStoreName(display, window, "Silt.");
  XSelectInput(display, window,  ExposureMask | ButtonPressMask | ButtonReleaseMask | KeyPressMask);
  XMapWindow(display, window);
  
  XIEventMask mask{};
  unsigned char mask_bytes[XIMaskLen(XI_RawMotion)] = {0};
  mask.deviceid = XIAllMasterDevices;
  mask.mask_len = sizeof(mask_bytes);
  mask.mask = mask_bytes;
  XISetMask(mask.mask, XI_RawMotion);

  XISelectEvents(display, root, &mask, 1);
  XFlush(display);

  std::cout << "Move the mouse or click inside the window (press any key to exit)...\n";

  // Initializing the Pen that'll be used for drawing
  gc = XCreateGC(display, window, 0, NULL);
  
  // Frame buffer
  framebuffer = new Framebuffer(width, height);
  renderer = new Renderer(framebuffer);

  renderer->Load_Font("Jersey15-Regular.ttf",76);

  // Data in local mem
  image = XCreateImage(display, DefaultVisual(display, screen), DefaultDepth(display, screen), ZPixmap, 0, nullptr, width, height, 32, 0);

  if (!image) {
    return;
  }

  image->data = static_cast<char*>(
    calloc(image->bytes_per_line, height)
  );

  if (!image->data) {
    XDestroyImage(image);
    image = nullptr;
    return;
  }
}

//The window is running :p
void run_window() {
  bool quit = false;

  while (!quit) {
    XEvent event;
    XNextEvent(display, &event);

    if (event.type == Expose && event.xexpose.count == 0) {
      // Repaint current scene
    }

    else if (event.type == KeyPress) {
      KeySym key = XLookupKeysym(&event.xkey, 0);

      if (key == XK_a || key == XK_A) {
        currentScene = 1;
      }
      else if (key == XK_Escape) {
        quit = true;
      }
    }

    else if (event.type == ButtonPress) {
      currentScene = 2;
    }

    else {
      continue;
    }

    renderer->clear(BgColor);

    if (currentScene == 0) {
      Triangle enemy(300, 250, 200, rgb(255, 0, 255, 255), true);
      Circle circ(100, 300, 50, rgb(255, 0, 255, 255), true);

      enemy.Image("pin.jpg");
      enemy.Draw(*renderer);

      renderer->SetClip(&enemy);
      enemy.Text(*renderer, "Hello World its me Enemy",rgb(0, 255, 255, 255), 0.4f, "CENTER");
      renderer->ClearClip();

      circ.Shadow(10, 10, rgb(0, 0, 0, 100), 5);
      circ.Image("pin.jpg");
      circ.Draw(*renderer);

      renderer->SetClip(&circ);
      circ.Text(*renderer, "Hello 2", rgb(255, 255, 255, 255), 0.4f, "LEFT");
      renderer->ClearClip();
      } else if (currentScene == 1) {
        rectangle.Shadow(10, 10, rgb(0, 0, 0, 100), 5);
        rectangle.Image("pin.jpg");
        rectangle.Draw(*renderer);

        renderer->SetClip(&rectangle);
        rectangle.Text(*renderer, "Silt. Hello World its me Enemy",rgb(255, 0, 255, 255), 1.0f, "CENTER");
        renderer->ClearClip();
      }else if (currentScene == 2) {
        Circle circ(400, 300, 100, rgb(0, 255, 0, 255), true);
        circ.Draw(*renderer);
      }

      present_framebuffer();
  }
}

//The death of window x_x
void destroy_window() {

  if (image) {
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
