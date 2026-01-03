// SDL_events stub header for libretro builds
#ifndef SDL_EVENTS_H_LIBRETRO_STUB
#define SDL_EVENTS_H_LIBRETRO_STUB

#include <cstdint>
#include "SDL_stdinc.h"

// Event types (using #define for MSVC switch/case compatibility)
#define SDL_FIRSTEVENT 0
#define SDL_QUIT 0x100
#define SDL_WINDOWEVENT 0x200
#define SDL_KEYDOWN 0x300
#define SDL_KEYUP 0x301
#define SDL_TEXTEDITING 0x302
#define SDL_TEXTINPUT 0x303
#define SDL_MOUSEMOTION 0x400
#define SDL_MOUSEBUTTONDOWN 0x401
#define SDL_MOUSEBUTTONUP 0x402
#define SDL_MOUSEWHEEL 0x403
#define SDL_JOYAXISMOTION 0x600
#define SDL_JOYBALLMOTION 0x601
#define SDL_JOYHATMOTION 0x602
#define SDL_JOYBUTTONDOWN 0x603
#define SDL_JOYBUTTONUP 0x604
#define SDL_JOYDEVICEADDED 0x605
#define SDL_JOYDEVICEREMOVED 0x606
#define SDL_CONTROLLERAXISMOTION 0x650
#define SDL_CONTROLLERBUTTONDOWN 0x651
#define SDL_CONTROLLERBUTTONUP 0x652
#define SDL_CONTROLLERDEVICEADDED 0x653
#define SDL_CONTROLLERDEVICEREMOVED 0x654
#define SDL_CONTROLLERDEVICEREMAPPED 0x655
#define SDL_FINGERDOWN 0x700
#define SDL_FINGERUP 0x701
#define SDL_FINGERMOTION 0x702
#define SDL_APP_TERMINATING 0x101
#define SDL_APP_LOWMEMORY 0x102
#define SDL_APP_WILLENTERBACKGROUND 0x103
#define SDL_APP_DIDENTERBACKGROUND 0x104
#define SDL_APP_WILLENTERFOREGROUND 0x105
#define SDL_APP_DIDENTERFOREGROUND 0x106
#define SDL_DISPLAYEVENT 0x150
#define SDL_WINDOWEVENT 0x200
#define SDL_SYSWMEVENT 0x201
#define SDL_KEYMAPCHANGED 0x304
#define SDL_CLIPBOARDUPDATE 0x900
#define SDL_DROPFILE 0x1000
#define SDL_DROPTEXT 0x1001
#define SDL_DROPBEGIN 0x1002
#define SDL_DROPCOMPLETE 0x1003
#define SDL_AUDIODEVICEADDED 0x1100
#define SDL_AUDIODEVICEREMOVED 0x1101
#define SDL_SENSORUPDATE 0x1200
#define SDL_RENDER_TARGETS_RESET 0x2000
#define SDL_RENDER_DEVICE_RESET 0x2001
#define SDL_DOLLARGESTURE 0x800
#define SDL_DOLLARRECORD 0x801
#define SDL_MULTIGESTURE 0x802
#define SDL_USEREVENT 0x8000
#define SDL_LASTEVENT 0xFFFF

typedef uint32_t SDL_EventType;

// Window events
typedef enum {
    SDL_WINDOWEVENT_NONE,
    SDL_WINDOWEVENT_SHOWN,
    SDL_WINDOWEVENT_HIDDEN,
    SDL_WINDOWEVENT_EXPOSED,
    SDL_WINDOWEVENT_MOVED,
    SDL_WINDOWEVENT_RESIZED,
    SDL_WINDOWEVENT_SIZE_CHANGED,
    SDL_WINDOWEVENT_MINIMIZED,
    SDL_WINDOWEVENT_MAXIMIZED,
    SDL_WINDOWEVENT_RESTORED,
    SDL_WINDOWEVENT_ENTER,
    SDL_WINDOWEVENT_LEAVE,
    SDL_WINDOWEVENT_FOCUS_GAINED,
    SDL_WINDOWEVENT_FOCUS_LOST,
    SDL_WINDOWEVENT_CLOSE,
    SDL_WINDOWEVENT_TAKE_FOCUS,
    SDL_WINDOWEVENT_HIT_TEST
} SDL_WindowEventID;

