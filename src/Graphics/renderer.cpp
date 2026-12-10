#include "renderer.h"
#include "framebuffer.h"
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "math.h"
#include <vector>
#include <utility>

#define degree_one 0.017453292

using namespace std;

Renderer::Renderer(Framebuffer *framebuffer) { target = framebuffer; }

//ARCC
void Renderer::draw_arc(int x, int y, int r, uint32_t color, bool filled){
  r = abs(r);
  int xc = -r;
  int yc = 0;
  int error = 2-2*r;

  do {
    draw_pixel(x-xc, y-yc, color);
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
void Renderer::draw_rounded_box(int x, int y, int w, int l, uint32_t color, Bool filled, int r){
  r = abs(r);
  int TLX[2], TRX[2], TRY[2], BRY[2], BRX[2], BLX[2], BLY[2], TLY[2];

  if (filled) {
    for (int py = y + r; py <= y + w - r; py++) {
        draw_line(x, py, x + l, py, color);
    }

    int xc = -r;
    int yc = 0;
    int error = 2 - 2 * r;

    do {
        int left = x + r + xc;
        int right = x + l - r - xc;

        draw_line(left, y + r - yc, right, y + r - yc, color);
        draw_line(left, y + w - r + yc, right, y + w - r + yc, color);

        int e2 = error;

        if (e2 <= yc) {
            error += ++yc * 2 + 1;
        }

        if (e2 > xc || error > yc) {
            error += ++xc * 2 + 1;
        }

    } while (xc < 0);
  } else {

    for(int i = 0; i<4; i++){
      if(i == 0){//top-r
        int xc = -r;
        int yc = 0;
        int error = 2-2*r;
        int tempx = x + l;
        TRX[0] = x + l - r;
        TRX[1] = y;
        TRY[0] = x + l;
        TRY[1] = y + r;
        do {
          draw_pixel(TRX[0]-xc, TRY[1]-yc, color);
          int e2 = error;
          if( e2 <= yc ){
            error += ++yc*2+1;
          }
          if(e2 > xc || error > yc){
            error += ++xc*2+1;
          }
        }while (xc < 0);
      } else if(i == 1){//bottom-r
        int xc = -r;
        int yc = 0;
        int error = 2-2*r;
        int tempx = x + l;
        int tempy = y + w;
        BRX[0] = x + l - r;
        BRX[1] = y + w;
        BRY[0] = x + l;
        BRY[1] = y + w - r;
        do {
          draw_pixel(BRX[0]-xc, BRY[1]+yc, color);
          int e2 = error;
          if( e2 <= yc ){
            error += ++yc*2+1;
          }
          if(e2 > xc || error > yc){
            error += ++xc*2+1;
          }
        }while (xc < 0);
      } else if(i == 2){//bottom-l
        int xc = -r;
        int yc = 0;
        int error = 2-2*r;
        int tempy = y + w;
        BLX[0] = x + r;
        BLX[1] = y + w;
        BLY[0] = x;
        BLY[1] = y + w -r;
        do {
          draw_pixel(BLX[0]+xc, BLY[1]+yc, color);
          int e2 = error;
          if( e2 <= yc ){
            error += ++yc*2+1;
          }
          if(e2 > xc || error > yc){
            error += ++xc*2+1;
          }
        }while (xc < 0);
      } else if(i == 3){//top-l
        int xc = -r;
        int yc = 0;
        int error = 2-2*r;
        TLX[0] = x + r;
        TLX[1] = y;
        TLY[0] = x;
        TLY[1] = y + r;
        do {
          draw_pixel(TLX[0]+xc, TLY[1]-yc, color);
          int e2 = error;
          if( e2 <= yc ){
            error += ++yc*2+1;
          }
          if(e2 > xc || error > yc){
            error += ++xc*2+1;
          }
        }while (xc < 0);
      }
  
    }
    draw_line(TLX[0], TLX[1], TRX[0], TRX[1], color);
    draw_line(TRY[0], TRY[1], BRY[0], BRY[1], color);
    draw_line(BRX[0], BRX[1], BLX[0], BLX[1], color);
    draw_line(BLY[0], BLY[1], TLY[0], TLY[1], color);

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
void Renderer::draw_pixel(int x, int y, uint32_t color) {
  if (x < 0 || y < 0 || x >= target->width || y >= target->height) {
    return;
  }

  target->pixels[y * target->width + x] = color;
}

//A Line
void Renderer::draw_line(int x0, int y0, int x1, int y1, uint32_t color) {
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
      draw_pixel(xm, ym+y, color);
      draw_pixel(xm, ym-y, color);
    }
  } else {
    do {
      draw_pixel(xm-x, ym+y, color);
      draw_pixel(xm+x, ym+y, color);
      draw_pixel(xm+x, ym-y, color);
      draw_pixel(xm-x, ym-y, color);

      error2 = 2*error;

      if(error2 >= (x*2+1)*(long)b*b){
        error += (++x*2+1)*(long)b*b;
      }
      if(error2 <= (y*2+1)*(long)a*a){
        error += (++y*2+1)*(long)a*a;
      }
      }while (x <= 0);

      while (y++ < b) {
      draw_pixel(xm, ym+y, color);
      draw_pixel(xm, ym-y, color);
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
      draw_pixel(xm-x, ym+y, color);
      draw_pixel(xm+x, ym+y, color);
      draw_pixel(xm+x, ym-y, color);
      draw_pixel(xm-x, ym-y, color);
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
        draw_pixel(px, py, color);
      }
    }
  } else {
    int x0 = x;
    int y0 = y;
    int x1 = x+size;
    int y1 = y+size;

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
        draw_pixel(px, py, color);
      }
    }
  } else {
    int x0 = x; 
    int y0 = y;
    int x1 = x + l;
    int y1 = y + w;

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
          draw_pixel(x, y, color);
      }
    }
  } else {
    draw_line(x0, y0, x1, y1, color);
    draw_line(x1, y1, x2, y2, color);
    draw_line(x2, y2, x0, y0, color);
  }
}