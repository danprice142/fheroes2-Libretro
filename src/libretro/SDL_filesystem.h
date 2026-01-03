// SDL_filesystem stub header for libretro builds
#ifndef SDL_FILESYSTEM_H_LIBRETRO_STUB
#define SDL_FILESYSTEM_H_LIBRETRO_STUB

#include <cstdlib>

inline char* SDL_GetBasePath() { return nullptr; }
inline char* SDL_GetPrefPath(const char* org, const char* app) { (void)org; (void)app; return nullptr; }

#endif
