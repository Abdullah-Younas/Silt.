#include "Platform/window.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>

int main() {
  // LIFE CYCLE

  // Initializing window birth
  initialize_window();

  // The window is now running
  run_window();

  // Death of the window
  destroy_window();

  return 0;
}
