#pragma once
#include "framebuffer.h"
#include <X11/Xlib.h>
#include <cstdint>


//RGB
constexpr uint32_t rgb(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha) noexcept {
  return (static_cast<uint32_t>(red) << 24) | (static_cast<uint32_t>(green) << 16) | (static_cast<uint32_t>(blue) << 8) | static_cast<uint32_t>(alpha);
}

//Renderer Object
class Renderer {
private:
  Framebuffer *target;
  
  public:
  Renderer(Framebuffer *framebuffer);
  void clear(uint32_t color);
  void draw_arc(int x, int y, int radius, uint32_t color, bool filled);
  void draw_rounded_box(int x, int y, int w, int l, uint32_t color, Bool filled, int radius);
  void draw_pixel(int x, int y, uint32_t color, float brightness);
  void draw_pixelAA(int x, int y, uint32_t color, float brightness);
  void draw_line(int x0, int y0, int x1, int y1, uint32_t color);
  void draw_square(int x, int y, int size, uint32_t color, bool filled);
  void draw_circle(int xm, int ym, int r, uint32_t color, bool filled);
  void draw_ellipse(int xm, int ym, int a, int b, uint32_t color, bool filled);
  void draw_rectanlge(int x, int y, int w, int l, uint32_t color, bool filled);
  void draw_triangle(int x0, int y0, int x1, int y1, int x2, int y2, uint32_t color, bool filled);
};