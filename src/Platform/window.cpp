#include "window.h"
#include "../Graphics/framebuffer.h"
#include "../Graphics/renderer.h"
#include "../Graphics/shapes.hpp"
#include <X11/X.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <cstdlib>
#include <cstring>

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
  screen = DefaultScreen(display);

  // Creating Window
  window = XCreateSimpleWindow(display, RootWindow(display, screen), 0, 0, width, height, 0, BlackPixel(display, screen), BlackPixel(display, screen));
  
  // X properties
  XStoreName(display, window, "Silt.");
  XSelectInput(display, window, ExposureMask | KeyPressMask);
  XMapWindow(display, window);
  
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
  // Main Loop
  bool quit = false;
  while (!quit) {
    XEvent event;
    XNextEvent(display, &event);

    //What is happening inside the window
    if (event.type == Expose && event.xexpose.count == 0) {

      renderer->clear(BgColor);

      //Radius doesn't matter the rotation cancels the border radius and all
      Rect rectangle(50, 50, 200, 300, rgb(255, 0, 0, 255), true, 10, rgb(0,0,0,255), false);
      Triangle enemy(100,250, 100, rgb(255,0,255, 255), true);
      /*
      Triangle triangle(100, 100, 200, 200, 50, 250, rgb(0, 0, 255, 255), true);
      Arc curve(100,200,100,-90,0,rgb(0,0,255,255), true);
      Ellipse moon(300,300,25,30,rgb(0,0,0,255), true);
      */
      rectangle.Shadow(10, 10, rgb(255,0,0,100), 20);
      rectangle.Image("pin.jpg");
      rectangle.Draw(*renderer);
      rectangle.Text(*renderer, "Silt.", rgb(255,255,255,255), 1.0f);
      enemy.Draw(*renderer);
      enemy.Text(*renderer, "Hello World its me Enemy", rgb(0,0,0,255), 0.4f);
      //renderer->Draw_text("Silt.", {300,400}, rgb(0,0,0,255), 1.0f);

      /*s
      triangle.Draw(*renderer);
      enemy.Draw(*renderer);
      curve.Draw(*renderer);
      moon.Draw(*renderer);
      */
      
      present_framebuffer();
    }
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
