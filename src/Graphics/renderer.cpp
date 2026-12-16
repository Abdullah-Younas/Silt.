#include "renderer.h"
#include "framebuffer.h"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "math.h"
#include <cmath>
#include <sys/types.h>
#include <vector>
#include <utility>

#define degree_one 0.017453292

using namespace std;

Renderer::Renderer(Framebuffer *framebuffer) { target = framebuffer; }



//funcs maths
int iPartOfNumber(float x)
{
    return (int)floor(x);
}

float fPartOfNumber(float x)
{
    return x - floor(x);
}

float rfPartOfNumber(float x)
{
    return 1.0f - fPartOfNumber(x);
}

pair<float, float> NormVec(float Ndx, float Ndy){
  float vec = sqrt(Ndx*Ndx + Ndy*Ndy);

  return {Ndx / vec, Ndy / vec};
}

//ARCC
void Renderer::draw_arc(float x, float y, float r, uint32_t color, bool filled){
  r = abs(r);

  int radius = static_cast<int>(round(r));
  int xc = -radius;
  int yc = 0;
  int error = 2-2*radius;

  do {
    draw_pixel(x-xc, y-yc, color, 1.0f);

    int e2 = error;

    if( e2 <= yc ){
      error += ++yc*2+1;
    }
    if(e2 > xc || error > yc){
      error += ++xc*2+1;
    }
  }while (xc < 0);
}

//Border Radius
void Renderer::draw_rounded_box(float x, float y, float w, float l, uint32_t color, Bool filled, float r) {
  if (w <= 0 || l <= 0) return;

  r = abs(r);

  float halfW = l / 2.0f;
  float halfH = w / 2.0f;

  r = min(r, min(halfW, halfH));

  float cx = x + halfW;
  float cy = y + halfH;

  int y_start = static_cast<int>(floor(y - 1));
  int y_end = static_cast<int>(ceil(y + w));
  int x_start = static_cast<int>(floor(x - 1));
  int x_end = static_cast<int>(ceil(x + l));

  for (int py = y_start; py <= y_end; py++) {
    for (int px = x_start; px <= x_end; px++) {

      float fx = px + 0.5f;
      float fy = py + 0.5f;

      float qx = fabs(fx - cx) - (halfW - r);
      float qy = fabs(fy - cy) - (halfH - r);

      float ox = max(qx, 0.0f);
      float oy = max(qy, 0.0f);

      float distance =
          sqrt(ox * ox + oy * oy) +
          min(max(qx, qy), 0.0f) - r;

      float coverage;

      if (filled) {
        coverage = 0.5f - distance;
      } else {
        coverage = 1.0f - fabs(distance + 0.5f);
      }

      coverage = min(max(coverage, 0.0f), 1.0f);

      if (coverage >= 1.0f) {
        draw_pixel(px, py, color, 1.0f);
      } else if (coverage > 0.0f) {
        draw_pixelAA(px, py, color, coverage);
      }
    }
  }
}
void Renderer::draw_rounded_box_internal(float x, float y, float w, float l, uint32_t color, Bool filled, float Rtl, float Rtr, float Rbl, float Rbr, float th, uint32_t border_color) {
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
        draw_pixelAA(px, py, border_color, borderCoverage);
      }

      if (fillCoverage > 0.0f) {
        draw_pixelAA(px, py, color, fillCoverage);
      }
    }
  }
}
void Renderer::draw_rounded_box(float x, float y, float w, float l, uint32_t color, Bool filled, float radius, float th, uint32_t border_color) {
  draw_rounded_box_internal(x, y, w, l, color, filled, radius, radius, radius, radius, th, border_color);
}

void Renderer::draw_rounded_box(float x, float y, float w, float l, uint32_t color, Bool filled, float radius, float th, float Rtl, float Rtr, float Rbl, float Rbr, uint32_t border_color) {
  draw_rounded_box_internal(x, y, w, l, color, filled, Rtl, Rtr, Rbl, Rbr, th, border_color);
}

