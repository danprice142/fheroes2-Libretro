// SDL_stdinc stub header for libretro builds
#ifndef SDL_STDINC_H_LIBRETRO_STUB
#define SDL_STDINC_H_LIBRETRO_STUB

#include <cstddef>
#include <cstdlib>
#include <cstdint>
#include <cstring>

#define SDLCALL

typedef int8_t Sint8;
typedef uint8_t Uint8;
typedef int16_t Sint16;
typedef uint16_t Uint16;
typedef int32_t Sint32;
typedef uint32_t Uint32;
typedef int64_t Sint64;
typedef uint64_t Uint64;

typedef int SDL_bool;
#define SDL_FALSE 0
#define SDL_TRUE 1

inline void* SDL_malloc(size_t size) { return malloc(size); }
inline void* SDL_calloc(size_t nmemb, size_t size) { return calloc(nmemb, size); }
inline void* SDL_realloc(void* mem, size_t size) { return realloc(mem, size); }
inline void SDL_free(void* mem) { free(mem); }

#ifdef _WIN32
inline char* SDL_strdup(const char* str) { return _strdup(str); }
#else
inline char* SDL_strdup(const char* str) { return strdup(str); }
#endif

#endif
