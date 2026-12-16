#pragma once
#include "framebuffer.h"
#include <X11/Xlib.h>
#include <cstdint>


//RGB
constexpr uint32_t rgb(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha) noexcept {
  return (static_cast<uint32_t>(red) << 24) | (static_cast<uint32_t>(green) << 16) | (static_cast<uint32_t>(blue) << 8) | static_cast<uint32_t>(alpha);
}

struct Point{
  float x,y;
};

//Renderer Objectss
class Renderer {
private:
  Framebuffer *target;
  Point corners[4];
  Point center;
  
  public:
  Renderer(Framebuffer *framebuffer);
  void clear(uint32_t color);

  void draw_arc(int x, int y, int radius, uint32_t color, bool filled);

  void draw_rounded_box(int x, int y, int w, int l, uint32_t color, Bool filled, int radius); // Rounded box no border
  void draw_rounded_box(int x, int y, int w, int l, uint32_t color, Bool filled, int radius, int th, uint32_t border_color); // Rounded box yes border
  void draw_rounded_box(int x, int y, int w, int l, uint32_t color, Bool filled, int radius, int th, int Rtl, int Rtr, int Rbl, int Rbr, uint32_t border_color); // Rounded box yes border and individual radius control
  void draw_rounded_box(int x, int y, int w, int l, uint32_t color, Bool filled, int radius, int Rtl, int Rtr, int Rbl, int Rbr); // Rounded box no border and individual radius control
  
  void draw_rounded_box_internal( int x, int y, int w, int l, uint32_t color, Bool filled, int Rtl, int Rtr, int Rbl, int Rbr, int th, uint32_t border_color);

  void draw_pixel(float x, float y, uint32_t color, float brightness); // Simple pixel
  void draw_pixelAA(float x, float y, uint32_t color, float brightness); // Anti aliased pixel
  
  void draw_line(float x0, float y0, float x1, float y1, uint32_t color); // simple line
  void draw_line(float x0, float y0, float x1, float y1, uint32_t color, float th); // thick line
  
  void draw_square(int x, int y, int size, uint32_t color, bool filled); // square
  void draw_square(int x, int y, int size, uint32_t color, bool filled, int th, uint32_t border_color); // square with border
  
  void draw_circle(int xm, int ym, int r, uint32_t color, bool filled); // circle
  void draw_circle(int xm, int ym, int r, uint32_t color, bool filled, int th, uint32_t border_color, bool Shrink); // circle with border
  
  void draw_ellipse(int xm, int ym, int a, int b, uint32_t color, bool filled); // ellipse no body uses thick elipse
  // if you want let me know or add a border function yourself
  
  void draw_rectanlge(int x, int y, int w, int l, uint32_t color, bool filled); // rectangle  
  void draw_rectanlge(int x, int y, int w, int l, uint32_t color, bool filled, int th, uint32_t border_color); // rectangle with border
  
  void draw_triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t color, bool filled); // triangle
  void draw_triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t color, bool filled, float th, uint32_t border_color); // triangle with just border
};