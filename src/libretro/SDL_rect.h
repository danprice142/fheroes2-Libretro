// SDL_rect stub header for libretro builds
#ifndef SDL_RECT_H_LIBRETRO_STUB
#define SDL_RECT_H_LIBRETRO_STUB

#include "SDL_video.h"  // SDL_Rect is defined there

typedef struct SDL_Point {
    int x;
    int y;
} SDL_Point;

inline SDL_bool SDL_PointInRect(const SDL_Point* p, const SDL_Rect* r) {
    return ((p->x >= r->x) && (p->x < (r->x + r->w)) &&
            (p->y >= r->y) && (p->y < (r->y + r->h))) ? SDL_TRUE : SDL_FALSE;
}

#endif
