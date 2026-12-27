#include "shapes.hpp"
#include "renderer.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>
#include <memory> //loading shape into mem and applying blur on it
#include "stb_image.h"
#include <cstring>
#include "math.h"
#include <cmath>
#include <iostream>
#include <ft2build.h>
#include <string>
#include <array>
#include FT_FREETYPE_H
#define degree_one 0.017453292

using namespace std;

namespace {
  void BoxBlurAlpha(vector<uint8_t>& src, vector<uint8_t>& dst, int w, int h, int radius) {
    if (radius <= 0) return;
    float inv = 1.0f / (2 * radius + 1);

    for (int y = 0; y < h; y++) {
      int sum = 0;
      int row = y * w;
      for (int i = -radius; i <= radius; i++) {
        sum += src[row + clamp(i, 0, w - 1)];
      }
      for (int x = 0; x < w; x++) {
        dst[row + x] = static_cast<uint8_t>(sum * inv);
        sum += src[row + min(x + radius + 1, w - 1)] - src[row + max(x - radius, 0)];
      }
    }

    for (int x = 0; x < w; x++) {
      int sum = 0;
      for (int i = -radius; i <= radius; i++) {
        sum += dst[clamp(i, 0, h - 1) * w + x];
      }
      for (int y = 0; y < h; y++) {
        src[y * w + x] = static_cast<uint8_t>(sum * inv);
        sum += dst[min(y + radius + 1, h - 1) * w + x] - dst[max(y - radius, 0) * w + x];
      }
    }
  }
}

void Shape::RenderImage(Renderer& renderer) const {
  if (!image.enabled || image.pixels.empty()) {
    return;
  }

  float shapeX, shapeY, shapeW, shapeH;
  GetBounds(shapeX, shapeY, shapeW, shapeH);

  int dstW = static_cast<int>(shapeW * image.size);
  int dstH = static_cast<int>(shapeH * image.size);

  if (dstW <= 0 || dstH <= 0) {
    return;
  }

  int dstX = static_cast<int>(shapeX + image.x);
  int dstY = static_cast<int>(shapeY + image.y);

  for (int y = 0; y < dstH; y++) {
    for (int x = 0; x < dstW; x++) {
      int px = dstX + x;
      int py = dstY + y;

      if (!Contains(px + 0.5f, py + 0.5f)) {
        continue;
      }

      int srcX = x * image.w / dstW;
      int srcY = y * image.h / dstH;

      uint32_t pixel = image.pixels[srcY * image.w + srcX];

      renderer.draw_pixel(px, py, pixel, image.opacity);
    }
  }
}

/*
bool Rect::Contains(float x, float y) const {
  return x >= this->x && x <= this->x + l && y >= this->y && y <= this->y + w;
}
*/

struct Glyph{
  vec2 offset;
  vec2 advance;
  ivec2 texCoords;
  ivec2 size;
};
constexpr int TextureWidth = 2048;
constexpr int TextureHeight = 2048;
std::array<Glyph, 128> glyphs{};
std::vector<uint8_t> TextureBuffer(
  TextureWidth * TextureHeight, 0
);

int fontHeight = 0;
int fontAscent = 0;
int fontDescent = 0;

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
  fontAscent = fontFace->size->metrics.ascender / 64;
  fontDescent = fontFace->size->metrics.descender / 64;
  fontHeight = fontFace->size->metrics.height / 64;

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

vec2 Shape::GetTextAnchor() const {
    float x, y, width, height;
    GetBounds(x, y, width, height);

    return {
        x + width / 2.0f,
        y + height / 2.0f
    };
}

