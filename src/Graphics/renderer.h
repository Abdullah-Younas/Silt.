#pragma once
#include "framebuffer.h"
#include <cstdint>

//Renderer Object
class Renderer {
private:
  Framebuffer *target;

public:
  Renderer(Framebuffer *framebuffer);
  void clear(uint32_t color);
  void draw_pixel(int x, int y, uint32_t color);
  void draw_line(int x0, int y0, int x1, int y1, uint32_t color);
  void draw_square(int x, int y, int size, uint32_t color);
  void draw_squareo(int x, int y, int size, uint32_t color);
  void draw_circle(int xm, int ym, int r, uint32_t color);
  void draw_circleo(int xm, int ym, int r, uint32_t color);
  void draw_ellipse(int xm, int ym, int a, int b, uint32_t color);
  void draw_ellipseo(int xm, int ym, int a, int b, uint32_t color);
  void draw_rectanlge(int x, int y, int w, int l, uint32_t color);
  void draw_rectanlgeo(int x, int y, int w, int l, uint32_t color);
  void draw_triangle(int x0, int y0, int x1, int y1, int x2, int y2, uint32_t color);
  void draw_triangleo(int x0, int y0, int x1, int y1, int x2, int y2, uint32_t color);
};