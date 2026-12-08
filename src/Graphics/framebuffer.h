#pragma once
#include <cstdint>

//Buffer Object
class Framebuffer {
public:
  uint32_t *pixels;
  int width;
  int height;

  Framebuffer(int width, int height);
  ~Framebuffer();
};