void Shape::Text(Renderer& renderer, const char* text, uint32_t color, float scale, string allignment){
  if (!text || scale <= 0.0f || fontHeight <= 0) {
      return;
  }

  float x, y, width, height;
  GetBounds(x, y, width, height);
  vec2 anchor = GetTextAnchor();
  const float minScale = 0.2f;

  auto MeasureWidth = [&](const string& str) {
    float result = 0.0f;

    for (unsigned char c : str) {
      if (c >= 32 && c < 127) {
        result += glyphs[c].advance.x;
      }
    }
    return result;
  };

  vector<string> lines;
  string crntline;
  string word;

  auto AddWord = [&](){
    if(word.empty()){
      return;
    }
    float wordWidth = MeasureWidth(word);
    float crntWidth = MeasureWidth(crntline);
    if(!crntline.empty() && (crntWidth + MeasureWidth(" ") + wordWidth) * scale > width){
      lines.push_back(crntline);
      crntline = word;
    } else {
      if(!crntline.empty()){
        crntline += " ";
      }
      crntline += word;
    }
    word.clear();
  };

  for (const char* c = text; ; c++) {
    if (*c == ' ' || *c == '\n' || *c == '\0') {
      AddWord();

      if (*c == '\n' || *c == '\0') {
        lines.push_back(crntline);
        crntline.clear();
      }

      if (*c == '\0') break;
    }
    else {
      word += *c;
    }
  }

  float maxWidth = 0.0f;

  for (const string& line : lines) {
    maxWidth = max(maxWidth, MeasureWidth(line));
  }

  float requiredWidth = maxWidth * scale;
  float requiredHeight = lines.size() * fontHeight * scale;

  float widthScale = requiredWidth > width ? width / maxWidth : scale;

  float heightScale = requiredHeight > height ? height / (lines.size() * fontHeight) : scale;

  scale = max(minScale, min(scale, min(widthScale, heightScale)));

  // Center the entire block vertically.
  float totalHeight = lines.size() * fontHeight * scale;

  float startY = anchor.y - totalHeight / 2.0f + fontAscent * scale;

  // Render each line independently.
  for (const string& line : lines) {
    float textWidth = MeasureWidth(line) * scale;

    float posX = x;

    if (allignment == "CENTER" || allignment.empty()) {
      posX = x + (width - textWidth) / 2.0f;
    }
    else if (allignment == "RIGHT") {
      posX = x + width - textWidth;
    }

    float baseline = startY;

    for (unsigned char c : line) {
      if (c < 32 || c >= 127) continue;

      const Glyph& glyph = glyphs[c];

      float glyphX = posX + glyph.offset.x * scale;
      float glyphY = baseline - glyph.offset.y * scale;

      int scaledWidth = max(1, static_cast<int>(
        round(glyph.size.x * scale)
      ));

      int scaledHeight = max(1, static_cast<int>(
        round(glyph.size.y * scale)
      ));

      for (int py = 0; py < scaledHeight; py++) {
        for (int px = 0; px < scaledWidth; px++) {
          int sourceX = min(
            glyph.size.x - 1,
            static_cast<int>(px / scale)
          );

          int sourceY = min(
          glyph.size.y - 1,
          static_cast<int>(py / scale)
          );

          int atlasX = glyph.texCoords.x + sourceX;
          int atlasY = glyph.texCoords.y + sourceY;

          uint8_t coverage = TextureBuffer[atlasY * TextureWidth + atlasX];

          if (coverage == 0){
            continue;
          } 
          renderer.draw_pixel(
            round(glyphX + px),
            round(glyphY + py),
            color,
            coverage / 255.0f
          );
        }
      }

      posX += glyph.advance.x * scale;
    }

    startY += fontHeight * scale;
  }
} 

void Rect::GetBounds(float& x, float& y, float& width, float& height) const {
  float minX = corners[0].x;
  float maxX = corners[0].x;
  float minY = corners[0].y;
  float maxY = corners[0].y;

  for (int i = 1; i < 4; i++) {
    minX = min(minX, corners[i].x);
    maxX = max(maxX, corners[i].x);
    minY = min(minY, corners[i].y);
    maxY = max(maxY, corners[i].y);
  }

  x = minX;
  y = minY;
  width = maxX - minX;
  height = maxY - minY;
}
/*
bool Rect::GetHorizontalSpan(float y, float& left, float& right) const {
  float x, boundsY, width, height;
  GetBounds(x, boundsY, width, height);
  
  if (y < boundsY || y > boundsY + height){
    return false;
  }
  
  left = x;
  right = x + width;
  
  return true;
}
*/
vec2 Rect::GetTextAnchor() const {
  float minX = corners[0].x;
  float maxX = corners[0].x;
  float minY = corners[0].y;
  float maxY = corners[0].y;

  for (int i = 1; i < 4; i++) {
    minX = min(minX, corners[i].x);
    maxX = max(maxX, corners[i].x);
    minY = min(minY, corners[i].y);
    maxY = max(maxY, corners[i].y);
  }

  return {
    (minX + maxX) / 2.0f,
    (minY + maxY) / 2.0f
  };
}
bool Rect::Contains(float px, float py) const {
  float angle = atan2(
    corners[1].y - corners[0].y,
    corners[1].x - corners[0].x
  );

  float dx = px - center.x;
  float dy = py - center.y;

  float localX = dx * cos(angle) + dy * sin(angle) + l * 0.5f;
  float localY = -dx * sin(angle) + dy * cos(angle) + w * 0.5f;

  if (localX < 0 || localX > l || localY < 0 || localY > w){
    return false;
  }

  float maxRadius = min(l, w) * 0.5f;

  float rtl = clamp(Rtl, 0.0f, maxRadius);
  float rtr = clamp(Rtr, 0.0f, maxRadius);
  float rbl = clamp(Rbl, 0.0f, maxRadius);
  float rbr = clamp(Rbr, 0.0f, maxRadius);

  if (rtl > 0 && localX < rtl && localY < rtl) {
    float dx = localX - rtl;
    float dy = localY - rtl;
    return dx * dx + dy * dy <= rtl * rtl;
  }

  if (rtr > 0 && localX > l - rtr && localY < rtr) {
    float dx = localX - (l - rtr);
    float dy = localY - rtr;
    return dx * dx + dy * dy <= rtr * rtr;
  }

  if (rbl > 0 && localX < rbl && localY > w - rbl) {
    float dx = localX - rbl;
    float dy = localY - (w - rbl);
    return dx * dx + dy * dy <= rbl * rbl;
  }

  if (rbr > 0 && localX > l - rbr && localY > w - rbr) {
    float dx = localX - (l - rbr);
    float dy = localY - (w - rbr);
    return dx * dx + dy * dy <= rbr * rbr;
  }

  return true;
}

