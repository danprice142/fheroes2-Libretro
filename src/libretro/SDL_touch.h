// SDL_touch stub header for libretro builds
#ifndef SDL_TOUCH_H_LIBRETRO_STUB
#define SDL_TOUCH_H_LIBRETRO_STUB

#include <cstdint>

typedef int64_t SDL_TouchID;
typedef int64_t SDL_FingerID;

typedef struct SDL_Finger {
    SDL_FingerID id;
    float x;
    float y;
    float pressure;
} SDL_Finger;

inline int SDL_GetNumTouchDevices() { return 0; }
inline SDL_TouchID SDL_GetTouchDevice(int index) { (void)index; return 0; }
inline int SDL_GetNumTouchFingers(SDL_TouchID touchID) { (void)touchID; return 0; }
inline SDL_Finger* SDL_GetTouchFinger(SDL_TouchID touchID, int index) { (void)touchID; (void)index; return nullptr; }

#endif
