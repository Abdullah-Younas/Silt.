#include <X11/X.h>
#include <X11/Xlib.h>
#include <iostream>

using namespace std;

int main(){
    
    Display *display = XOpenDisplay(NULL);

    Window window = XCreateSimpleWindow(
        display, 
        XDefaultRootWindow(display), 
        0, 0, 
        800, 600, 
        10, 
        0x00000000, //why ain't the border color visible
        0xFFFFFFFF
    );

    XStoreName(display, window, "Silt.");

    XSelectInput(display, window, KeyPressMask|KeyReleaseMask);

    XMapWindow(display, window);

    bool quit = false;
    while (!quit){
        while (XPending(display) > 0){
            XEvent event = {0};
            XNextEvent(display, &event);
            if (event.type == KeyPress){
                quit = true;
            }

        }
    }

    XCloseDisplay(display);
}