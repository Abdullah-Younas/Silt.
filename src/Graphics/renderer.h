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
  void draw_square(int x, int y, int size, uint32_t color);
};