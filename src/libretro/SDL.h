// SDL stub header for libretro builds
#ifndef SDL_H_LIBRETRO_STUB
#define SDL_H_LIBRETRO_STUB

#include <cstdint>

// SDL init flags
#define SDL_INIT_AUDIO      0x00000010
#define SDL_INIT_VIDEO      0x00000020
#define SDL_INIT_GAMECONTROLLER 0x00002000

// SDL functions - stubbed for libretro
inline int SDL_Init(uint32_t flags) { (void)flags; return 0; }
inline void SDL_Quit() {}
inline uint32_t SDL_WasInit(uint32_t flags) { (void)flags; return flags; }

#endif // SDL_H_LIBRETRO_STUB
