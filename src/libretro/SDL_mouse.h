// SDL_mouse stub header for libretro builds
#ifndef SDL_MOUSE_H_LIBRETRO_STUB
#define SDL_MOUSE_H_LIBRETRO_STUB

#include <cstdint>

#define SDL_BUTTON_LEFT 1
#define SDL_BUTTON_MIDDLE 2
#define SDL_BUTTON_RIGHT 3
#define SDL_BUTTON_X1 4
#define SDL_BUTTON_X2 5

typedef struct SDL_Cursor SDL_Cursor;
typedef struct SDL_Surface SDL_Surface;

inline uint32_t SDL_GetMouseState(int* x, int* y) { if(x) *x = 0; if(y) *y = 0; return 0; }
inline void SDL_WarpMouseInWindow(void* window, int x, int y) { (void)window; (void)x; (void)y; }
inline int SDL_ShowCursor(int toggle) { (void)toggle; return 0; }
inline SDL_Cursor* SDL_CreateSystemCursor(int id) { (void)id; return nullptr; }
inline SDL_Cursor* SDL_CreateColorCursor(SDL_Surface* surface, int hot_x, int hot_y) { 
    (void)surface; (void)hot_x; (void)hot_y; return nullptr; 
}
inline void SDL_SetCursor(SDL_Cursor* cursor) { (void)cursor; }
inline void SDL_FreeCursor(SDL_Cursor* cursor) { (void)cursor; }

#endif
