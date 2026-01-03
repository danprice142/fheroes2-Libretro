// SDL_pixels stub header for libretro builds
#ifndef SDL_PIXELS_H_LIBRETRO_STUB
#define SDL_PIXELS_H_LIBRETRO_STUB

#include <cstdint>

#define SDL_PIXELFORMAT_INDEX8 0x13000001
#define SDL_PIXELFORMAT_RGB888 0x16161804
#define SDL_PIXELFORMAT_ARGB8888 0x16362004
#define SDL_PIXELFORMAT_RGBA8888 0x16462004
#define SDL_PIXELFORMAT_BGRA32 0x16762004
#define SDL_PIXELFORMAT_XRGB8888 SDL_PIXELFORMAT_RGB888

#define SDL_ALPHA_OPAQUE 255
#define SDL_ALPHA_TRANSPARENT 0

typedef struct SDL_Color {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} SDL_Color;

typedef struct SDL_Palette {
    int ncolors;
    SDL_Color* colors;
    uint32_t version;
    int refcount;
} SDL_Palette;

typedef struct SDL_PixelFormat {
    uint32_t format;
    SDL_Palette* palette;
    uint8_t BitsPerPixel;
    uint8_t BytesPerPixel;
    uint8_t padding[2];
    uint32_t Rmask;
    uint32_t Gmask;
    uint32_t Bmask;
    uint32_t Amask;
    uint8_t Rloss;
    uint8_t Gloss;
    uint8_t Bloss;
    uint8_t Aloss;
    uint8_t Rshift;
    uint8_t Gshift;
    uint8_t Bshift;
    uint8_t Ashift;
    int refcount;
    struct SDL_PixelFormat* next;
} SDL_PixelFormat;

inline uint32_t SDL_MapRGB(const SDL_PixelFormat* format, uint8_t r, uint8_t g, uint8_t b) {
    (void)format;
    return (0xFF << 24) | (r << 16) | (g << 8) | b;
}

inline uint32_t SDL_MapRGBA(const SDL_PixelFormat* format, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    (void)format;
    return (a << 24) | (r << 16) | (g << 8) | b;
}

inline int SDL_SetPaletteColors(SDL_Palette* palette, const SDL_Color* colors, int firstcolor, int ncolors) {
    (void)palette; (void)colors; (void)firstcolor; (void)ncolors;
    return 0;
}

inline SDL_PixelFormat* SDL_AllocFormat(uint32_t pixel_format) {
    (void)pixel_format;
    return nullptr;
}

inline void SDL_FreeFormat(SDL_PixelFormat* format) {
    (void)format;
}

#endif