void Circle::GetBounds(float& x, float& y, float& width, float& height) const {
  float radius = abs(r);
  x = center.x - radius;
  y = center.y - radius;
  width = radius * 2.0f;
  height = radius * 2.0f;
}
vec2 Circle::GetTextAnchor() const {
    return {center.x, center.y};
}
bool Circle::Contains(float px, float py) const {
  float dx = px - center.x;
  float dy = py - center.y;

  float radius = abs(r);

  return (dx * dx + dy * dy) <= (radius * radius);
  //Circle: check \((x-c_x)^2 + (y-c_y)^2 \leq r^2\).
}

void Ellipse::GetBounds(float& x, float& y, float& width, float& height) const {
  x = center.x - abs(a);
  y = center.y - abs(b);
  width = abs(a) * 2.0f;
  height = abs(b) * 2.0f;
}
bool Ellipse::Contains(float px, float py) const {
  float rx = abs(a);
  float ry = abs(b);

  if (rx == 0.0f || ry == 0.0f) {
    return false;
  }

  float dx = (px - center.x) / rx;
  float dy = (py - center.y) / ry;

  return (dx * dx + dy * dy) <= 1.0f;
}
vec2 Ellipse::GetTextAnchor() const {
    return {center.x, center.y};
}

void Triangle::GetBounds(float& x, float& y, float& width, float& height) const {
  float minX = points[0].x;
  float maxX = points[0].x;
  float minY = points[0].y;
  float maxY = points[0].y;

  for (int i = 1; i < 3; i++) {
    minX = min(minX, points[i].x);
    maxX = max(maxX, points[i].x);
    minY = min(minY, points[i].y);
    maxY = max(maxY, points[i].y);
  }

  x = minX;
  y = minY;
  width = maxX - minX;
  height = maxY - minY;
}
vec2 Triangle::GetTextAnchor() const {
  return {
    (points[0].x + points[1].x + points[2].x) / 3.0f,
    (points[0].y + points[1].y + points[2].y) / 3.0f - 20.0f
  };
}
bool Triangle::Contains(float px, float py) const {
  float x1 = points[0].x;
  float y1 = points[0].y;
  float x2 = points[1].x;
  float y2 = points[1].y;
  float x3 = points[2].x;
  float y3 = points[2].y;

  float d1 = (px - x2) * (y1 - y2) + (y2 - py) * (x1 - x2);
  float d2 = (px - x3) * (y2 - y3) + (y3 - py) * (x2 - x3);
  float d3 = (px - x1) * (y3 - y1) + (y1 - py) * (x3 - x1);

  bool hasNeg = (d1 < 0) || (d2 < 0) || (d3 < 0);
  bool hasPos = (d1 > 0) || (d2 > 0) || (d3 > 0);

  return !(hasNeg && hasPos);
}

void Arc::GetBounds(float& x, float& y, float& width, float& height) const {
  float r = abs(radius);
  x = center.x - r;
  y = center.y - r;
  width = r * 2.0f;
  height = r * 2.0f;
}
vec2 Arc::GetTextAnchor() const {
  return {center.x, center.y};
}
bool Arc::Contains(float px, float py) const {
  float dx = px - center.x;
  float dy = py - center.y;

  float r = abs(radius);

  if (dx * dx + dy * dy > r * r) {
    return false;
  }

  float angle = atan2(dy, dx) * 180.0f / M_PI;

  // Normalize angles to [0, 360)
  angle = fmod(angle + 360.0f, 360.0f);

  float start = fmod(start_angle + 360.0f, 360.0f);
  float end = fmod(end_angle + 360.0f, 360.0f);

  if (start <= end) {
    return angle >= start && angle <= end;
  }

  return angle >= start || angle <= end;
}

void Shape::Image(const char* filepath, float opacity, float x, float y, float size){
  image.filepath = filepath;
  image.opacity = opacity;
  image.enabled = true;
  image.x = x;
  image.y = y;
  image.size = size;

  int channels;

  unsigned char* data = stbi_load(filepath, &image.w, &image.h, &channels, 4);

  if (!data) {
    std::cerr << "Failed to load image: " << filepath << "\n";
    image.w = image.h = 0;
    image.pixels.clear();
    image.enabled = false;
    return;
  }

  image.pixels.resize(image.w * image.h);

  for (int i = 0; i < image.w * image.h; i++){
    uint8_t r = data[i * 4];
    uint8_t g = data[i * 4 + 1];
    uint8_t b = data[i * 4 + 2];
    uint8_t a = data[i * 4 + 3];
    image.pixels[i] = (static_cast<uint32_t>(r) << 24) | (static_cast<uint32_t>(g) << 16) | (static_cast<uint32_t>(b) << 8)  | static_cast<uint32_t>(a);
  }

  stbi_image_free(data);
}

