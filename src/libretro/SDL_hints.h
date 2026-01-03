// SDL_hints stub header for libretro builds
#ifndef SDL_HINTS_H_LIBRETRO_STUB
#define SDL_HINTS_H_LIBRETRO_STUB

#define SDL_HINT_RENDER_SCALE_QUALITY "SDL_RENDER_SCALE_QUALITY"
#define SDL_HINT_RENDER_VSYNC "SDL_RENDER_VSYNC"
#define SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS "SDL_VIDEO_MINIMIZE_ON_FOCUS_LOSS"
#define SDL_HINT_MOUSE_RELATIVE_MODE_WARP "SDL_MOUSE_RELATIVE_MODE_WARP"
#define SDL_HINT_MOUSE_TOUCH_EVENTS "SDL_MOUSE_TOUCH_EVENTS"
#define SDL_HINT_TOUCH_MOUSE_EVENTS "SDL_TOUCH_MOUSE_EVENTS"

typedef int SDL_bool;

inline SDL_bool SDL_SetHint(const char* name, const char* value) { (void)name; (void)value; return 1; }
inline const char* SDL_GetHint(const char* name) { (void)name; return ""; }

#endif
