#define STB_IMAGE_IMPLEMENTATION
#include "renderer.h"
#include "framebuffer.h"
#include "stb_image.h"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "math.h"
#include <cmath>
#include <sys/types.h>
#include <utility>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <iostream>

using namespace std;

Renderer::Renderer(Framebuffer *framebuffer) { target = framebuffer; }

//funcs maths
float fPartOfNumber(float x)
{
  return x - floor(x);
}

float rfPartOfNumber(float x)
{
  return 1.0f - fPartOfNumber(x);
}

// Helper falloff curve that copies Gaussian blur
float shadow_falloff(float dist, float blur) {
  if (blur <= 0.0f) {
    return (dist <= 0.0f) ? 1.0f : 0.0f;
  }
  float t = std::clamp((dist + blur) / (2.0f * blur), 0.0f, 1.0f);
  return 1.0f - (t * t * (3.0f - 2.0f * t));
}

void Renderer::draw_box_shadow(float shadowX, float shadowY, float width, float height, float radius, uint32_t color, float blur) {
    int minX = static_cast<int>(std::floor(shadowX - blur));
    int maxX = static_cast<int>(std::ceil(shadowX + width + blur));
    int minY = static_cast<int>(std::floor(shadowY - blur));
    int maxY = static_cast<int>(std::ceil(shadowY + height + blur));

    //boundaries so it doesn't booms off
    minX = std::max(0, minX);
    maxX = std::min(target->width - 1, maxX);
    minY = std::max(0, minY);
    maxY = std::min(target->height - 1, maxY);

    // calculating box center
    float halfW = width * 0.5f;
    float halfH = height * 0.5f;
    float centerX = shadowX + halfW;
    float centerY = shadowY + halfH;
    float r = std::min(radius, std::min(halfW, halfH));

    for (int py = minY; py <= maxY; py++) {
        for (int px = minX; px <= maxX; px++) {
            float dx = std::abs((px + 0.5f) - centerX) - (halfW - r);
            float dy = std::abs((py + 0.5f) - centerY) - (halfH - r);

            float outsideDist = std::sqrt(std::max(dx, 0.0f) * std::max(dx, 0.0f) + std::max(dy, 0.0f) * std::max(dy, 0.0f));
            float insideDist = std::min(std::max(dx, dy), 0.0f);
            float sdf = outsideDist + insideDist - r;

            // Calculate alpha multiplier and draw
            float alpha = shadow_falloff(sdf, blur);
            if (alpha > 0.001f) {
              draw_pixel(px, py, color, alpha);
            }
        }
    }
}

void Renderer::draw_image(const char* filepath, int dstX, int dstY, float opacity) {
  int imgW, imgH, channels;
  unsigned char* data = stbi_load(filepath, &imgW, &imgH, &channels, 4);
  if (!data) {
    std::cerr << "Failed to load image: " << filepath << "\n";
    return;
  }

  int startX = std::max(0, -dstX);
  int startY = std::max(0, -dstY);
  int endX   = std::min(imgW, target->width - dstX);
  int endY   = std::min(imgH, target->height - dstY);

  for (int y = startY; y < endY; ++y) {
    for (int x = startX; x < endX; ++x) {
      int idx = (y * imgW + x) * 4;
      uint8_t r = data[idx + 0];
      uint8_t g = data[idx + 1];
      uint8_t b = data[idx + 2];
      uint8_t a = data[idx + 3];

      if (a == 0) continue; // Skip fully transparent PNG pixels

      // Pack into your Renderer's 0xRRGGBBAA format
      uint32_t color = (static_cast<uint32_t>(r) << 24) | (static_cast<uint32_t>(g) << 16) | (static_cast<uint32_t>(b) << 8)  | static_cast<uint32_t>(a);
        draw_pixel(static_cast<float>(dstX + x), static_cast<float>(dstY + y), color, opacity);
      }
  }

  stbi_image_free(data);
}


//Clearing the screen
void Renderer::clear(uint32_t color) {
  for (int i = 0; i < target->width * target->height; i++) {
    target->pixels[i] = color;
  }
}