void Shape::RenderShadow(Renderer& renderer) const {
  int width = renderer.get_width();
  int height = renderer.get_height();

  // 1. Create temporary offscreen buffer
  Framebuffer maskFB(width, height);
  Renderer maskRenderer(&maskFB);
  maskRenderer.clear(0x00000000);

  // 2. Duplicate the shape polymorphically
  unique_ptr<Shape> copy(Clone());
  copy->shadow.enabled = false;     // Prevent infinite recursion
  copy->color = 0xFFFFFFFF;         // Solid white mask
  copy->border_color = 0xFFFFFFFF;

  if (shadow.size != 1.0f) {
    copy->Scale(shadow.size);
  }
  copy->Move(shadow.offset_x, shadow.offset_y);

  // 3. Rasterize duplicated shape into mask
  copy->DrawRaw(maskRenderer);

  // 4. Extract alpha channel & apply 3-pass Gaussian-approx blur
  vector<uint8_t> alphaBuf(width * height);
  vector<uint8_t> tempBuf(width * height);
  for (int i = 0; i < width * height; i++) {
    alphaBuf[i] = maskFB.pixels[i] & 0xFF;
  }

  int boxRadius = static_cast<int>(round(shadow.blur * 0.5f));
  if (boxRadius > 0) {
    for (int pass = 0; pass < 3; pass++) {
      BoxBlurAlpha(alphaBuf, tempBuf, width, height, boxRadius);
    }
  }

  // 5. Composite tinted shadow onto main screen
  for (int py = 0; py < height; py++) {
    for (int px = 0; px < width; px++) {
      uint8_t a = alphaBuf[py * width + px];
      if (a > 0) {
        renderer.draw_pixel(px, py, shadow.color, a / 255.0f);
      }
    }
  }
}

namespace {

vector<float> Interpolate(float i0, float d0, float i1, float d1) {
  if (i0 == i1) {
      return { d0 };
  }

  vector<float> values;
  values.reserve(i1 - i0 + 1);

  float a = static_cast<float>(d1 - d0) / (i1 - i0);
  float d = static_cast<float>(d0);

  for (int i = i0; i <= i1; i++) {
      values.push_back(d);
      d += a;
  }

  return values;
}

void DrawRoundedRect(Renderer& renderer, float x, float y, float w, float l, uint32_t color, bool filled, float Rtl, float Rtr, float Rbl, float Rbr, float th, uint32_t border_color) {
  if (w <= 0 || l <= 0) return;

  Rtl = max(0.0f, Rtl);
  Rtr = max(0.0f, Rtr);
  Rbl = max(0.0f, Rbl);
  Rbr = max(0.0f, Rbr);

  th = max(0.0f, th);
  th = min(th, min(w, l) / 2.0f);

  float maxRadius = min(w, l) / 2.0f;

  Rtl = min(Rtl, maxRadius);
  Rtr = min(Rtr, maxRadius);
  Rbl = min(Rbl, maxRadius);
  Rbr = min(Rbr, maxRadius);

  auto rounded_sdf = [&](float px, float py, float left, float top, float right, float bottom, float rtl, float rtr, float rbl, float rbr) -> float {
    float cx = (left + right) * 0.5f;
    float cy = (top + bottom) * 0.5f;

    float rx, ry, radius;

    if (px < cx) {
      if (py < cy) {
        radius = rtl;
      } else {
        radius = rbl;
      }
    } else {
      if (py < cy) {
        radius = rtr;
      } else {
        radius = rbr;
      }
    }

    rx = (right - left) * 0.5f - radius;
    ry = (bottom - top) * 0.5f - radius;

    float qx = fabs(px - cx) - rx;
    float qy = fabs(py - cy) - ry;

    float ox = max(qx, 0.0f);
    float oy = max(qy, 0.0f);

    return sqrt(ox * ox + oy * oy) + min(max(qx, qy), 0.0f) - radius;
  };

  int y_start = static_cast<int>(floor(y - 1));
  int y_end = static_cast<int>(ceil(y + w));
  int x_start = static_cast<int>(floor(x - 1));
  int x_end = static_cast<int>(ceil(x + l));

  for (int py = y_start; py <= y_end; py++) {
    for (int px = x_start; px <= x_end; px++) {

      float fx = px + 0.5f;
      float fy = py + 0.5f;

      float distance = rounded_sdf(fx, fy, x, y, x + l, y + w, Rtl, Rtr, Rbl, Rbr);

      float fillCoverage = 0.0f;
      float borderCoverage = 0.0f;

      float outerCoverage = min(max(0.5f - distance, 0.0f), 1.0f);

      if (th > 0) {
        float innerDistance = rounded_sdf(fx, fy, x + th, y + th, x + l - th, y + w - th, max(0.0f, Rtl - th), max(0.0f, Rtr - th), max(0.0f, Rbl - th), max(0.0f, Rbr - th));
        float innerCoverage = min(max(0.5f - innerDistance, 0.0f), 1.0f);

        borderCoverage = outerCoverage * (1.0f - innerCoverage);

        if (filled) {
          fillCoverage = innerCoverage;
        }
      } else if (filled) {
        fillCoverage = outerCoverage;
      } else {
        borderCoverage = 1.0f - fabs(distance + 0.5f);
      }

      fillCoverage = min(max(fillCoverage, 0.0f), 1.0f);
      borderCoverage = min(max(borderCoverage, 0.0f), 1.0f);

      if (borderCoverage > 0.0f) {
        renderer.draw_pixelAA(px, py, border_color, borderCoverage);
      }

      if (fillCoverage > 0.0f) {
        renderer.draw_pixelAA(px, py, color, fillCoverage);
      }
    }
  }
}

void DrawTriangle(Renderer& renderer, float x0, float y0, float x1, float y1, float x2, float y2, uint32_t color, bool filled) {
  if (filled == true){
    if (y1 < y0){
      swap(x1, x0);
      swap(y1, y0);   
    }
    if (y2 < y0){
      swap(x2, x0);
      swap(y2, y0);
    }
    if (y2 < y1){
      swap(x2, x1);
      swap(y2, y1);
    }
  
    vector<float> x01 = Interpolate(y0, x0, y1, x1);
    vector<float> x12 = Interpolate(y1, x1, y2, x2);
    vector<float> x02 = Interpolate(y0, x0, y2, x2);
  
    if (!x01.empty()) {
      x01.pop_back();
    }
    vector<float> x012 = x01;
    x012.insert(x012.end(), x12.begin(), x12.end());
  
    int m = static_cast<int>(x012.size() / 2);
    vector<float> x_left;
    vector<float> x_right;
  
    if (x02[m] < x012[m]) {
      x_left = x02;
      x_right = x012;
    } else {
      x_left = x012;
      x_right = x02;
    }
    int y_s = static_cast<int>(ceil(y0));
    int y_e = static_cast<int>(floor(y2));

  
    for (int y = y_s; y <= y_e; y++){
      int i = y - y_s;
      int x_start = static_cast<int>(ceil(x_left[i]));
      int x_end = static_cast<int>(floor(x_right[i]));
      for (int x = x_start; x <= x_end; x++) {
          renderer.draw_pixel(x, y, color, 1.0f);
      }
    }
  } else {
    renderer.draw_line(x0, y0, x1, y1, color, 1);
    renderer.draw_line(x1, y1, x2, y2, color, 1);
    renderer.draw_line(x2, y2, x0, y0, color, 1);
  }
}

}

