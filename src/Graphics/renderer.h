#pragma once
#include "framebuffer.h"
#include <cmath>
#include <cstdint>
#include <vector>

using namespace std;

//RGB
constexpr uint32_t rgb(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha) noexcept {
  return (static_cast<uint32_t>(red) << 24) | (static_cast<uint32_t>(green) << 16) | (static_cast<uint32_t>(blue) << 8) | static_cast<uint32_t>(alpha);
}

struct ivec2 {
  int x = 0;
  int y = 0;
};

struct vec2 {
  float x = 0.0f;
  float y = 0.0f;

  vec2() = default;
  vec2(float x, float y) : x(x), y(y) {}

  vec2(const ivec2& v) : x(static_cast<float>(v.x)), y(static_cast<float>(v.y)) {}

  vec2 operator*(float scalar) const {
    return { x * scalar, y * scalar };
  }
};

struct Transform{
  vec2 pos;
  vec2 size;
  ivec2 atlasOffset;
  ivec2 spriteSize;
  int renderOpts;
  float layer;
};

struct DrawData{
  uint32_t mat = rgb(255, 255, 255, 255);
  int renOpts;
};

struct TextData{
  uint32_t mat = rgb(255, 255, 255, 255);
  float FontSize = 1.0f;
  int renOpts;
};

class Renderer {
private:
  Framebuffer *target;
  
  public: 
  int get_width() const { return target->width; }
  int get_height() const { return target->height; }
  Renderer(Framebuffer *framebuffer);
  void clear(uint32_t color);

  void Load_Font(const char* filePath, int fontSize);

  void Draw_text(const char* text, vec2 pos, uint32_t color, float scale);

  void draw_pixel(float x, float y, uint32_t color, float brightness); // Simple pixel
  void draw_pixelAA(float x, float y, uint32_t color, float brightness); // Anti aliased pixel
  
  void draw_line(float x0, float y0, float x1, float y1, uint32_t color); // simple line
  void draw_line(float x0, float y0, float x1, float y1, uint32_t color, float th); // thick line
  void draw_box_shadow(float sX, float sY, float w, float h, float r, uint32_t color, float blur);
  void draw_image(const vector<uint32_t>& pixels, int imgW, int imgH, int dstX, int dstY, int dstW, int dstH,float opacity = 1.0f);
};