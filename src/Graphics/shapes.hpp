#pragma once
#include <X11/Xlib.h>
#include <cstdint>
#include <vector>
#include "string"
using namespace std;

class Renderer;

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

struct Point {
  float x, y;
};

struct ShadowData {
  bool enabled = false;
  float offset_x = 0.0f;
  float offset_y = 0.0f;
  uint32_t color = 0x00000088;
  float blur = 0.0f;
  float size = 1.0f;
};
struct ImageData{
  const char* filepath = nullptr;
  float opacity = 1.0f;
  bool enabled = false;
  float x = 0.0f;
  float y = 0.0f;
  float size = 1.0f;

  int w = 0;
  int h = 0;
  vector<uint32_t> pixels;
};

class Shape {
  protected:
    uint32_t color = 0;
    uint32_t border_color = 0;
    ShadowData shadow;
    ImageData image;

    void RenderShadow(Renderer& renderer) const;
    void RenderImage(Renderer& renderer) const;
    virtual void GetBounds(float& x, float& y, float& width, float& height) const = 0;
    virtual vec2 GetTextAnchor() const;
    //virtual bool GetHorizontalSpan(float y, float& left, float& right) const;
    virtual Shape* Clone() const = 0; 

  public:
    virtual ~Shape() = default;

    void Image(const char* filepath, float opacity = 1.0f, float x = 0.0f, float y = 0.0f, float size=1.0f);

    // Single Shadow function shared by ALL shapes
    void Shadow(float offset_x, float offset_y, uint32_t color, float blur, float size = 1.0f) {
      shadow = {true, offset_x, offset_y, color, blur, size};
    }


    virtual void Move(float dx, float dy) = 0;
    virtual void Scale(float size_in_floats) = 0;
    virtual void DrawRaw(Renderer& renderer) const = 0;
    virtual bool Contains(float x, float y) const = 0;

    // Call this to draw the shape (automatically draws shadow first if enabled)
    void Draw(Renderer& renderer) const {
      if (shadow.enabled) {
        RenderShadow(renderer);
      }
      DrawRaw(renderer);
      if (image.enabled){
        RenderImage(renderer);
      }
    }

    void Text(Renderer& renderer, const char* text, uint32_t color, float scale, string allignment);
};

class Rect : public Shape {
  protected:
    Point corners[4];
    Point center;
    float x, y, w, l;
    bool filled;
    float th;
    float Rtl, Rtr, Rbl, Rbr;
    void GetBounds(float& x, float& y, float& width, float& height) const override;
    vec2 GetTextAnchor() const override;
    //bool GetHorizontalSpan(float y, float& left, float& right) const override;
    bool Contains(float x, float y) const override;
    Shape* Clone() const override { 
      return new Rect(*this);
    }

  public:
    Rect(float x, float y, float w, float l, uint32_t color, bool filled);
    Rect(float x, float y, float w, float l, uint32_t color, bool filled, float th, uint32_t border_color);
    Rect(float x, float y, float w, float l, uint32_t color, bool filled, float radius);
    Rect(float x, float y, float w, float l, uint32_t color, bool filled, float radius, float th, uint32_t border_color);
    Rect(float x, float y, float w, float l, uint32_t color, bool filled, float Rtl, float Rtr, float Rbl, float Rbr);
    Rect(float x, float y, float w, float l, uint32_t color, bool filled, float Rtl, float Rtr, float Rbl, float Rbr, float th, uint32_t border_color);

    void Rotate(float angle_in_degrees);
    void Scale(float size_in_floats) override;
    void Scale(float w, float l);
    void Move(float x, float y) override;
    void DrawRaw(Renderer& renderer) const override;
    ~Rect() override = default;
};

class Square : public Rect {
  protected:
    Shape* Clone() const override { return new Square(*this); }
  public:
    Square(float x, float y, float size, uint32_t color, bool filled);
    Square(float x, float y, float size, uint32_t color, bool filled, float th, uint32_t border_color);
};

class Circle : public Shape {
  private:
    Point center;
    float r;
    bool filled;
    float th;
    bool Shrink;
    bool has_border;

  protected:
    void GetBounds(float& x, float& y, float& width, float& height) const override;
    //bool GetHorizontalSpan(float y, float& left, float& right) const override;
    vec2 GetTextAnchor() const override;
    bool Contains(float x, float y) const override;
    Shape* Clone() const override { return new Circle(*this); }

  public:
    Circle(float xm, float ym, float r, uint32_t color, bool filled);
    Circle(float xm, float ym, float r, uint32_t color, bool filled, float th, uint32_t border_color, bool Shrink);
    void Move(float dx, float dy) override;
    void Scale(float size_in_floats) override;
    void DrawRaw(Renderer& renderer) const override;
};

class Ellipse : public Shape {
  private:
    Point center;
    float a, b;
    bool filled;

  protected:
    void GetBounds(float& x, float& y, float& width, float& height) const override;
    //bool GetHorizontalSpan(float y, float& left, float& right) const override;
    vec2 GetTextAnchor() const override;
    bool Contains(float x, float y) const override;
    Shape* Clone() const override { return new Ellipse(*this); }

  public:
    Ellipse(float xm, float ym, float a, float b, uint32_t color, bool filled);
    void Scale(float size_in_floats) override;
    void Move(float x, float y) override;
    void DrawRaw(Renderer& renderer) const override;
};

class Triangle : public Shape {
  private:
    Point points[3];
    bool filled;
    float th;
    bool has_border;

  protected:
    void GetBounds(float& x, float& y, float& width, float& height) const override;
    //bool GetHorizontalSpan(float y, float& left, float& right) const override;
    vec2 GetTextAnchor() const override;
    bool Contains(float x, float y) const override;
    Shape* Clone() const override { return new Triangle(*this); }

  public:
    Triangle(float x, float y, float size, uint32_t color, bool filled);
    Triangle(float x, float y, float size, uint32_t color, bool filled, float th, uint32_t border_color);
    Triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t color, bool filled);
    Triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t color, bool filled, float th, uint32_t border_color);
    void Rotate(float angle_in_degrees);
    void Scale(float size_in_floats) override;
    void Move(float xnew, float ynew) override;
    void DrawRaw(Renderer& renderer) const override;
};

class Arc : public Shape {
  private:
    Point center;
    float radius;
    float start_angle;
    float end_angle;
    bool filled;

  protected:
    void GetBounds(float& x, float& y, float& width, float& height) const override;
    //bool GetHorizontalSpan(float y, float& left, float& right) const override;
    vec2 GetTextAnchor() const override;
    bool Contains(float x, float y) const override;
    Shape* Clone() const override { return new Arc(*this); }

  public:
    Arc(float x, float y, float radius, float start_angle, float end_angle, uint32_t color, bool filled);
    void Scale(float size_in_floats) override;
    void Move(float x, float y) override;
    void DrawRaw(Renderer& renderer) const override;
};