Rect::Rect(float x, float y, float w, float l, uint32_t color, bool filled) {
  this->x = x;
  this->y = y;
  this->w = w;
  this->l = l;
  this->color = color;
  this->filled = filled;
  this->th = 0;
  this->border_color = 0;
  Rtl = Rtr = Rbl = Rbr = 0;
  corners[0] = {x, y};
  corners[1] = {x + l, y};
  corners[2] = {x + l, y + w};
  corners[3] = {x, y + w};
  center = {x + l / 2.0f, y + w / 2.0f};
}

Rect::Rect(float x, float y, float w, float l, uint32_t color, bool filled, float th, uint32_t border_color) : Rect(x, y, w, l, color, filled) {
  this->th = th;
  this->border_color = border_color;
}

Rect::Rect(float x, float y, float w, float l, uint32_t color, bool filled, float radius) : Rect(x, y, w, l, color, filled) {
  Rtl = Rtr = Rbl = Rbr = radius;
}

Rect::Rect(float x, float y, float w, float l, uint32_t color, bool filled, float radius, float th, uint32_t border_color) : Rect(x, y, w, l, color, filled, radius) {
  this->th = th;
  this->border_color = border_color;
}

Rect::Rect(float x, float y, float w, float l, uint32_t color, bool filled, float Rtl, float Rtr, float Rbl, float Rbr) : Rect(x, y, w, l, color, filled) {
  this->Rtl = Rtl;
  this->Rtr = Rtr;
  this->Rbl = Rbl;
  this->Rbr = Rbr;
}

Rect::Rect(float x, float y, float w, float l, uint32_t color, bool filled, float Rtl, float Rtr, float Rbl, float Rbr, float th, uint32_t border_color) : Rect(x, y, w, l, color, filled, Rtl, Rtr, Rbl, Rbr) {
  this->th = th;
  this->border_color = border_color;
}

void Rect::Rotate(float degrees){
  float rad = degrees * (3.14159265f / 180.0f);
  float s = sin(rad);
  float c = cos(rad);

  for (int i = 0; i < 4; i++){
    float tx = corners[i].x - center.x;
    float ty = corners[i].y - center.y;

    corners[i].x = center.x + (tx * c - ty * s);
    corners[i].y = center.y + (tx * s + ty * c);
  }
}

void Rect::Scale(float size_in_floats) {
  w *= size_in_floats;
  l *= size_in_floats;
  x = center.x - l * 0.5f;
  y = center.y - w * 0.5f;
  for (int i = 0; i < 4; i++) {
    corners[i].x = center.x + (corners[i].x - center.x) * size_in_floats;
    corners[i].y = center.y + (corners[i].y - center.y) * size_in_floats;
  }
}

void Rect::Scale(float ws, float ls) {
  w *= ws;
  l *= ls;
  x = center.x - l * 0.5f;
  y = center.y - w * 0.5f;
  for (int i = 0; i < 4; i++) {
    corners[i].x = center.x + (corners[i].x - center.x) * ls;
    corners[i].y = center.y + (corners[i].y - center.y) * ws;
  }
}

void Rect::Move(float xnew, float ynew){
  x += xnew;
  y += ynew;
  center.x += xnew;
  center.y += ynew;
  for (int i = 0; i < 4; i++) {
    corners[i].x += xnew;
    corners[i].y += ynew;
  }
}

