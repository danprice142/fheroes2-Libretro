// SDL_joystick stub header for libretro builds
#ifndef SDL_JOYSTICK_H_LIBRETRO_STUB
#define SDL_JOYSTICK_H_LIBRETRO_STUB

#include <cstdint>

typedef struct SDL_Joystick SDL_Joystick;
typedef int32_t SDL_JoystickID;

inline int SDL_NumJoysticks() { return 0; }
inline SDL_Joystick* SDL_JoystickOpen(int device_index) { (void)device_index; return nullptr; }
inline void SDL_JoystickClose(SDL_Joystick* joystick) { (void)joystick; }
inline SDL_JoystickID SDL_JoystickInstanceID(SDL_Joystick* joystick) { (void)joystick; return 0; }

#endif
