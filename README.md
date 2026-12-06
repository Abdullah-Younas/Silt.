# Silt.
### A lightweight, CPU-rendered GUI framework written from scratch in C++.

---

## 01 — Project Vision

Silt is a native GUI framework designed to deliver modern desktop interfaces on resource-constrained hardware without requiring GPU acceleration.

The objective is to develop an efficient software renderer, widget system, layout engine and styling system from scratch.

**Core principles**

- CPU-only rendering.
- Minimal memory consumption.
- Minimal external dependencies.
- Modern and customizable interfaces.
- Cross-platform architecture.
- Event-driven rendering.
- Support for older hardware.
- No AI-generated implementation code.

---

## 02 — Technology Stack

- Language: C++20
- Build system: CMake + Ninja
- Compiler: GCC / Clang
- Editor: VSCodium
- Linux backend: X11
- Future Linux backend: Wayland
- Windows backend: Win32
- Font rasterization: FreeType
- Text shaping: HarfBuzz
- Debugging: GDB / LLDB
- Profiling: Valgrind / Linux perf
- Version control: Git & GitHub
- Rendering: Custom CPU rasterizer

---

## 03 — Development Roadmap

### Phase 1 — Window & Framebuffer
Estimated duration: 1 week

- [ ] Set up development environment.
- [ ] Configure CMake.
- [ ] Create a native X11 window.
- [ ] Implement the event loop.
- [ ] Handle window closing.
- [ ] Handle window resizing.
- [ ] Understand RGB, RGBA and pixel formats.
- [ ] Allocate a framebuffer in RAM.
- [ ] Draw a single pixel.
- [ ] Present the framebuffer using XPutImage.
- [ ] Separate windowing from rendering logic.

**Outcome:** A functioning native window displaying CPU-rendered pixels.

**Resources**

Xlib Tutorial  
https://tronche.com/gui/x/xlib-tutorial/

Xlib Reference  
https://tronche.com/gui/x/xlib/

CMake Tutorial  
https://cmake.org/cmake/help/latest/guide/tutorial/index.html

X.Org Documentation  
https://www.x.org/ProgrammingDocumentation/

### Phase 2 — Software Rasterizer
Estimated duration: 2 weeks

- [ ] Implement pixel drawing.
- [ ] Implement horizontal and vertical lines.
- [ ] Implement Bresenham's line algorithm.
- [ ] Implement rectangles.
- [ ] Implement filled rectangles.
- [ ] Implement triangles.
- [ ] Implement circles and ellipses.
- [ ] Implement rounded rectangles.
- [ ] Implement clipping.
- [ ] Handle framebuffer boundaries.

**Outcome:** A functional 2D software rendering engine.

**Resources**

Computer Graphics from Scratch  
https://gabrielgambetta.com/computer-graphics-from-scratch/

Scratchapixel  
https://www.scratchapixel.com/

Rasterizing Curves — Alois Zingl  
https://zingl.github.io/Bresenham.pdf

2D Distance Functions  
https://iquilezles.org/articles/distfunctions2d/

### Phase 3 — Advanced Rendering
Estimated duration: 1 week

- [ ] Implement alpha blending.
- [ ] Implement transparency.
- [ ] Implement anti-aliasing.
- [ ] Implement configurable border radius.
- [ ] Implement border thickness.
- [ ] Implement linear gradients.
- [ ] Implement radial gradients.
- [ ] Implement box shadows.
- [ ] Implement image rendering.

**Outcome:** A renderer capable of producing modern, visually polished interfaces.

**Resources**

Compositing and Blending  
https://www.w3.org/TR/compositing-1/

CSS Backgrounds and Borders  
https://www.w3.org/TR/css-backgrounds-3/

Anti-Grain Geometry  
https://agg.sourceforge.net/antigrain.com/

### Phase 4 — Text Rendering
Estimated duration: 2 weeks

- [ ] Understand font formats.
- [ ] Understand glyphs and font metrics.
- [ ] Integrate FreeType.
- [ ] Load TTF and OTF fonts.
- [ ] Render individual characters.
- [ ] Render strings.
- [ ] Implement font sizes.
- [ ] Implement text alignment.
- [ ] Implement glyph caching.
- [ ] Implement text wrapping.
- [ ] Support UTF-8 and Unicode.
- [ ] Integrate HarfBuzz for text shaping.

**Outcome:** A functional and efficient text rendering system.

**Resources**

FreeType Documentation  
https://freetype.org/freetype2/docs/

HarfBuzz Documentation  
https://harfbuzz.github.io/

Unicode Standard  
https://www.unicode.org/standard/standard.html

UTF-8 Specification  
https://www.rfc-editor.org/rfc/rfc3629

### Phase 5 — Event System
Estimated duration: 1 week