void Rect::DrawRaw(Renderer& renderer) const {

  bool rotated = false;
  if (corners[0].y != corners[1].y || corners[1].x != corners[2].x || corners[2].y != corners[3].y || corners[3].x != corners[0].x) {
    rotated = true;
  }

  if (!rotated && (Rtl != 0 || Rtr != 0 || Rbl != 0 || Rbr != 0)) {
    DrawRoundedRect(renderer, x, y, w, l, color, filled, Rtl, Rtr, Rbl, Rbr, th, border_color);
    return;
  }

  if (!rotated) {
        if (filled == true){
        int y_py = static_cast<int>(ceil(y));
        int y_yw = static_cast<int>(floor(y+w));
        int y_px = static_cast<int>(ceil(x));
        int y_xl = static_cast<int>(floor(x+l));
        for(int py = y_py; py < y_yw; py++){
            for (int px = y_px; px < y_xl; px++){
            renderer.draw_pixel(px, py, color, 1.0f);
            }
        }
        for(int i = 0; i < floor(th); i++){
            float x0 = x - i;
            float y0 = y - i;
            float x1 = x+l-1+i;
            float y1 = y+w-1+i;
            renderer.draw_line(x0, y0, x1, y0, border_color);
            renderer.draw_line(x1, y0, x1, y1, border_color);
            renderer.draw_line(x1, y1, x0, y1, border_color);
            renderer.draw_line(x0, y1, x0, y0, border_color);
        }
        } else {
        float x0 = x; 
        float y0 = y;
        float x1 = x + l - 1;
        float y1 = y + w - 1;

        renderer.draw_line(x0, y0, x1, y0, color, 1);
        renderer.draw_line(x1, y0, x1, y1, color, 1);
        renderer.draw_line(x1, y1, x0, y1, color, 1);
        renderer.draw_line(x0, y1, x0, y0, color, 1);

        for (int i = 0; i < floor(th); i++){
            float x2 = x - i;
            float y2 = y - i;
            float x3 = x+l-1+i;
            float y3 = y+w-1+i;
            renderer.draw_line(x2, y2, x3, y2, border_color);
            renderer.draw_line(x3, y2, x3, y3, border_color);
            renderer.draw_line(x3, y3, x2, y3, border_color);
            renderer.draw_line(x2, y3, x2, y2, border_color);
        }
        }
        return;
  }

  if (!filled) {
      for (int i = 0; i < 4; i++) {
      renderer.draw_line(corners[i].x, corners[i].y, corners[(i + 1) % 4].x, corners[(i + 1) % 4].y, color, max(1.0f, th));
      }
      return;
  }

  float minY = corners[0].y;
  float maxY = corners[0].y;
  for (int i = 1; i < 4; i++) {
      minY = min(minY, corners[i].y);
      maxY = max(maxY, corners[i].y);
  }
  for (int py = static_cast<int>(ceil(minY)); py <= static_cast<int>(floor(maxY)); py++) {
      vector<float> intersections;
      for (int i = 0; i < 4; i++) {
      Point a = corners[i];
      Point b = corners[(i + 1) % 4];
      if ((a.y <= py && b.y > py) || (b.y <= py && a.y > py)) {
          intersections.push_back(a.x + (py - a.y) * (b.x - a.x) / (b.y - a.y));
      }
      }
      if (intersections.size() >= 2) {
      sort(intersections.begin(), intersections.end());
      for (int px = static_cast<int>(ceil(intersections.front())); px <= static_cast<int>(floor(intersections.back())); px++) {
          renderer.draw_pixel(px, py, color, 1.0f);
      }
      }
  }
  for (int i = 0; i < 4; i++) {
      renderer.draw_line(corners[i].x, corners[i].y, corners[(i + 1) % 4].x, corners[(i + 1) % 4].y, border_color, th);
  }
}

Square::Square(float x, float y, float size, uint32_t color, bool filled) : Rect(x, y, size, size, color, filled, false) {}
Square::Square(float x, float y, float size, uint32_t color, bool filled, float th, uint32_t border_color) : Rect(x, y, size, size, color, filled, th, border_color, false) {}

Circle::Circle(float xm, float ym, float r, uint32_t color, bool filled) {
  center = {xm, ym};
  this->r = r;
  this->color = color;
  this->filled = filled;
  th = 0;
  border_color = 0;
  Shrink = false;
  has_border = false;
}

Circle::Circle(float xm, float ym, float r, uint32_t color, bool filled, float th, uint32_t border_color, bool Shrink) : Circle(xm, ym, r, color, filled) {
  this->th = th;
  this->border_color = border_color;
  this->Shrink = Shrink;
  has_border = true;
}

void Circle::Move(float dx, float dy){
  center.x += dx;
  center.y += dy;
}

void Circle::Scale(float rnew){
  r = r * rnew;
}