void Renderer::draw_rounded_box(float x, float y, float w, float l, uint32_t color, Bool filled, float radius, float Rtl, float Rtr, float Rbl, float Rbr) {
  draw_rounded_box_internal(x, y, w, l, color, filled, Rtl, Rtr, Rbl, Rbr, 0.0f, 0);
}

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

  uint8_t r = static_cast<uint8_t>(((color >> 24) & 0xFF) * brightness);
  uint8_t g = static_cast<uint8_t>(((color >> 16) & 0xFF) * brightness);
  uint8_t b = static_cast<uint8_t>(((color >> 8) & 0xFF) * brightness);
  uint8_t a = color & 0xFF;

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

  uint32_t old = target->pixels[py * target->width + px];

  float inv = 1.0f - brightness;

  uint8_t sr = (color >> 24) & 0xFF;
  uint8_t sg = (color >> 16) & 0xFF;
  uint8_t sb = (color >> 8) & 0xFF;

  uint8_t dr = (old >> 24) & 0xFF;
  uint8_t dg = (old >> 16) & 0xFF;
  uint8_t db = (old >> 8) & 0xFF;

  uint8_t r = static_cast<uint8_t>(round(sr * brightness + dr * inv));
  uint8_t g = static_cast<uint8_t>(round(sg * brightness + dg * inv));
  uint8_t b = static_cast<uint8_t>(round(sb * brightness + db * inv));

  target->pixels[py * target->width + px] = (r << 24) | (g << 16) | (b << 8) | 0xFF;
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

//Curvy Circle
void Renderer::draw_ellipse(float xm, float ym, float a, float b, uint32_t color, bool filled){
  a = abs(a);
  b = abs(b);

  int radiusX = static_cast<int>(round(a));
  int radiusY = static_cast<int>(round(b));

  int x = -radiusX;
  int y = 0;

  long a2 = (long)radiusX * radiusX;
  long b2 = (long)radiusY * radiusY;
  long error = (1 + 2 * x) * b2 + x * x;
  long error2;

  if (filled == true){
    do {
      draw_line(xm+x, ym+y, xm-x, ym+y, color);
      draw_line(xm+x, ym-y, xm-x, ym-y, color);

      error2 = 2*error;

      if(error2 >= (x*2+1)*(long)radiusY*radiusY){
        error += (++x*2+1)*(long)radiusY*radiusY;
      }
      if(error2 <= (y*2+1)*(long)radiusX*radiusX){
        error += (++y*2+1)*(long)radiusX*radiusX;
      }
    }while (x <= 0);

    while (y++ < radiusY) {
      draw_pixel(xm, ym+y, color, 1.0f);
      draw_pixel(xm, ym-y, color, 1.0f);
    }
  } else {
    do {
      draw_pixel(xm-x, ym+y, color, 1.0f);
      draw_pixel(xm+x, ym+y, color, 1.0f);
      draw_pixel(xm+x, ym-y, color, 1.0f);
      draw_pixel(xm-x, ym-y, color, 1.0f);

      error2 = 2*error;

      if(error2 >= (x*2+1)*(long)radiusY*radiusY){
        error += (++x*2+1)*(long)radiusY*radiusY;
      }
      if(error2 <= (y*2+1)*(long)radiusX*radiusX){
        error += (++y*2+1)*(long)radiusX*radiusX;
      }
    }while (x <= 0);

    while (y++ < radiusY) {
      draw_pixel(xm, ym+y, color, 1.0f);
      draw_pixel(xm, ym-y, color, 1.0f);
    }
  }
}


