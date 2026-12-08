#include "renderer.h"
#include "framebuffer.h"
#include <cstdint>
#include <cstring>

Renderer::Renderer(Framebuffer *framebuffer) { target = framebuffer; }

//Clearing the screen
void Renderer::clear(uint32_t color) {
  for (int i = 0; i < target->width * target->height; i++) {
    target->pixels[i] = color;
  }
}

//Drawing a frickin pixel
void Renderer::draw_pixel(int x, int y, uint32_t color) {
  if (x < 0 || y < 0 || x >= target->width || y >= target->height) {
    return;
  }

  target->pixels[y * target->width + x] = color;
}

//Drawing a SQUARE 
void Renderer::draw_square(int x, int y, int size, uint32_t color) {
  for (int py = y; py < y + size; py++) {
    for (int px = x; px < x + size; px++) {
      draw_pixel(px, py, color);
    }
  }
}