void Circle::DrawRaw(Renderer& renderer) const {
  if (has_border) {
    float radius = abs(r);
    float thickness = max(1.0f, th);

    float rth = radius - thickness;

    float inner_radius = Shrink ? max(0.0f, rth) : radius;
    float outer_radius = Shrink ? radius : radius + thickness;

    float inner_sq = inner_radius * inner_radius;
    float outer_sq = outer_radius * outer_radius;
    float radius_sq = radius * radius;

    int y_start = static_cast<int>(floor(-outer_radius));
    int y_end = static_cast<int>(ceil(outer_radius));
    int x_start = static_cast<int>(floor(-outer_radius));
    int x_end = static_cast<int>(ceil(outer_radius));

    for (int y = y_start; y <= y_end; y++) {
      for (int x = x_start; x <= x_end; x++) {
        float distance = x * x + y * y;

        if (distance > outer_sq){
          continue;
        }

        bool border = distance > inner_sq && distance <= outer_sq;
        bool inside = distance <= radius_sq;

        if (border) {
          renderer.draw_pixel(center.x + x, center.y + y, border_color, 1.0f);
        } else if (filled && inside) {
          renderer.draw_pixel(center.x + x, center.y + y, color, 1.0f);
        }
      }
    }
    return;
  }

  float radius = abs(r);
  int x = -static_cast<int>(round(radius));
  int y = 0;
  int error = 2 - 2 * static_cast<int>(round(radius));

  if (filled) {
    do {
      for (int px = x; px <= -x; px++) {
        renderer.draw_pixel(center.x + px, center.y + y, color, 1.0f);

        if (y != 0) {
          renderer.draw_pixel(center.x + px, center.y - y, color, 1.0f);
        }
      }

      int e2 = error;

      if (e2 <= y) {
        error += ++y * 2 + 1;
      }

      if (e2 > x || error > y) {
        error += ++x * 2 + 1;
      }
    } while (x < 0);
  } else {
    do {
      renderer.draw_pixel(round(center.x - x), round(center.y + y), color, 1.0f);
      renderer.draw_pixel(round(center.x + x), round(center.y + y), color, 1.0f);
      renderer.draw_pixel(round(center.x + x), round(center.y - y), color, 1.0f);
      renderer.draw_pixel(round(center.x - x), round(center.y - y), color, 1.0f);

      int e2 = error;

      if (e2 <= y) {
        error += ++y * 2 + 1;
      }

      if (e2 > x || error > y) {
        error += ++x * 2 + 1;
      }
    } while (x < 0);
  }
}

Ellipse::Ellipse(float xm, float ym, float a, float b, uint32_t color, bool filled) {
  center = {xm, ym};
  this->a = a;
  this->b = b;
  this->color = color;
  this->filled = filled;
}

void Ellipse::Move(float xnew, float ynew){
  center.x += xnew;
  center.y += ynew;
}

void Ellipse::Scale(float size_in_floats){
  a = a * size_in_floats;
  b = b * size_in_floats;
}

void Ellipse::DrawRaw(Renderer& renderer) const {
  float ellipseA = abs(a);
  float ellipseB = abs(b);

  int radiusX = static_cast<int>(round(ellipseA));
  int radiusY = static_cast<int>(round(ellipseB));

  int x = -radiusX;
  int y = 0;

  long a2 = (long)radiusX * radiusX;
  long b2 = (long)radiusY * radiusY;
  long error = (1 + 2 * x) * b2 + x * x;
  long error2;

  if (filled == true){
    do {
      renderer.draw_line(center.x+x, center.y+y, center.x-x, center.y+y, color);
      renderer.draw_line(center.x+x, center.y-y, center.x-x, center.y-y, color);

      error2 = 2*error;

      if(error2 >= (x*2+1)*(long)radiusY*radiusY){
        error += (++x*2+1)*(long)radiusY*radiusY;
      }
      if(error2 <= (y*2+1)*(long)radiusX*radiusX){
        error += (++y*2+1)*(long)radiusX*radiusX;
      }
    }while (x <= 0);

    while (y++ < radiusY) {
      renderer.draw_pixel(center.x, center.y+y, color, 1.0f);
      renderer.draw_pixel(center.x, center.y-y, color, 1.0f);
    }
  } else {
    do {
      renderer.draw_pixel(center.x-x, center.y+y, color, 1.0f);
      renderer.draw_pixel(center.x+x, center.y+y, color, 1.0f);
      renderer.draw_pixel(center.x+x, center.y-y, color, 1.0f);
      renderer.draw_pixel(center.x-x, center.y-y, color, 1.0f);

      error2 = 2*error;

      if(error2 >= (x*2+1)*(long)radiusY*radiusY){
        error += (++x*2+1)*(long)radiusY*radiusY;
      }
      if(error2 <= (y*2+1)*(long)radiusX*radiusX){
        error += (++y*2+1)*(long)radiusX*radiusX;
      }
    }while (x <= 0);

    while (y++ < radiusY) {
      renderer.draw_pixel(center.x, center.y+y, color, 1.0f);
      renderer.draw_pixel(center.x, center.y-y, color, 1.0f);
    }
  }
}

Triangle::Triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t color, bool filled) {
  points[0] = {x0, y0};
  points[1] = {x1, y1};
  points[2] = {x2, y2};
  this->color = color;
  this->filled = filled;
  th = 0;
  border_color = 0;
  has_border = false;
}

Triangle::Triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t color, bool filled, float th, uint32_t border_color) : Triangle(x0, y0, x1, y1, x2, y2, color, filled) {
  this->th = th;
  this->border_color = border_color;
  has_border = true;
}

Triangle::Triangle(float x, float y, float size, uint32_t color, bool filled){
  points[0] = {x + size/2, y};
  points[1] = {x, y + size};
  points[2] = {x + size, y + size};
  this->color = color; 
  this->filled = filled;
}

Triangle::Triangle(float x, float y, float size, uint32_t color, bool filled, float th, uint32_t border_color){
  points[0] = {x + size/2, y};
  points[1] = {x, y + size};
  points[2] = {x + size, y + size};
  this->color = color; 
  this->filled = filled;
  this->th = th;
  this->border_color = border_color;
}