//Drawing a frickin pixel
void Renderer::draw_pixel(float x, float y, uint32_t color, float brightness){
  int px = static_cast<int>(floor(x));
  int py = static_cast<int>(floor(y));

  if (px < 0 || py < 0 || px >= target->width || py >= target->height){
    return;
  }

  if (brightness < 0.0f) brightness = 0.0f;
  if (brightness > 1.0f) brightness = 1.0f;

  uint8_t r = static_cast<uint8_t>(((color >> 24) & 0xFF));
  uint8_t g = static_cast<uint8_t>(((color >> 16) & 0xFF));
  uint8_t b = static_cast<uint8_t>(((color >> 8) & 0xFF));
  uint8_t a = static_cast<uint8_t>((color & 0xFF) * brightness);

  if(a==0){
    return;
  }

  uint32_t bg_Color = target->pixels[py * target->width + px];
  uint8_t bg_R = (bg_Color >> 24) & 0xFF;
  uint8_t bg_G = (bg_Color >> 16) & 0xFF;
  uint8_t bg_B = (bg_Color >> 8) & 0xFF;
  uint8_t bg_a = bg_Color & 0xFF;

  r = static_cast<uint8_t>((r * a + bg_R * (255 - a))/255);
  g = static_cast<uint8_t>((g * a + bg_G * (255 - a))/255);
  b = static_cast<uint8_t>((b * a + bg_B * (255 - a))/255);
  a = static_cast<uint8_t>(a + (bg_a * (255 - a)) / 255);

  target->pixels[py * target->width + px] = (r << 24) | (g << 16) | (b << 8) | a;
}
void Renderer::draw_pixelAA(float x, float y, uint32_t color, float brightness) {
 int px = static_cast<int>(floor(x));
  int py = static_cast<int>(floor(y));

  if (px < 0 || py < 0 || px >= target->width || py >= target->height){
    return;
  }

  if (brightness < 0.0f) brightness = 0.0f;
  if (brightness > 1.0f) brightness = 1.0f;

  float sa = ((color & 0xFF) / 255.0f) * brightness; // alpha
  if(sa <= 0.0f){
    return;
  }
  float inv = 1.0f - sa;

  uint32_t old = target->pixels[py * target->width + px];

  uint8_t sr = (color >> 24) & 0xFF;
  uint8_t sg = (color >> 16) & 0xFF;
  uint8_t sb = (color >> 8) & 0xFF;

  uint8_t dr = (old >> 24) & 0xFF;
  uint8_t dg = (old >> 16) & 0xFF;
  uint8_t db = (old >> 8) & 0xFF;
  uint8_t da = old & 0xFF; // alpha

  uint8_t r = static_cast<uint8_t>(round(sr * sa + dr * inv));
  uint8_t g = static_cast<uint8_t>(round(sg * sa + dg * inv));
  uint8_t b = static_cast<uint8_t>(round(sb * sa + db * inv));
  uint8_t a = static_cast<uint8_t>(round(255.0f * sa + da * inv));

  target->pixels[py * target->width + px] = (r << 24) | (g << 16) | (b << 8) | a;
}

//A Line (Anti aliased) Thanks https://www.geeksforgeeks.org/dsa/anti-aliased-line-xiaolin-wus-algorithm/
void Renderer::draw_line(float x0, float y0, float x1, float y1, uint32_t color, float th) {

  if (th <= 0.0f){
    return;
  }

  float dx = x1 - x0;
  float dy = y1 - y0;

  float length = sqrt(dx * dx + dy * dy);

  if (length == 0.0f){
    return;
  }

  float dirX = dx / length;
  float dirY = dy / length;

  float normalX = -dirY;
  float normalY = dirX;

  float half = th / 2.0f;

  float P1x = x0 + normalX * half;
  float P1y = y0 + normalY * half;

  float P2x = x0 - normalX * half;
  float P2y = y0 - normalY * half;

  float P3x = x1 + normalX * half;
  float P3y = y1 + normalY * half;

  float P4x = x1 - normalX * half;
  float P4y = y1 - normalY * half;

  int minX = static_cast<int>(floor(min(min(P1x, P2x), min(P3x, P4x))));
  int maxX = static_cast<int>(ceil(max(max(P1x, P2x), max(P3x, P4x))));

  int minY = static_cast<int>(floor(min(min(P1y, P2y), min(P3y, P4y))));
  int maxY = static_cast<int>(ceil(max(max(P1y, P2y), max(P3y, P4y))));

  const int samples = 4;
  const float totalSamples = samples * samples;

  for (int y = minY; y <= maxY; y++) {
    for (int x = minX; x <= maxX; x++) {

      int covered = 0;

      for (int sy = 0; sy < samples; sy++) {
        for (int sx = 0; sx < samples; sx++) {

          float px = x + (sx + 0.5f) / samples;
          float py = y + (sy + 0.5f) / samples;

          float relX = px - x0;
          float relY = py - y0;

          float proj = relX * dirX + relY * dirY;
          float perp = relX * normalX + relY * normalY;

          if (proj >= 0.0f &&
              proj <= length &&
              abs(perp) <= half) {
            covered++;
          }
        }
      }

      if (covered > 0) {
        float coverage = covered / totalSamples;
        draw_pixelAA(x, y, color, coverage);
      }
    }
  }
}
void Renderer::draw_line(float x0, float y0, float x1, float y1, uint32_t color) {

  bool steep = abs(y1 - y0) > abs(x1 - x0);

  if (steep) {
    swap(x0, y0);
    swap(x1, y1);
  }

  if (x0 > x1) {
    swap(x0, x1);
    swap(y0, y1);
  }

  float dx = x1 - x0;
  float dy = y1 - y0;

  if (dx == 0.0f) {
    draw_pixelAA(x0, y0, color, 1.0f);
    return;
  }

  float gradient = dy / dx;

  int xpxl1 = static_cast<int>(ceil(x0));
  int xpxl2 = static_cast<int>(floor(x1));

  float intersectY = y0 + (xpxl1 - x0) * gradient;

  if (steep) {
    for (int x = xpxl1; x <= xpxl2; x++) {

      draw_pixelAA(floor(intersectY), x, color, rfPartOfNumber(intersectY));
      draw_pixelAA(floor(intersectY) + 1, x, color, fPartOfNumber(intersectY));

      intersectY += gradient;
    }
  } else {
    for (int x = xpxl1; x <= xpxl2; x++) {

      draw_pixelAA(x, floor(intersectY), color, rfPartOfNumber(intersectY));
      draw_pixelAA(x, floor(intersectY) + 1, color, fPartOfNumber(intersectY));

      intersectY += gradient;
    }
  }
}