//Circle
void Renderer::draw_circle(float xm, float ym, float r, uint32_t color, bool filled) {
  r = abs(r);

  int radius = static_cast<int>(round(r));

  int x = -radius;
  int y = 0;
  int error = 2 - 2 * radius;

  if (filled) {
    do {
      draw_line(xm + x, ym + y, xm - x, ym + y, color);
      draw_line(xm + x, ym - y, xm - x, ym - y, color);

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
      draw_pixel(round(xm - x), round(ym + y), color, 1.0f);
      draw_pixel(round(xm + x), round(ym + y), color, 1.0f);
      draw_pixel(round(xm + x), round(ym - y), color, 1.0f);
      draw_pixel(round(xm - x), round(ym - y), color, 1.0f);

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
void Renderer::draw_circle(float xm, float ym, float r, uint32_t color, bool filled, float th, uint32_t border_color, bool Shrink) {
  r = abs(r);
  th = max(1.0f, th);

  float rth = r - th;

  float inner_radius = Shrink ? max(0.0f, rth) : r;
  float outer_radius = Shrink ? r : r + th;

  float inner_sq = inner_radius * inner_radius;
  float outer_sq = outer_radius * outer_radius;
  float radius_sq = r * r;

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
        draw_pixel(xm + x, ym + y, border_color, 1.0f);
      } else if (filled && inside) {
        draw_pixel(xm + x, ym + y, color, 1.0f);
      }
    }
  }
}

//Drawing a SQUARE BOB
void Renderer::draw_square(float x, float y, float size, uint32_t color, bool filled) {
  if (filled == true){
    int y_py = static_cast<int>(ceil(y));
    int y_y = static_cast<int>(floor(y+size));
    int x_px = static_cast<int>(ceil(x));
    int x_x = static_cast<int>(floor(x+size));
    for (int py = y_py; py < y_y; py++) {
      for (int px = x_px; px < x_x; px++) {
        draw_pixel(px, py, color, 1.0f);
      }
    }
  } else {

    float x0 = x;
    float y0 = y;
    float x1 = x+size-1;
    float y1 = y+size-1;
    
    //Box
    draw_line(x0, y0, x1, y0, color);
    draw_line(x1, y0, x1, y1, color);
    draw_line(x1, y1, x0, y1, color);
    draw_line(x0, y1, x0, y0, color);

  }
}
void Renderer::draw_square(float x, float y, float size, uint32_t color, bool filled, float th, uint32_t border_color) {
  if (filled == true){
    int y_py = static_cast<int>(ceil(y));
    int y_y = static_cast<int>(floor(y+size));
    int x_px = static_cast<int>(ceil(x));
    int x_x = static_cast<int>(floor(x+size));
    for (int py = y_py; py < y_y; py++) {
      for (int px = x_px; px < x_x; px++) {
        draw_pixel(px, py, color, 1.0f);
      }
    }
    for (int i = 0; i < floor(th); i++){
      float x0 = x - i;
      float y0 = y - i;
      float x1 = x+size-1+i;
      float y1 = y+size-1+i;
      draw_line(x0, y0, x1, y0, border_color);
      draw_line(x1, y0, x1, y1, border_color);
      draw_line(x1, y1, x0, y1, border_color);
      draw_line(x0, y1, x0, y0, border_color);
    }
  } else {

    float x0 = x;
    float y0 = y;
    float x1 = x+size-1;
    float y1 = y+size-1;
    
    //Box
    draw_line(x0, y0, x1, y0, color);
    draw_line(x1, y0, x1, y1, color);
    draw_line(x1, y1, x0, y1, color);
    draw_line(x0, y1, x0, y0, color);

    for (int i = 0; i < floor(th); i++){
      float x2 = x - i;
      float y2 = y - i;
      float x3 = x+size-1+i;
      float y3 = y+size-1+i;
      draw_line(x2, y2, x3, y2, border_color);
      draw_line(x3, y2, x3, y3, border_color);
      draw_line(x3, y3, x2, y3, border_color);
      draw_line(x2, y3, x2, y2, border_color);
    }
    
  }
}