void Triangle::Rotate(float angle_in_degrees){
  float rad = angle_in_degrees * (3.14159265f / 180.0f);

  float s = sin(rad);
  float c = cos(rad);

  float cx = (points[0].x + points[1].x + points[2].x) / 3.0f;
  float cy = (points[0].y + points[1].y + points[2].y) / 3.0f;

  for (int i = 0; i < 3; i++) {
    float tx = points[i].x - cx;
    float ty = points[i].y - cy;

    points[i].x = cx + (tx * c - ty * s);
    points[i].y = cy + (tx * s + ty * c);
  }
}

void Triangle::Scale(float size_in_floats) {
  float cx = (points[0].x + points[1].x + points[2].x) / 3.0f;
  float cy = (points[0].y + points[1].y + points[2].y) / 3.0f;

  for (int i = 0; i < 3; i++) {
    points[i].x = cx + (points[i].x - cx) * size_in_floats;
    points[i].y = cy + (points[i].y - cy) * size_in_floats;
  }
}

void Triangle::Move(float x, float y) {
  for (int i = 0; i < 3; i++) {
    points[i].x += x;
    points[i].y += y;
  }
}

void Triangle::DrawRaw(Renderer& renderer) const {
  float x0 = points[0].x;
  float y0 = points[0].y;
  float x1 = points[1].x;
  float y1 = points[1].y;
  float x2 = points[2].x;
  float y2 = points[2].y;

  if (!has_border) {
    DrawTriangle(renderer, x0, y0, x1, y1, x2, y2, color, filled);
    return;
  }

  if (filled == true){
    float thickness = th;
    if (thickness <= 1){
      thickness = 1;
    }

    float cx = (x0 + x1 + x2) / 3.0f;
    float cy = (y0 + y1 + y2) / 3.0f;

    float thscale = thickness * 5;

    for (int i = 1; i <= floor(thscale); i++) {
      float scale = 1.0f + (0.006f * i);

      float Px0 = cx + scale * (x0 - cx);
      float Px1 = cx + scale * (x1 - cx);
      float Px2 = cx + scale * (x2 - cx);

      float Py0 = cy + scale * (y0 - cy);
      float Py1 = cy + scale * (y1 - cy);
      float Py2 = cy + scale * (y2 - cy);

      renderer.draw_line(Px0, Py0, Px1, Py1, border_color);
      renderer.draw_line(Px1, Py1, Px2, Py2, border_color);
      renderer.draw_line(Px2, Py2, Px0, Py0, border_color);
    }

    DrawTriangle(renderer, x0, y0, x1, y1, x2, y2, color, true);
  } else {
    renderer.draw_line(x0, y0, x1, y1, color);
    renderer.draw_line(x1, y1, x2, y2, color);
    renderer.draw_line(x2, y2, x0, y0, color);

    float thscale = th * 5;
    for (int i = 1; i <= thscale; i++){
      float cx = (x0 + x1 + x2)/3.0f;
      float cy = (y0 + y1 + y2)/3.0f;
      float scale = 1.0f + (0.006f * i);

      float Px0 = cx + scale * (x0 - cx);
      float Px1 = cx + scale * (x1 - cx);
      float Px2 = cx + scale * (x2 - cx);

      float Py0 = cy + scale * (y0 - cy);
      float Py1 = cy + scale * (y1 - cy);
      float Py2 = cy + scale * (y2 - cy);

      renderer.draw_line(Px0, Py0, Px1, Py1, color);
      renderer.draw_line(Px1, Py1, Px2, Py2, color);
      renderer.draw_line(Px2, Py2, Px0, Py0, color);
    }
  }
}

Arc::Arc(float x, float y, float radius, float start_angle, float end_angle, uint32_t color, bool filled) {
  center = {x, y};
  this->radius = radius;
  this->start_angle = start_angle;
  this->end_angle = end_angle;
  this->color = color;
  this->filled = filled;
}

void Arc::Scale(float size_in_floats) {
  radius = radius * size_in_floats;
}

void Arc::Move(float x, float y) {
  center.x += x;
  center.y += y;
}

void Arc::DrawRaw(Renderer& renderer) const {
  float sweep = end_angle - start_angle;

  if (abs(sweep) >= 360.0f) {
    sweep = 360.0f;
  } else {
    while (sweep < 0.0f) {
      sweep += 360.0f;
    }
  }

  if (sweep == 0.0f || radius == 0.0f) {
    return;
  }

  float r = abs(radius);

  float arc_length = r * sweep * (3.14159265f / 180.0f);
  int steps = max(1, static_cast<int>(ceil(arc_length)));

  float previous_x = 0.0f;
  float previous_y = 0.0f;

  for (int i = 0; i <= steps; i++) {
    float angle = start_angle + (sweep * i / steps);
    float rad = angle * (3.14159265f / 180.0f);

    float x = center.x + cos(rad) * r;
    float y = center.y + sin(rad) * r;

    if (i > 0) {
      if (filled) {
        renderer.draw_line(center.x, center.y, x, y, color);
      } else {
        renderer.draw_line(previous_x, previous_y, x, y, color);
      }
    }

    previous_x = x;
    previous_y = y;
  }
}