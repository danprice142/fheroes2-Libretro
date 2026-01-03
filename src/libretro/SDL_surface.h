// SDL_surface stub header for libretro builds
#ifndef SDL_SURFACE_H_LIBRETRO_STUB
#define SDL_SURFACE_H_LIBRETRO_STUB

#include <cstdint>
#include "SDL_pixels.h"
#include "SDL_video.h"

typedef struct SDL_Surface {
    uint32_t flags;
    SDL_PixelFormat* format;
    int w, h;
    int pitch;
    void* pixels;
    void* userdata;
    int locked;
    void* list_blitmap;
    SDL_Rect clip_rect;
    void* map;
    int refcount;
} SDL_Surface;

// Stub functions
inline SDL_Surface* SDL_CreateRGBSurface(uint32_t flags, int width, int height, int depth,
    uint32_t Rmask, uint32_t Gmask, uint32_t Bmask, uint32_t Amask) {
    (void)flags; (void)width; (void)height; (void)depth;
    (void)Rmask; (void)Gmask; (void)Bmask; (void)Amask;
    return nullptr;
}
inline SDL_Surface* SDL_CreateRGBSurfaceWithFormat(uint32_t flags, int width, int height, int depth, uint32_t format) {
    (void)flags; (void)width; (void)height; (void)depth; (void)format;
    return nullptr;
}
inline void SDL_FreeSurface(SDL_Surface* surface) { (void)surface; }
inline int SDL_LockSurface(SDL_Surface* surface) { (void)surface; return 0; }
inline void SDL_UnlockSurface(SDL_Surface* surface) { (void)surface; }
inline int SDL_SetSurfaceBlendMode(SDL_Surface* surface, int blendMode) { (void)surface; (void)blendMode; return 0; }
inline int SDL_SetColorKey(SDL_Surface* surface, int flag, uint32_t key) { (void)surface; (void)flag; (void)key; return 0; }
inline SDL_Surface* SDL_ConvertSurface(SDL_Surface* src, const SDL_PixelFormat* fmt, uint32_t flags) {
    (void)src; (void)fmt; (void)flags; return nullptr;
}
inline int SDL_SaveBMP(SDL_Surface* surface, const char* file) { (void)surface; (void)file; return 0; }
inline SDL_Surface* SDL_LoadBMP(const char* file) { (void)file; return nullptr; }

#define SDL_MUSTLOCK(surface) 0

#endif
