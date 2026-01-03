// SDL_rwops stub header for libretro builds
#ifndef SDL_RWOPS_H_LIBRETRO_STUB
#define SDL_RWOPS_H_LIBRETRO_STUB

#include <cstdint>
#include <cstddef>

typedef struct SDL_RWops {
    int (*read)(struct SDL_RWops* context, void* ptr, int size, int maxnum);
    int (*write)(struct SDL_RWops* context, const void* ptr, int size, int num);
    int (*close)(struct SDL_RWops* context);
    void* hidden;
} SDL_RWops;

inline SDL_RWops* SDL_RWFromMem(void* mem, int size) { (void)mem; (void)size; return nullptr; }
inline SDL_RWops* SDL_RWFromConstMem(const void* mem, int size) { (void)mem; (void)size; return nullptr; }
inline int SDL_RWclose(SDL_RWops* context) { (void)context; return 0; }
inline void SDL_FreeRW(SDL_RWops* area) { (void)area; }

#endif