- [ ] Handle mouse movement.
- [ ] Handle mouse clicks.
- [ ] Handle mouse scrolling.
- [ ] Handle keyboard input.
- [ ] Implement hit detection.
- [ ] Implement hover states.
- [ ] Implement pressed states.
- [ ] Implement focus management.
- [ ] Implement event propagation.
- [ ] Implement callbacks.

**Outcome:** Interactive interfaces responding to user input.

### Phase 6 — Widget System
Estimated duration: 3 weeks

- [ ] Create a base widget class.
- [ ] Implement parent-child relationships.
- [ ] Implement widget lifecycle management.
- [ ] Implement labels.
- [ ] Implement buttons.
- [ ] Implement checkboxes.
- [ ] Implement radio buttons.
- [ ] Implement sliders.
- [ ] Implement progress bars.
- [ ] Implement text inputs.
- [ ] Implement text selection.
- [ ] Implement dropdown menus.
- [ ] Implement scrollbars.
- [ ] Implement containers.
- [ ] Implement tabs.
- [ ] Implement tooltips.

**Outcome:** A reusable collection of interactive GUI components.

### Phase 7 — Layout Engine
Estimated duration: 2 weeks

- [ ] Implement absolute positioning.
- [ ] Implement margins.
- [ ] Implement padding.
- [ ] Implement horizontal layouts.
- [ ] Implement vertical layouts.
- [ ] Implement minimum and maximum dimensions.
- [ ] Implement automatic sizing.
- [ ] Implement alignment.
- [ ] Implement flexible layouts.
- [ ] Implement nested layouts.
- [ ] Implement responsive resizing.
- [ ] Implement layout invalidation.

**Outcome:** Interfaces that automatically adapt to their content and window dimensions.

**Resources**

CSS Box Model  
https://www.w3.org/TR/css-box-3/

CSS Flexible Box Layout  
https://www.w3.org/TR/css-flexbox-1/

### Phase 8 — Styling Engine
Estimated duration: 2 weeks

- [ ] Define a style property system.
- [ ] Implement background colors.
- [ ] Implement foreground colors.
- [ ] Implement border properties.
- [ ] Implement border radius.
- [ ] Implement font properties.
- [ ] Implement opacity.
- [ ] Implement hover and active styles.
- [ ] Implement style inheritance.
- [ ] Implement reusable themes.
- [ ] Implement light and dark themes.
- [ ] Design a custom stylesheet format.
- [ ] Implement a stylesheet parser.

**Outcome:** Fully customizable interfaces without modifying widget implementation.

**Resources**

Crafting Interpreters  
https://craftinginterpreters.com/

CSS Specifications  
https://www.w3.org/Style/CSS/

### Phase 9 — Performance & Optimization
Estimated duration: 2 weeks

- [ ] Implement dirty rectangle tracking.
- [ ] Implement event-driven rendering.
- [ ] Implement partial framebuffer updates.
- [ ] Implement widget caching.
- [ ] Optimize glyph caching.
- [ ] Optimize memory allocations.
- [ ] Optimize alpha blending.
- [ ] Investigate CPU cache efficiency.
- [ ] Investigate SSE2 and AVX2.
- [ ] Provide scalar fallbacks for older CPUs.
- [ ] Detect and eliminate memory leaks.
- [ ] Profile rendering bottlenecks.
- [ ] Benchmark against existing frameworks.

**Outcome:** An efficient GUI framework optimized for resource-constrained hardware.

**Resources**

Agner Fog Optimization Manuals  
https://www.agner.org/optimize/

Intel Intrinsics Guide  
https://www.intel.com/content/www/us/en/docs/intrinsics-guide/index.html

Valgrind Documentation  
https://valgrind.org/docs/manual/manual.html

Blend2D  
https://blend2d.com/

### Phase 10 — Cross-Platform Support & Release
Estimated duration: 3+ weeks

- [ ] Finalize the platform abstraction layer.
- [ ] Implement Windows Win32 backend.
- [ ] Implement native Wayland backend.
- [ ] Implement clipboard support.
- [ ] Implement high-DPI support.
- [ ] Investigate accessibility support.
- [ ] Implement automated tests.
- [ ] Document the public API.
- [ ] Create example applications.
- [ ] Configure library distribution.
- [ ] Publish benchmarks.
- [ ] Release Silt v0.1.

**Outcome:** A documented, distributable, cross-platform GUI framework.

**Resources**

Microsoft Win32 Documentation  
https://learn.microsoft.com/en-us/windows/win32/

The Wayland Book  
https://wayland-book.com/

---

## 04 — System Architecture

Application
↓
Public C++ API
↓
Widget System
↓
Layout & Styling Engine
↓
CPU Software Rasterizer
↓
Framebuffer
↓
Platform Backend (X11 / Wayland / Win32)
↓
Display

**Core architectural decisions**

