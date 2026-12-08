#include "renderer.h"
#include "framebuffer.h"
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "math.h"
using namespace std;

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

void Renderer::draw_line(int x0, int y0, int x1, int y1, uint32_t color) {
  int dx = x1 - x0;
  dx = abs(dx);

  int dy = y1 - y0;
  dy = abs(dy);

  int stepx;
  int stepy;

  if ( x0 < x1 ){
    stepx = 1;
  } else {
    stepx = -1;
  }

  if ( y0 < y1 ){
    stepy = 1;
  } else {
    stepy = -1;
  }

  int error = dx + dy;

  while (true) {
    draw_pixel(x0, y0, color);
    if ( x0 == x1 && y0 == y1 ){
      break;
    }
    
    int e2 = 2 * error;

    if (e2 >= dy) {
        error += dy;
        x0 += stepx;
    }
    if (e2 <= dx) {
        error += dx;
        y0 += stepy;
    }
  }
}

//Drawing a SQUARE 
void Renderer::draw_square(int x, int y, int size, uint32_t color) {
  for (int py = y; py < y + size; py++) {
    for (int px = x; px < x + size; px++) {
      draw_pixel(px, py, color);
    }
  }
}