//Is this a rectangleeeee
void Renderer::draw_rectangle(float x, float y, float w, float l, uint32_t color, bool filled){
  if (filled == true){
    int y_py = static_cast<int>(ceil(y));
    int y_yw = static_cast<int>(floor(y+w));
    int y_px = static_cast<int>(ceil(x));
    int y_xl = static_cast<int>(floor(x+l));
    for(int py = y_py; py < y_yw; py++){
      for (int px = y_px; px < y_xl; px++){
        draw_pixel(px, py, color, 1.0f);
      }
    }
  } else {
    float x0 = x; 
    float y0 = y;
    float x1 = x + l - 1;
    float y1 = y + w - 1;

    draw_line(x0, y0, x1, y0, color, 1);
    draw_line(x1, y0, x1, y1, color, 1);
    draw_line(x1, y1, x0, y1, color, 1);
    draw_line(x0, y1, x0, y0, color, 1);
  }
}
void Renderer::draw_rectangle(float x, float y, float w, float l, uint32_t color, bool filled, float th, uint32_t border_color){
  if (filled == true){
    int y_py = static_cast<int>(ceil(y));
    int y_yw = static_cast<int>(floor(y+w));
    int y_px = static_cast<int>(ceil(x));
    int y_xl = static_cast<int>(floor(x+l));
    for(int py = y_py; py < y_yw; py++){
      for (int px = y_px; px < y_xl; px++){
        draw_pixel(px, py, color, 1.0f);
      }
    }
    for(int i = 0; i < floor(th); i++){
      float x0 = x - i;
      float y0 = y - i;
      float x1 = x+l-1+i;
      float y1 = y+w-1+i;
      draw_line(x0, y0, x1, y0, border_color);
      draw_line(x1, y0, x1, y1, border_color);
      draw_line(x1, y1, x0, y1, border_color);
      draw_line(x0, y1, x0, y0, border_color);
    }
  } else {
    float x0 = x; 
    float y0 = y;
    float x1 = x + l - 1;
    float y1 = y + w - 1;

    draw_line(x0, y0, x1, y0, color, 1);
    draw_line(x1, y0, x1, y1, color, 1);
    draw_line(x1, y1, x0, y1, color, 1);
    draw_line(x0, y1, x0, y0, color, 1);

    for (int i = 0; i < floor(th); i++){
      float x2 = x - i;
      float y2 = y - i;
      float x3 = x+l-1+i;
      float y3 = y+w-1+i;
      draw_line(x2, y2, x3, y2, border_color);
      draw_line(x3, y2, x3, y3, border_color);
      draw_line(x3, y3, x2, y3, border_color);
      draw_line(x2, y3, x2, y2, border_color);
    }
  }
}

//Thanku https://gabrielgambetta.com/computer-graphics-from-scratch/07-filled-triangles.html
void Renderer::draw_triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t color, bool filled){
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
          draw_pixel(x, y, color, 1.0f);
      }
    }
  } else {
    draw_line(x0, y0, x1, y1, color, 1);
    draw_line(x1, y1, x2, y2, color, 1);
    draw_line(x2, y2, x0, y0, color, 1);
  }
}

void Renderer::draw_triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t color, bool filled, float th, uint32_t border_color){
  if (filled == true){
    if (th <= 1){
      th = 1;
    }

    float cx = (x0 + x1 + x2) / 3.0f;
    float cy = (y0 + y1 + y2) / 3.0f;

    float thscale = th * 5;

    for (int i = 1; i <= floor(thscale); i++) {
      float scale = 1.0f + (0.006f * i);

      float Px0 = cx + scale * (x0 - cx);
      float Px1 = cx + scale * (x1 - cx);
      float Px2 = cx + scale * (x2 - cx);

      float Py0 = cy + scale * (y0 - cy);
      float Py1 = cy + scale * (y1 - cy);
      float Py2 = cy + scale * (y2 - cy);

      draw_line(Px0, Py0, Px1, Py1, border_color);
      draw_line(Px1, Py1, Px2, Py2, border_color);
      draw_line(Px2, Py2, Px0, Py0, border_color);
    }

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

    for (int y = y_s; y <= y_e; y++) {
      int i = y - y_s;
      int x_start = static_cast<int>(ceil(x_left[i]));
      int x_end = static_cast<int>(floor(x_right[i]));
      for (int x = x_start; x <= x_end; x++) {
          draw_pixel(x, y, color, 1.0f);
      }
    }
  } else {

    draw_line(x0, y0, x1, y1, color);
    draw_line(x1, y1, x2, y2, color);
    draw_line(x2, y2, x0, y0, color);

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
  
      draw_line(Px0, Py0, Px1, Py1, color);
      draw_line(Px1, Py1, Px2, Py2, color);
      draw_line(Px2, Py2, Px0, Py0, color);
    }
  }
}