typedef struct SDL_Keysym {
    int scancode;
    int sym;
    uint16_t mod;
    uint32_t unused;
} SDL_Keysym;

typedef struct SDL_KeyboardEvent {
    uint32_t type;
    uint32_t timestamp;
    uint32_t windowID;
    uint8_t state;
    uint8_t repeat;
    uint8_t padding2;
    uint8_t padding3;
    SDL_Keysym keysym;
} SDL_KeyboardEvent;

typedef struct SDL_MouseMotionEvent {
    uint32_t type;
    uint32_t timestamp;
    uint32_t windowID;
    uint32_t which;
    uint32_t state;
    int32_t x;
    int32_t y;
    int32_t xrel;
    int32_t yrel;
} SDL_MouseMotionEvent;

typedef struct SDL_MouseButtonEvent {
    uint32_t type;
    uint32_t timestamp;
    uint32_t windowID;
    uint32_t which;
    uint8_t button;
    uint8_t state;
    uint8_t clicks;
    uint8_t padding1;
    int32_t x;
    int32_t y;
} SDL_MouseButtonEvent;

typedef struct SDL_MouseWheelEvent {
    uint32_t type;
    uint32_t timestamp;
    uint32_t windowID;
    uint32_t which;
    int32_t x;
    int32_t y;
    uint32_t direction;
} SDL_MouseWheelEvent;

typedef struct SDL_ControllerAxisEvent {
    uint32_t type;
    uint32_t timestamp;
    int32_t which;
    uint8_t axis;
    uint8_t padding1;
    uint8_t padding2;
    uint8_t padding3;
    int16_t value;
    uint16_t padding4;
} SDL_ControllerAxisEvent;

typedef struct SDL_ControllerButtonEvent {
    uint32_t type;
    uint32_t timestamp;
    int32_t which;
    uint8_t button;
    uint8_t state;
    uint8_t padding1;
    uint8_t padding2;
} SDL_ControllerButtonEvent;

typedef struct SDL_WindowEvent {
    uint32_t type;
    uint32_t timestamp;
    uint32_t windowID;
    uint8_t event;
    uint8_t padding1;
    uint8_t padding2;
    uint8_t padding3;
    int32_t data1;
    int32_t data2;
} SDL_WindowEvent;

typedef struct SDL_JoyDeviceEvent {
    uint32_t type;
    uint32_t timestamp;
    int32_t which;
} SDL_JoyDeviceEvent;

typedef struct SDL_TouchFingerEvent {
    uint32_t type;
    uint32_t timestamp;
    int64_t touchId;
    int64_t fingerId;
    float x;
    float y;
    float dx;
    float dy;
    float pressure;
    uint32_t windowID;
} SDL_TouchFingerEvent;

typedef struct SDL_QuitEvent {
    uint32_t type;
    uint32_t timestamp;
} SDL_QuitEvent;

typedef union SDL_Event {
    uint32_t type;
    SDL_KeyboardEvent key;
    SDL_MouseMotionEvent motion;
    SDL_MouseButtonEvent button;
    SDL_MouseWheelEvent wheel;
    SDL_ControllerAxisEvent caxis;
    SDL_ControllerButtonEvent cbutton;
    SDL_TouchFingerEvent tfinger;
    SDL_WindowEvent window;
    SDL_JoyDeviceEvent jdevice;
    SDL_QuitEvent quit;
    uint8_t padding[56];
} SDL_Event;

// Forward declare libretro input polling
#ifdef __cplusplus
extern "C" {
#endif
int SDL_PollEvent_Libretro(SDL_Event* event);
void SDL_PumpEvents_Libretro();
#ifdef __cplusplus
}
#endif

// Stub functions - route to libretro implementation
inline int SDL_PollEvent(SDL_Event* event) { return SDL_PollEvent_Libretro(event); }
inline int SDL_PushEvent(SDL_Event* event) { (void)event; return 1; }
inline void SDL_PumpEvents() { SDL_PumpEvents_Libretro(); }
inline int SDL_EventState(uint32_t type, int state) { (void)type; (void)state; return state; }

#define SDL_RELEASED 0
#define SDL_PRESSED 1

#define SDL_QUERY -1
#define SDL_IGNORE 0
#define SDL_ENABLE 1

#endif
