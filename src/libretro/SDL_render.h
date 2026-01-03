// SDL_render stub header for libretro builds
#ifndef SDL_RENDER_H_LIBRETRO_STUB
#define SDL_RENDER_H_LIBRETRO_STUB

#include <cstdint>
#include "SDL_video.h"

typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Texture SDL_Texture;
typedef struct SDL_Surface SDL_Surface;

typedef struct SDL_RendererInfo {
    const char* name;
    uint32_t flags;
    uint32_t num_texture_formats;
    uint32_t texture_formats[16];
    int max_texture_width;
    int max_texture_height;
} SDL_RendererInfo;

#define SDL_RENDERER_ACCELERATED 0x00000002
#define SDL_RENDERER_PRESENTVSYNC 0x00000004
#define SDL_RENDERER_TARGETTEXTURE 0x00000008

#define SDL_TEXTUREACCESS_STREAMING 1
#define SDL_TEXTUREACCESS_TARGET 2

// Stub functions
inline SDL_Renderer* SDL_CreateRenderer(SDL_Window* window, int index, uint32_t flags) {
    (void)window; (void)index; (void)flags; return nullptr;
}
inline void SDL_DestroyRenderer(SDL_Renderer* renderer) { (void)renderer; }
inline int SDL_GetNumRenderDrivers() { return 1; }
inline int SDL_GetRenderDriverInfo(int index, SDL_RendererInfo* info) {
    (void)index;
    if (info) {
        info->name = "libretro";
        info->flags = 0;
        info->num_texture_formats = 1;
        info->texture_formats[0] = 0;
        info->max_texture_width = 4096;
        info->max_texture_height = 4096;
    }
    return 0;
}
inline SDL_Texture* SDL_CreateTexture(SDL_Renderer* renderer, uint32_t format, int access, int w, int h) {
    (void)renderer; (void)format; (void)access; (void)w; (void)h; return nullptr;
}
inline SDL_Texture* SDL_CreateTextureFromSurface(SDL_Renderer* renderer, SDL_Surface* surface) {
    (void)renderer; (void)surface; return nullptr;
}
inline void SDL_DestroyTexture(SDL_Texture* texture) { (void)texture; }
inline int SDL_UpdateTexture(SDL_Texture* texture, const SDL_Rect* rect, const void* pixels, int pitch) {
    (void)texture; (void)rect; (void)pixels; (void)pitch; return 0;
}
inline int SDL_SetRenderTarget(SDL_Renderer* renderer, SDL_Texture* texture) {
    (void)renderer; (void)texture; return 0;
}
inline int SDL_RenderClear(SDL_Renderer* renderer) { (void)renderer; return 0; }
inline int SDL_RenderCopy(SDL_Renderer* renderer, SDL_Texture* texture, const SDL_Rect* srcrect, const SDL_Rect* dstrect) {
    (void)renderer; (void)texture; (void)srcrect; (void)dstrect; return 0;
}
inline void SDL_RenderPresent(SDL_Renderer* renderer) { (void)renderer; }
inline int SDL_SetRenderDrawColor(SDL_Renderer* renderer, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    (void)renderer; (void)r; (void)g; (void)b; (void)a; return 0;
}
inline int SDL_RenderSetLogicalSize(SDL_Renderer* renderer, int w, int h) {
    (void)renderer; (void)w; (void)h; return 0;
}
inline void SDL_RenderGetLogicalSize(SDL_Renderer* renderer, int* w, int* h) {
    (void)renderer; if(w) *w = 640; if(h) *h = 480;
}
inline int SDL_RenderSetVSync(SDL_Renderer* renderer, int vsync) {
    (void)renderer; (void)vsync; return 0;
}

#endif