- Retained-mode widget architecture.
- Platform-independent rendering engine.
- Platform-specific windowing backends.
- Event-driven rendering instead of continuous rendering.
- Redraw only modified regions.
- Separate rendering, layout and application logic.
- No mandatory GPU APIs.

---

## 05 — Project Structure

- include/ — Public framework headers.
- src/core/ — Core framework functionality.
- src/renderer/ — Software rasterization.
- src/platform/ — Platform abstraction.
- src/platform/x11/ — Linux X11 backend.
- src/platform/wayland/ — Wayland backend.
- src/platform/win32/ — Windows backend.
- src/events/ — Input and event handling.
- src/fonts/ — Font and text rendering.
- src/widgets/ — GUI components.
- src/layout/ — Layout algorithms.
- src/styling/ — Styling and themes.
- examples/ — Example applications.
- benchmarks/ — Performance benchmarks.
- tests/ — Automated tests.
- docs/ — Documentation.

---

## 06 — Performance Targets

These are initial engineering targets, not measured results.

- Simple application memory usage: Under 20 MB.
- Idle CPU usage: Near 0%.
- Application startup time: Under 200 ms.
- Active rendering: 60 FPS for simple interfaces.
- Frame rendering time: Under 16.67 ms.
- Framework binary size: Under 5 MB.
- Dedicated GPU requirement: None.
- Mandatory graphics API: None.

**Development machine**

Acer Predator Helios 300 — Kubuntu.

**Low-end testing machine**

HP EliteBook Folio 1040 G2.

Intel Core i5-5300U, 4 GB RAM.

**Benchmark metrics**

- Memory consumption.
- Idle CPU usage.
- Active CPU usage.
- Rendering latency.
- Input latency.
- Startup time.
- Binary size.
- Energy consumption.
- Performance at different resolutions.

---

## 07 — Research & Reference Projects

Study the architecture and engineering decisions of existing frameworks without copying their implementations.

**LVGL**  
Resource-constrained graphical interfaces.  
https://github.com/lvgl/lvgl

**FLTK**  
Lightweight native desktop applications.  
https://github.com/fltk/fltk

**Nuklear**  
Minimal GUI architecture.  
https://github.com/Immediate-Mode-UI/Nuklear

**Anti-Grain Geometry**  
High-quality software rasterization.  
https://agg.sourceforge.net/antigrain.com/

**Blend2D**  
High-performance CPU-based 2D rendering.  
https://blend2d.com/

**Microwindows**  
Lightweight windowing and graphics systems.  
https://github.com/ghaerr/microwindows

**Qt Widgets**  
Mature desktop widget architecture and software rendering.  
https://doc.qt.io/qt-6/qtwidgets-index.html

---

## 08 — Research Direction

**High-Performance CPU-Based GUI Rendering for Resource-Constrained Desktop Systems**

Investigate whether modern graphical interfaces can be rendered efficiently without mandatory GPU acceleration.

Potential research areas:

- Efficient software rasterization.
- Adaptive dirty rectangle algorithms.
- CPU cache-aware rendering.
- Low-memory widget architectures.
- Efficient anti-aliasing algorithms.
- SIMD-based pixel processing.
- Intelligent framebuffer invalidation.
- Energy-efficient GUI rendering.

Compare Silt against Qt Widgets, FLTK and other relevant frameworks using equivalent applications and reproducible benchmarks.

Publish original research only when meaningful, measurable improvements have been demonstrated.

---

## 09 — Development Principles

- Write all implementation code independently.
- Use official documentation, books and research papers.
- Understand algorithms before implementing them.
- Avoid AI-generated implementation code.
- Avoid unnecessary dependencies.
- Avoid premature optimization.
- Measure performance instead of assuming it.
- Commit each completed milestone.
- Document important architectural decisions.
- Prioritize correctness before speed.
- Keep the framework lightweight.

---

## 10 — Release Milestones

- [ ] M1 — Native window.
- [ ] M2 — First CPU-rendered pixel.
- [ ] M3 — Basic 2D rasterizer.
- [ ] M4 — Rounded rectangles and anti-aliasing.
- [ ] M5 — Text rendering.
- [ ] M6 — First interactive button.
- [ ] M7 — Widget collection.
- [ ] M8 — Layout engine.
- [ ] M9 — Styling engine.
- [ ] M10 — First complete example application.
- [ ] M11 — Performance benchmarks.
- [ ] M12 — Cross-platform support.
- [ ] M13 — Silt v0.1 public release.

---

## Current Objective

Phase 1 — Window & Framebuffer.

Create an 800 × 600 native X11 window, allocate a framebuffer in RAM and display the first CPU-rendered pixel.

Do not begin implementing widgets, layouts or styling until the rendering foundation is functional.

GitHub: https://github.com/Abdullah-Younas/Silt.

**Silt. — Modern interfaces. Minimal hardware.**