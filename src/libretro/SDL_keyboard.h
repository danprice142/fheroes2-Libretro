// SDL_keyboard stub header for libretro builds
#ifndef SDL_KEYBOARD_H_LIBRETRO_STUB
#define SDL_KEYBOARD_H_LIBRETRO_STUB

#include <cstdint>

typedef int SDL_Scancode;

inline const uint8_t* SDL_GetKeyboardState(int* numkeys) { 
    static uint8_t keys[512] = {0}; 
    if(numkeys) *numkeys = 512; 
    return keys; 
}
inline int SDL_GetModState() { return 0; }

#endif
