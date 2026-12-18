#pragma once
#include <X11/Xlib.h>
#include <cstdint>

class Renderer;

struct Point{
  float x,y;
};

class Rect{
  protected:
    Point corners[4];
    Point center;
    float x, y, w, l;
    uint32_t color;
    bool filled;
    float th;
    uint32_t border_color;
    float Rtl, Rtr, Rbl, Rbr;

  public:
    Rect(float x, float y, float w, float l, uint32_t color, bool filled); // rectangle  
    Rect(float x, float y, float w, float l, uint32_t color, bool filled, float th, uint32_t border_color);
    Rect(float x, float y, float w, float l, uint32_t color, bool filled, float radius);
    Rect(float x, float y, float w, float l, uint32_t color, bool filled, float radius, float th, uint32_t border_color);
    Rect(float x, float y, float w, float l, uint32_t color, bool filled, float Rtl, float Rtr, float Rbl, float Rbr);
    Rect(float x, float y, float w, float l, uint32_t color, bool filled, float Rtl, float Rtr, float Rbl, float Rbr, float th, uint32_t border_color);
    void Rotate(float angle_in_degrees); //Fixed edges after rotations
    void Scale(float size_in_floats); //DOne
    void Scale(float w, float l); //Keep 1.0 for either one if you dont want one changed for changing w keep l to 1.0 and vice versa //Done
    void Move(float x, float y); //Done
    void Draw(Renderer& renderer) const;
};

class Square : public Rect {
  public:
    Square(float x, float y, float size, uint32_t color, bool filled); // square
    Square(float x, float y, float size, uint32_t color, bool filled, float th, uint32_t border_color); // square with border
};

class Circle {
  private:
    Point center;
    float r;
    uint32_t color;
    bool filled;
    float th;
    uint32_t border_color;
    bool Shrink;
    bool has_border;

  public:
    Circle(float xm, float ym, float r, uint32_t color, bool filled); // circle
    Circle(float xm, float ym, float r, uint32_t color, bool filled, float th, uint32_t border_color, bool Shrink); // circle with border
    void Move(float dx, float dy); //Done
    void Scale(float size_in_floats); //Done
    void Draw(Renderer& renderer) const;
};

class Ellipse {
  private:
    Point center;
    float a, b;
    uint32_t color;
    bool filled;

  public:
    Ellipse(float xm, float ym, float a, float b, uint32_t color, bool filled);
    void Scale(float size_in_floats);
    void Move(float x, float y);
    void Draw(Renderer& renderer) const;
};

class Triangle {
  private:
    Point points[3];
    uint32_t color;
    bool filled;
    float th;
    uint32_t border_color;
    bool has_border;

  public:
    Triangle(float x, float y, float size, uint32_t color, bool filled);
    Triangle(float x, float y, float size, uint32_t color, bool filled, float th, uint32_t border_color);
    Triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t color, bool filled);
    Triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t color, bool filled, float th, uint32_t border_color);
    void Rotate(float angle_in_degrees); //Done
    void Scale(float size_in_floats);    //Done
    void Move(float xnew, float ynew);//Done
    void Draw(Renderer& renderer) const;
};

class Arc {
  private:
    Point center;
    float radius;
    float start_angle;
    float end_angle;

    uint32_t color;
    bool filled;

  public:
    Arc(float x, float y, float radius, float start_angle, float end_angle, uint32_t color, bool filled);

    void Scale(float size_in_floats);
    void Move(float x, float y);
    void Draw(Renderer& renderer) const; //Draw has rasterization gaps bug fix later
};