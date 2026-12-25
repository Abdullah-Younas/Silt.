#pragma once
#include "framebuffer.h"
#include <cmath>
#include <cstdint>
#include <vector>

using namespace std;

class Renderer {
private:
  Framebuffer *target;
  
  public: 
  int get_width() const { return target->width; }
  int get_height() const { return target->height; }
  Renderer(Framebuffer *framebuffer);
  void clear(uint32_t color);

  void Load_Font(const char* filePath, int fontSize);

  void draw_pixel(float x, float y, uint32_t color, float brightness); // Simple pixel
  void draw_pixelAA(float x, float y, uint32_t color, float brightness); // Anti aliased pixel
  
  void draw_line(float x0, float y0, float x1, float y1, uint32_t color); // simple line
  void draw_line(float x0, float y0, float x1, float y1, uint32_t color, float th); // thick line
  void draw_box_shadow(float sX, float sY, float w, float h, float r, uint32_t color, float blur);
  void draw_image(const vector<uint32_t>& pixels, int imgW, int imgH, int dstX, int dstY, int dstW, int dstH,float opacity = 1.0f);
};