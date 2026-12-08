#include "renderer.h"
#include <cstdint>
#include <cstring>

uint32_t *buffer;
int hei;
int wid;

void Initialize_buffer(uint32_t *framebuffer, int width, int height) {
  buffer = framebuffer;
  hei = height;
  wid = width;

  memset(buffer, 0, wid * hei * sizeof(uint32_t));
}

void draw_square(int xs, int ys, uint32_t color, int size) {
  for (int y = ys; y < ys + size; y++) {
    for (int x = xs; x < xs + size; x++) {
      buffer[y * wid + x] = color;
    }
  }
}
