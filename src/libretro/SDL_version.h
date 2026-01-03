// SDL_version stub header for libretro builds
#ifndef SDL_VERSION_H_LIBRETRO_STUB
#define SDL_VERSION_H_LIBRETRO_STUB

#define SDL_MAJOR_VERSION 2
#define SDL_MINOR_VERSION 0
#define SDL_PATCHLEVEL 20

#define SDL_VERSION(x) \
    (x)->major = SDL_MAJOR_VERSION; \
    (x)->minor = SDL_MINOR_VERSION; \
    (x)->patch = SDL_PATCHLEVEL;

#define SDL_VERSION_ATLEAST(X, Y, Z) \
    ((SDL_MAJOR_VERSION >= X) && \
     (SDL_MAJOR_VERSION > X || SDL_MINOR_VERSION >= Y) && \
     (SDL_MAJOR_VERSION > X || SDL_MINOR_VERSION > Y || SDL_PATCHLEVEL >= Z))

typedef struct SDL_version {
    unsigned char major;
    unsigned char minor;
    unsigned char patch;
} SDL_version;

inline void SDL_GetVersion(SDL_version* ver) {
    if (ver) { ver->major = 2; ver->minor = 0; ver->patch = 20; }
}

#endif
