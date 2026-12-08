#include "window.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>

int main() {

  initialize_window();

  run_window();

  destroy_window();

  return 0;
}
