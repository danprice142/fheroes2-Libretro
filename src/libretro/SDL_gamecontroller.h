// SDL_gamecontroller stub header for libretro builds
#ifndef SDL_GAMECONTROLLER_H_LIBRETRO_STUB
#define SDL_GAMECONTROLLER_H_LIBRETRO_STUB

#include <cstdint>

typedef struct SDL_GameController SDL_GameController;

typedef enum {
    SDL_CONTROLLER_AXIS_LEFTX,
    SDL_CONTROLLER_AXIS_LEFTY,
    SDL_CONTROLLER_AXIS_RIGHTX,
    SDL_CONTROLLER_AXIS_RIGHTY,
    SDL_CONTROLLER_AXIS_TRIGGERLEFT,
    SDL_CONTROLLER_AXIS_TRIGGERRIGHT,
    SDL_CONTROLLER_AXIS_MAX
} SDL_GameControllerAxis;

typedef enum {
    SDL_CONTROLLER_BUTTON_A,
    SDL_CONTROLLER_BUTTON_B,
    SDL_CONTROLLER_BUTTON_X,
    SDL_CONTROLLER_BUTTON_Y,
    SDL_CONTROLLER_BUTTON_BACK,
    SDL_CONTROLLER_BUTTON_GUIDE,
    SDL_CONTROLLER_BUTTON_START,
    SDL_CONTROLLER_BUTTON_LEFTSTICK,
    SDL_CONTROLLER_BUTTON_RIGHTSTICK,
    SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
    SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
    SDL_CONTROLLER_BUTTON_DPAD_UP,
    SDL_CONTROLLER_BUTTON_DPAD_DOWN,
    SDL_CONTROLLER_BUTTON_DPAD_LEFT,
    SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
    SDL_CONTROLLER_BUTTON_MAX
} SDL_GameControllerButton;

inline int SDL_IsGameController(int joystick_index) { (void)joystick_index; return 0; }
inline SDL_GameController* SDL_GameControllerOpen(int joystick_index) { (void)joystick_index; return nullptr; }
inline SDL_GameController* SDL_GameControllerFromInstanceID(int32_t joyid) { (void)joyid; return nullptr; }
inline SDL_bool SDL_GameControllerGetAttached(SDL_GameController* gamecontroller) { (void)gamecontroller; return SDL_FALSE; }
inline void SDL_GameControllerClose(SDL_GameController* gamecontroller) { (void)gamecontroller; }
inline int16_t SDL_GameControllerGetAxis(SDL_GameController* gamecontroller, SDL_GameControllerAxis axis) {
    (void)gamecontroller; (void)axis; return 0;
}
inline uint8_t SDL_GameControllerGetButton(SDL_GameController* gamecontroller, SDL_GameControllerButton button) {
    (void)gamecontroller; (void)button; return 0;
}
inline const char* SDL_GameControllerName(SDL_GameController* gamecontroller) { (void)gamecontroller; return ""; }

#endif
