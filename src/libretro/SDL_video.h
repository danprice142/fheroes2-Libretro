// SDL_video stub header for libretro builds
#ifndef SDL_VIDEO_H_LIBRETRO_STUB
#define SDL_VIDEO_H_LIBRETRO_STUB

#include <cstdint>
#include "SDL_stdinc.h"

typedef struct SDL_Window SDL_Window;

typedef struct SDL_DisplayMode {
    uint32_t format;
    int w;
    int h;
    int refresh_rate;
    void* driverdata;
} SDL_DisplayMode;

typedef struct SDL_Rect {
    int x, y;
    int w, h;
} SDL_Rect;

// Window flags
#define SDL_WINDOW_FULLSCREEN 0x00000001
#define SDL_WINDOW_FULLSCREEN_DESKTOP (SDL_WINDOW_FULLSCREEN | 0x00001000)
#define SDL_WINDOW_OPENGL 0x00000002
#define SDL_WINDOW_SHOWN 0x00000004
#define SDL_WINDOW_HIDDEN 0x00000008
#define SDL_WINDOW_BORDERLESS 0x00000010
#define SDL_WINDOW_RESIZABLE 0x00000020
#define SDL_WINDOW_MOUSE_FOCUS 0x00000400

#define SDL_WINDOWPOS_UNDEFINED 0x1FFF0000
#define SDL_WINDOWPOS_CENTERED 0x2FFF0000

#define SDL_DISABLE 0
#define SDL_ENABLE 1

// Stub functions
inline SDL_Window* SDL_CreateWindow(const char* title, int x, int y, int w, int h, uint32_t flags) {
    (void)title; (void)x; (void)y; (void)w; (void)h; (void)flags; return nullptr;
}
inline void SDL_DestroyWindow(SDL_Window* window) { (void)window; }
inline void SDL_SetWindowTitle(SDL_Window* window, const char* title) { (void)window; (void)title; }
inline const char* SDL_GetWindowTitle(SDL_Window* window) { (void)window; return "fheroes2"; }
inline void SDL_SetWindowIcon(SDL_Window* window, void* icon) { (void)window; (void)icon; }
inline void SDL_GetWindowSize(SDL_Window* window, int* w, int* h) { 
    (void)window; if(w) *w = 640; if(h) *h = 480; 
}
inline void SDL_SetWindowSize(SDL_Window* window, int w, int h) { (void)window; (void)w; (void)h; }
inline void SDL_GetWindowPosition(SDL_Window* window, int* x, int* y) {
    (void)window; if(x) *x = 0; if(y) *y = 0;
}
inline void SDL_SetWindowPosition(SDL_Window* window, int x, int y) { (void)window; (void)x; (void)y; }
inline uint32_t SDL_GetWindowFlags(SDL_Window* window) { (void)window; return 0; }
inline int SDL_SetWindowFullscreen(SDL_Window* window, uint32_t flags) { (void)window; (void)flags; return 0; }
inline void SDL_SetWindowGrab(SDL_Window* window, SDL_bool grabbed) { (void)window; (void)grabbed; }
inline int SDL_GetWindowDisplayIndex(SDL_Window* window) { (void)window; return 0; }
inline int SDL_GetNumVideoDisplays() { return 1; }
inline int SDL_GetNumDisplayModes(int displayIndex) { (void)displayIndex; return 1; }
inline int SDL_GetDisplayMode(int displayIndex, int modeIndex, SDL_DisplayMode* mode) {
    (void)displayIndex; (void)modeIndex;
    if (mode) { mode->w = 640; mode->h = 480; mode->refresh_rate = 60; }
    return 0;
}
inline int SDL_GetDesktopDisplayMode(int displayIndex, SDL_DisplayMode* mode) {
    (void)displayIndex;
    if (mode) { mode->w = 1920; mode->h = 1080; mode->refresh_rate = 60; }
    return 0;
}
inline int SDL_GetCurrentDisplayMode(int displayIndex, SDL_DisplayMode* mode) {
    return SDL_GetDesktopDisplayMode(displayIndex, mode);
}
inline int SDL_GetDisplayBounds(int displayIndex, SDL_Rect* rect) {
    (void)displayIndex;
    if (rect) { rect->x = 0; rect->y = 0; rect->w = 1920; rect->h = 1080; }
    return 0;
}

#endif
