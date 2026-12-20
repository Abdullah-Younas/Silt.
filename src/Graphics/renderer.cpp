#include <freetype/fttypes.h>
#include <vector>
#include <array>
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
#include <iostream>
#include <sys/types.h>
#include <utility>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <ft2build.h>
#include FT_FREETYPE_H

using namespace std;

Renderer::Renderer(Framebuffer *framebuffer) { target = framebuffer; }

//funcs maths
float fPartOfNumber(float x){
  return x - floor(x);
}

float rfPartOfNumber(float x){
  return 1.0f - fPartOfNumber(x);
}

int min(int a, int b){
  return (a < b)? a : b;
}

int max(int a, int b){
  return (a > b)? a : b;
}

struct Glyph{
  vec2 offset;
  vec2 advance;
  ivec2 texCoords;
  ivec2 size;
};
constexpr int TextureWidth = 512;
constexpr int TextureHeight = 512;
std::array<Glyph, 128> glyphs{};
std::vector<uint8_t> TextureBuffer(
  TextureWidth * TextureHeight, 0
);

int fontHeight = 0;

void Renderer::Load_Font(const char* filePath, int fontSize) {
  if (!filePath || fontSize <= 0) {
      return;
  }

  FT_Library fontLib = nullptr;

  if (FT_Init_FreeType(&fontLib)) {
      std::cerr << "Failed to initialize FreeType\n";
      return;
  }

  FT_Face fontFace = nullptr;

  if (FT_New_Face(fontLib, filePath, 0, &fontFace)) {
      std::cerr << "Failed to load font: " << filePath << '\n';
      FT_Done_FreeType(fontLib);
      return;
  }

  if (FT_Set_Pixel_Sizes(fontFace, 0, fontSize)) {
      std::cerr << "Failed to set font size\n";
      FT_Done_Face(fontFace);
      FT_Done_FreeType(fontLib);
      return;
  }

  std::fill(TextureBuffer.begin(), TextureBuffer.end(), 0);
  glyphs.fill({});
  fontHeight = (fontFace->size->metrics.height + 32) >> 6;

  const int padding = 2;

  int col = padding;
  int row = padding;
  int rowHeight = 0;

  for (unsigned int c = 32; c < 127; ++c) {

    FT_UInt glyphIndex = FT_Get_Char_Index(fontFace, c);

    if (FT_Load_Glyph(fontFace, glyphIndex, FT_LOAD_DEFAULT)) {
      continue;
    }

    if (FT_Render_Glyph(fontFace->glyph, FT_RENDER_MODE_NORMAL)) {
      continue;
    }

    FT_GlyphSlot slot = fontFace->glyph;
    FT_Bitmap& bitmap = slot->bitmap;

    int width = static_cast<int>(bitmap.width);
    int height = static_cast<int>(bitmap.rows);

    // Start a new atlas row if necessary.
    if (col + width + padding >= TextureWidth) {
      col = padding;
      row += rowHeight + padding;
      rowHeight = 0;
    }

    // Make sure the glyph fits inside the atlas.
    if (row + height + padding >= TextureHeight) {
      std::cerr << "Font atlas is full\n";
      break;
    }

    // Copy glyph bitmap into the atlas.
    for (int y = 0; y < height; ++y) {
      for (int x = 0; x < width; ++x) {

        int sourceY = bitmap.pitch >= 0
        ? y
        : height - 1 - y;

        uint8_t coverage = 0;

        if (bitmap.pixel_mode == FT_PIXEL_MODE_GRAY) {
          coverage = bitmap.buffer[
            sourceY * std::abs(bitmap.pitch) + x
          ];
        }
        else if (bitmap.pixel_mode == FT_PIXEL_MODE_MONO) {
          uint8_t byte = bitmap.buffer[
            sourceY * std::abs(bitmap.pitch) + x / 8
          ];

          coverage = (byte & (0x80 >> (x % 8))) ? 255 : 0;
        }

        TextureBuffer[
          (row + y) * TextureWidth + col + x
        ] = coverage;
      }
    }

    Glyph& glyph = glyphs[c];

    glyph.texCoords = { col, row };
    glyph.size = { width, height };

    glyph.offset = {
      static_cast<float>(slot->bitmap_left),
      static_cast<float>(slot->bitmap_top)
    };

    glyph.advance = {
      static_cast<float>(slot->advance.x) / 64.0f,
      static_cast<float>(slot->advance.y) / 64.0f
    };

    col += width + padding;
    rowHeight = std::max(rowHeight, height);
  }

  FT_Done_Face(fontFace);
  FT_Done_FreeType(fontLib);
}

void Renderer::Draw_text(const char* text, vec2 pos, uint32_t color, float scale){
  if (!text || scale <= 0.0f || fontHeight <= 0) {
    return;
  }

  // pos represents the text baseline.
  float startX = pos.x;

  while (*text) {
    unsigned char c = static_cast<unsigned char>(*text++);

    if (c == '\n') {
      pos.x = startX;
      pos.y += fontHeight * scale;
      continue;
    }

    // Currently supporting printable ASCII.
    if (c < 32 || c >= 127) {
      continue;
    }

    const Glyph& glyph = glyphs[c];

    // Position of the glyph bitmap.
    float glyphX = pos.x + glyph.offset.x * scale;
    float glyphY = pos.y - glyph.offset.y * scale;

    // Draw the glyph bitmap.
    for (int y = 0; y < glyph.size.y; ++y) {
      for (int x = 0; x < glyph.size.x; ++x) {

        int atlasX = glyph.texCoords.x + x;
        int atlasY = glyph.texCoords.y + y;

        uint8_t coverage = TextureBuffer[
          atlasY * TextureWidth + atlasX
        ];

        if (coverage == 0) {
          continue;
        }

        float brightness = coverage / 255.0f;

        draw_pixel(
        glyphX + x * scale,
        glyphY + y * scale,
          color,
          brightness
        );
      }
    }
    // Move to the next glyph.
    pos.x += glyph.advance.x * scale;
  }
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

void Renderer::draw_image(const vector<uint32_t>& pixels,int imgW, int imgH, int dstX, int dstY, int dstW, int dstH, float opacity) {
  if (imgW <= 0 || imgH <= 0 || dstW <= 0 || dstH <= 0){
    return;
  }
  for (int y = 0; y < dstH; y++) {
    for (int x = 0; x < dstW; x++) {
      int srcX = x * imgW / dstW;
      int srcY = y * imgH / dstH;
      uint32_t pixel = pixels[srcY * imgW + srcX];
      draw_pixel(dstX + x, dstY + y, pixel, opacity);
    }
  }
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