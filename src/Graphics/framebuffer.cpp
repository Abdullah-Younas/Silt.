#include "framebuffer.h"
#include <cstdint>
#include <cstdlib>
#include <cstring>

Framebuffer::Framebuffer(int width, int height) {
  this->width = width;
  this->height = height;

  pixels = new uint32_t[width * height];

  memset(pixels, 0, width * height * sizeof(uint32_t));
}

Framebuffer::~Framebuffer() { delete[] pixels; }