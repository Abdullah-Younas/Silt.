#include "renderer.h"
#include "framebuffer.h"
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
void Renderer::draw_rounded_box_internal(int x, int y, int w, int l, uint32_t color, Bool filled, int Rtl, int Rtr, int Rbl, int Rbr, int th, uint32_t border_color) {
	if (w <= 0 || l <= 0) return;

	Rtl = max(0, Rtl);
	Rtr = max(0, Rtr);
	Rbl = max(0, Rbl);
	Rbr = max(0, Rbr);

	th = max(0, th);
	th = min(th, min(w, l) / 2);

	float maxRadius = min(w, l) / 2.0f;

	Rtl = min(Rtl, (int)maxRadius);
	Rtr = min(Rtr, (int)maxRadius);
	Rbl = min(Rbl, (int)maxRadius);
	Rbr = min(Rbr, (int)maxRadius);

	auto rounded_sdf = [&](float px, float py, float left, float top, float right, float bottom, int rtl, int rtr, int rbl, int rbr) -> float {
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

	for (int py = y - 1; py <= y + w; py++) {
		for (int px = x - 1; px <= x + l; px++) {

			float fx = px + 0.5f;
			float fy = py + 0.5f;

			float distance = rounded_sdf(fx, fy, x, y, x + l, y + w, Rtl, Rtr, Rbl, Rbr);

			float fillCoverage = 0.0f;
			float borderCoverage = 0.0f;

			float outerCoverage = min(max(0.5f - distance, 0.0f), 1.0f);

			if (th > 0) {
				float innerDistance = rounded_sdf(fx, fy, x + th, y + th, x + l - th, y + w - th, max(0, Rtl - th), max(0, Rtr - th), max(0, Rbl - th), max(0, Rbr - th));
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
void Renderer::draw_rounded_box(int x, int y, int w, int l, uint32_t color, Bool filled, int radius, int th, uint32_t border_color) {
	draw_rounded_box_internal(x, y, w, l, color, filled, radius, radius, radius, radius, th, border_color);
}

void Renderer::draw_rounded_box(int x, int y, int w, int l, uint32_t color, Bool filled, int radius, int th, int Rtl, int Rtr, int Rbl, int Rbr, uint32_t border_color) {
	draw_rounded_box_internal(x, y, w, l, color, filled, Rtl, Rtr, Rbl, Rbr, th, border_color);
}

void Renderer::draw_rounded_box(int x, int y, int w, int l, uint32_t color, Bool filled, int radius, int Rtl, int Rtr, int Rbl, int Rbr) {
	draw_rounded_box_internal(x, y, w, l, color, filled, Rtl, Rtr, Rbl, Rbr, 0, 0);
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
void Renderer::draw_line(int x0, int y0, int x1, int y1, uint32_t color, int th) {

  if (th <= 0) return;

  float dx = static_cast<float>(x1 - x0);
  float dy = static_cast<float>(y1 - y0);

  float length = sqrt(dx * dx + dy * dy);

  if (length == 0.0f) {
    return;
  }

  // Direction vector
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

  int minX = floor(min(min(P1x, P2x), min(P3x, P4x)));
  int maxX = ceil(max(max(P1x, P2x), max(P3x, P4x)));

  int minY = floor(min(min(P1y, P2y), min(P3y, P4y)));
  int maxY = ceil(max(max(P1y, P2y), max(P3y, P4y)));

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

          float projection = relX * dirX + relY * dirY;
          float perpendicular = relX * normalX + relY * normalY;

          if (projection >= 0.0f &&
              projection <= length &&
              abs(perpendicular) <= half) {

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

  //dx, dy -> Direction vector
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
void Renderer::draw_circle( int xm, int ym, int r, uint32_t color, bool filled, int th, uint32_t border_color, bool Shrink) {
  r = abs(r);
  th = max(1, th);

  int inner_radius = Shrink ? max(0, r - th) : r;
  int outer_radius = Shrink ? r : r + th;

  int inner_sq = inner_radius * inner_radius;
  int outer_sq = outer_radius * outer_radius;
  int radius_sq = r * r;

  for (int y = -outer_radius; y <= outer_radius; y++) {
    for (int x = -outer_radius; x <= outer_radius; x++) {
      int distance = x * x + y * y;

      if (distance > outer_sq)
        continue;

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
    
    //Box
    draw_line(x0, y0, x1, y0, color);
    draw_line(x1, y0, x1, y1, color);
    draw_line(x1, y1, x0, y1, color);
    draw_line(x0, y1, x0, y0, color);

  }
}
void Renderer::draw_square(int x, int y, int size, uint32_t color, bool filled, int th, uint32_t border_color) {
  if (filled == true){
    for (int py = y; py < y + size; py++) {
      for (int px = x; px < x + size; px++) {
        draw_pixel(px, py, color, 1.0f);
      }
    }
    for (int i = 0; i < th; i++){
      int x0 = x - i;
      int y0 = y - i;
      int x1 = x+size-1+i;
      int y1 = y+size-1+i;
      draw_line(x0, y0, x1, y0, border_color);
      draw_line(x1, y0, x1, y1, border_color);
      draw_line(x1, y1, x0, y1, border_color);
      draw_line(x0, y1, x0, y0, border_color);
    }
  } else {

    int x0 = x;
    int y0 = y;
    int x1 = x+size-1;
    int y1 = y+size-1;
    
    //Box
    draw_line(x0, y0, x1, y0, color);
    draw_line(x1, y0, x1, y1, color);
    draw_line(x1, y1, x0, y1, color);
    draw_line(x0, y1, x0, y0, color);

    for (int i = 0; i < th; i++){
      int x2 = x - i;
      int y2 = y - i;
      int x3 = x+size-1+i;
      int y3 = y+size-1+i;
      draw_line(x2, y2, x3, y2, border_color);
      draw_line(x3, y2, x3, y3, border_color);
      draw_line(x3, y3, x2, y3, border_color);
      draw_line(x2, y3, x2, y2, border_color);
    }
    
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

    draw_line(x0, y0, x1, y0, color, 1);
    draw_line(x1, y0, x1, y1, color, 1);
    draw_line(x1, y1, x0, y1, color, 1);
    draw_line(x0, y1, x0, y0, color, 1);
  }
}
void Renderer::draw_rectanlge(int x, int y, int w, int l, uint32_t color, bool filled, int th, uint32_t border_color){
  if (filled == true){
    for(int py = y; py < y + w; py++){
      for (int px = x; px < x + l; px++){
        draw_pixel(px, py, color, 1.0f);
      }
    }
    for(int i = 0; i < th; i++){
      int x0 = x - i;
      int y0 = y - i;
      int x1 = x+l-1+i;
      int y1 = y+w-1+i;
      draw_line(x0, y0, x1, y0, border_color);
      draw_line(x1, y0, x1, y1, border_color);
      draw_line(x1, y1, x0, y1, border_color);
      draw_line(x0, y1, x0, y0, border_color);
    }
  } else {
    int x0 = x; 
    int y0 = y;
    int x1 = x + l - 1;
    int y1 = y + w - 1;

    draw_line(x0, y0, x1, y0, color, 1);
    draw_line(x1, y0, x1, y1, color, 1);
    draw_line(x1, y1, x0, y1, color, 1);
    draw_line(x0, y1, x0, y0, color, 1);

    for (int i = 0; i < th; i++){
      int x2 = x - i;
      int y2 = y - i;
      int x3 = x+l-1+i;
      int y3 = y+w-1+i;
      draw_line(x2, y2, x3, y2, border_color);
      draw_line(x3, y2, x3, y3, border_color);
      draw_line(x3, y3, x2, y3, border_color);
      draw_line(x2, y3, x2, y2, border_color);
    }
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
    draw_line(x0, y0, x1, y1, color, 1);
    draw_line(x1, y1, x2, y2, color, 1);
    draw_line(x2, y2, x0, y0, color, 1);
  }
}

void Renderer::draw_triangle(int x0, int y0, int x1, int y1, int x2, int y2, uint32_t color, bool filled, int th, uint32_t border_color){
  if (filled == true){
    if (th <= 1){
      th = 1;
    }

    float cx = (x0 + x1 + x2) / 3.0f;
    float cy = (y0 + y1 + y2) / 3.0f;

    int thscale = th * 5;

    for (int i = 1; i <= thscale; i++) {
      float scale = 1.0f + (0.006f * i);

      int Px0 = (int)roundf(cx + scale * (x0 - cx));
      int Px1 = (int)roundf(cx + scale * (x1 - cx));
      int Px2 = (int)roundf(cx + scale * (x2 - cx));

      int Py0 = (int)roundf(cy + scale * (y0 - cy));
      int Py1 = (int)roundf(cy + scale * (y1 - cy));
      int Py2 = (int)roundf(cy + scale * (y2 - cy));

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

    int thscale = th * 5;
    for (int i = 1; i <= thscale; i++){
      float cx = (x0 + x1 + x2)/3.0f;
      float cy = (y0 + y1 + y2)/3.0f;
      float scale = 1.0f + (0.006f * i);
  
      int Px0 = (int)roundf(cx + scale * (x0 - cx));
      int Px1 = (int)roundf(cx + scale * (x1 - cx));
      int Px2 = (int)roundf(cx + scale * (x2 - cx));
  
      int Py0 = (int)roundf(cy + scale * (y0 - cy));
      int Py1 = (int)roundf(cy + scale * (y1 - cy));
      int Py2 = (int)roundf(cy + scale * (y2 - cy));
  
      draw_line(Px0, Py0, Px1, Py1, color);
      draw_line(Px1, Py1, Px2, Py2, color);
      draw_line(Px2, Py2, Px0, Py0, color);
    }
  }
}