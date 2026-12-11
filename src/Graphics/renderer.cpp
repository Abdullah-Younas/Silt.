#include "renderer.h"
#include "framebuffer.h"
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "math.h"
#include <cmath>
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

//ARCC
void Renderer::draw_arc(int x, int y, int r, uint32_t color, bool filled){
  r = abs(r);
  int xc = -r;
  int yc = 0;
  int error = 2-2*r;

  do {
    draw_pixel(x-xc, y-yc, color, 1.0f);
    r = error;
    if( r <= yc ){
      error += ++yc*2+1;
    }
    if(r > xc || error > yc){
      error += ++xc*2+1;
    }
  }while (xc < 0);
}

//Border Radius
void Renderer::draw_rounded_box(int x, int y, int w, int l, uint32_t color, Bool filled, int r) {
    if (w <= 0 || l <= 0) return;

    r = abs(r);

    float halfW = l / 2.0f;
    float halfH = w / 2.0f;

    r = min(r, static_cast<int>(min(halfW, halfH)));

    float cx = x + halfW;
    float cy = y + halfH;

    for (int py = y - 1; py <= y + w; py++) {
        for (int px = x - 1; px <= x + l; px++) {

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

vector<int> Interpolate(int i0, int d0, int i1, int d1) {
  if (i0 == i1) {
      return { d0 };
  }

  vector<int> values;
  values.reserve(i1 - i0 + 1);

  float a = static_cast<float>(d1 - d0) / (i1 - i0);
  float d = static_cast<float>(d0);

  for (int i = i0; i <= i1; i++) {
      values.push_back(static_cast<int>(round(d)));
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
void Renderer::draw_pixel(int x, int y, uint32_t color, float brightness){
  if (x < 0 || y < 0 || x >= target->width || y >= target->height)
    return;

  if (brightness < 0.0f) brightness = 0.0f;
  if (brightness > 1.0f) brightness = 1.0f;

  uint8_t r = static_cast<uint8_t>(((color >> 24) & 0xFF) * brightness);
  uint8_t g = static_cast<uint8_t>(((color >> 16) & 0xFF) * brightness);
  uint8_t b = static_cast<uint8_t>(((color >> 8) & 0xFF) * brightness);
  uint8_t a = color & 0xFF;

  target->pixels[y * target->width + x] =
    (r << 24) | (g << 16) | (b << 8) | a;
}
void Renderer::draw_pixelAA(int x, int y, uint32_t color, float brightness) {
  if (x < 0 || y < 0 || x >= target->width || y >= target->height) {
    return;
  }

  if (brightness < 0.0f){
    brightness = 0.0f;
  } 
  if (brightness > 1.0f){
    brightness = 1.0f;
  }

  uint32_t old = target->pixels[y * target->width + x];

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

  target->pixels[y * target->width + x] = (r << 24) | (g << 16) | (b << 8) | 0xFF;
}

//A Line (Anti aliased) Thanks https://www.geeksforgeeks.org/dsa/anti-aliased-line-xiaolin-wus-algorithm/
void Renderer::draw_line(int x0, int y0, int x1, int y1, uint32_t color) {

  int steep = abs(y1-y0) > abs(x1-x0);

  if (steep){
    swap(x0, y0);
    swap(x1, y1);
  }
  if (x0 > x1){
    swap(x0, x1);
    swap(y0, y1);
  }

  float dx = x1 - x0;
  float dy = y1 - y0;
  float gradient = (dx == 0.0f) ? 1.0f : dy / dx;

  int xpxl1 = x0;
  int xpxl2 = x1;
  float intersectY = y0;

  if (steep){
    int x;
    for (x = xpxl1; x <= xpxl2; x++){
      draw_pixelAA(iPartOfNumber(intersectY), x, color, rfPartOfNumber(intersectY));
      draw_pixelAA(iPartOfNumber(intersectY) + 1, x, color, fPartOfNumber(intersectY));
      intersectY += gradient;
    }
  }else{
    int x;
    for (x = xpxl1; x <= xpxl2; x++){
      draw_pixelAA(x, iPartOfNumber(intersectY), color, rfPartOfNumber(intersectY));
      draw_pixelAA(x, iPartOfNumber(intersectY) + 1, color, fPartOfNumber(intersectY));
      intersectY += gradient;
    }
  }

  /* non anti aliased
  int dx = x1 - x0;
  dx = abs(dx);
  
  int dy = y1 - y0;
  dy = -abs(dy);
  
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
  draw_pixel(x0, y0, color, 1.0f);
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
  */
}

//Curvy Circle
void Renderer::draw_ellipse(int xm, int ym, int a, int b, uint32_t color, bool filled){
  int x = -a;
  int y = 0;

  long a2 = (long)a * a;
  long b2 = (long)b * b;
  long error = (1 + 2 * x) * b2 + x * x; // Fixes initial error so x actually increments
  long error2;

  if (filled == true){
    do {
      draw_line(xm+x, ym+y, xm-x, ym+y, color);
      draw_line(xm+x, ym-y, xm-x, ym-y, color);
  
      error2 = 2*error;
  
      if(error2 >= (x*2+1)*(long)b*b){
        error += (++x*2+1)*(long)b*b;
      }
      if(error2 <= (y*2+1)*(long)a*a){
        error += (++y*2+1)*(long)a*a;
      }
    }while (x <= 0);
  
    while (y++ < b) {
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

      if(error2 >= (x*2+1)*(long)b*b){
        error += (++x*2+1)*(long)b*b;
      }
      if(error2 <= (y*2+1)*(long)a*a){
        error += (++y*2+1)*(long)a*a;
      }
      }while (x <= 0);

      while (y++ < b) {
      draw_pixel(xm, ym+y, color, 1.0f);
      draw_pixel(xm, ym-y, color, 1.0f);
      }
  }
}


//Circle
void Renderer::draw_circle(int xm, int ym, int r, uint32_t color, bool filled){
  r = abs(r);
  int x = -r;
  int y = 0;
  int error = 2-2*r;

  if (filled == true){
    do {
      draw_line(xm+x, ym+y, xm-x, ym+y, color);
      draw_line(xm+x, ym-y, xm-x, ym-y, color);

      int e2 = error;
      if( e2 <= y ){
      error += ++y*2+1;
      }
      if(e2 > x || error > y){
      error += ++x*2+1;
      }
    }while (x < 0);
  } else {
    do {
      draw_pixel(xm-x, ym+y, color, 1.0f);
      draw_pixel(xm+x, ym+y, color, 1.0f);
      draw_pixel(xm+x, ym-y, color, 1.0f);
      draw_pixel(xm-x, ym-y, color, 1.0f);
      r = error;
      if( r <= y ){
        error += ++y*2+1;
      }
      if(r > x || error > y){
        error += ++x*2+1;
      }
    }while (x < 0);
  }
}

//Drawing a SQUARE BOB
void Renderer::draw_square(int x, int y, int size, uint32_t color, bool filled) {
  if (filled == true){
    for (int py = y; py < y + size; py++) {
      for (int px = x; px < x + size; px++) {
        draw_pixel(px, py, color, 1.0f);
      }
    }
  } else {
    int x0 = x;
    int y0 = y;
    int x1 = x+size-1;
    int y1 = y+size-1;

    draw_line(x0, y0, x1, y0, color);
    draw_line(x1, y0, x1, y1, color);
    draw_line(x1, y1, x0, y1, color);
    draw_line(x0, y1, x0, y0, color);
  }
}

//Is this a rectangleeeee
void Renderer::draw_rectanlge(int x, int y, int w, int l, uint32_t color, bool filled){
  if (filled == true){
    for(int py = y; py < y + w; py++){
      for (int px = x; px < x + l; px++){
        draw_pixel(px, py, color, 1.0f);
      }
    }
  } else {
    int x0 = x; 
    int y0 = y;
    int x1 = x + l - 1;
    int y1 = y + w - 1;

    draw_line(x0, y0, x1, y0, color);
    draw_line(x1, y0, x1, y1, color);
    draw_line(x1, y1, x0, y1, color);
    draw_line(x0, y1, x0, y0, color);
  }
}

//Thanku https://gabrielgambetta.com/computer-graphics-from-scratch/07-filled-triangles.html
void Renderer::draw_triangle(int x0, int y0, int x1, int y1, int x2, int y2, uint32_t color, bool filled){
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
  
    vector<int> x01 = Interpolate(y0, x0, y1, x1);
    vector<int> x12 = Interpolate(y1, x1, y2, x2);
    vector<int> x02 = Interpolate(y0, x0, y2, x2);
  
    if (!x01.empty()) {
      x01.pop_back();
    }
    vector<int> x012 = x01;
    x012.insert(x012.end(), x12.begin(), x12.end());
  
    int m = x012.size() / 2;
    vector<int> x_left;
    vector<int> x_right;
  
    if (x02[m] < x012[m]) {
      x_left = x02;
      x_right = x012;
    } else {
      x_left = x012;
      x_right = x02;
    }
  
    for (int y = y0; y <= y2; y++) {
      for (int x = x_left[y - y0]; x <= x_right[y - y0]; x++) {
          draw_pixel(x, y, color, 1.0f);
      }
    }
  } else {
    draw_line(x0, y0, x1, y1, color);
    draw_line(x1, y1, x2, y2, color);
    draw_line(x2, y2, x0, y0, color);
  }
}