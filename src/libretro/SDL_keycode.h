// SDL_keycode stub header for libretro builds
#ifndef SDL_KEYCODE_H_LIBRETRO_STUB
#define SDL_KEYCODE_H_LIBRETRO_STUB

#include <cstdint>

typedef int32_t SDL_Keycode;

// Key modifiers
#define KMOD_NONE 0x0000
#define KMOD_LSHIFT 0x0001
#define KMOD_RSHIFT 0x0002
#define KMOD_LCTRL 0x0040
#define KMOD_RCTRL 0x0080
#define KMOD_LALT 0x0100
#define KMOD_RALT 0x0200
#define KMOD_CAPS 0x2000
#define KMOD_NUM 0x1000
#define KMOD_SHIFT (KMOD_LSHIFT | KMOD_RSHIFT)
#define KMOD_CTRL (KMOD_LCTRL | KMOD_RCTRL)
#define KMOD_ALT (KMOD_LALT | KMOD_RALT)

// Key codes
#define SDLK_UNKNOWN 0
#define SDLK_RETURN '\r'
#define SDLK_ESCAPE '\x1B'
#define SDLK_BACKSPACE '\b'
#define SDLK_TAB '\t'
#define SDLK_SPACE ' '
#define SDLK_EXCLAIM '!'
#define SDLK_QUOTEDBL '"'
#define SDLK_HASH '#'
#define SDLK_DOLLAR '$'
#define SDLK_AMPERSAND '&'
#define SDLK_QUOTE '\''
#define SDLK_BACKQUOTE '`'
#define SDLK_LEFTPAREN '('
#define SDLK_RIGHTPAREN ')'
#define SDLK_ASTERISK '*'
#define SDLK_PLUS '+'
#define SDLK_COMMA ','
#define SDLK_MINUS '-'
#define SDLK_PERIOD '.'
#define SDLK_SLASH '/'
#define SDLK_COLON ':'
#define SDLK_SEMICOLON ';'
#define SDLK_LESS '<'
#define SDLK_EQUALS '='
#define SDLK_GREATER '>'
#define SDLK_QUESTION '?'
#define SDLK_AT '@'
#define SDLK_LEFTBRACKET '['
#define SDLK_BACKSLASH '\\'
#define SDLK_RIGHTBRACKET ']'
#define SDLK_CARET '^'
#define SDLK_UNDERSCORE '_'
#define SDLK_DELETE '\x7F'

#define SDLK_0 48
#define SDLK_1 49
#define SDLK_2 50
#define SDLK_3 51
#define SDLK_4 52
#define SDLK_5 53
#define SDLK_6 54
#define SDLK_7 55
#define SDLK_8 56
#define SDLK_9 57

#define SDLK_a 97
#define SDLK_b 98
#define SDLK_c 99
#define SDLK_d 100
#define SDLK_e 101
#define SDLK_f 102
#define SDLK_g 103
#define SDLK_h 104
#define SDLK_i 105
#define SDLK_j 106
#define SDLK_k 107
#define SDLK_l 108
#define SDLK_m 109
#define SDLK_n 110
#define SDLK_o 111
#define SDLK_p 112
#define SDLK_q 113
#define SDLK_r 114
#define SDLK_s 115
#define SDLK_t 116
#define SDLK_u 117
#define SDLK_v 118
#define SDLK_w 119
#define SDLK_x 120
#define SDLK_y 121
#define SDLK_z 122

#define SDLK_UP 0x40000052
#define SDLK_DOWN 0x40000051
#define SDLK_LEFT 0x40000050
#define SDLK_RIGHT 0x4000004F
#define SDLK_PAGEUP 0x4000004B
#define SDLK_PAGEDOWN 0x4000004E
#define SDLK_HOME 0x4000004A
#define SDLK_END 0x4000004D
#define SDLK_INSERT 0x40000049

#define SDLK_F1 0x4000003A
#define SDLK_F2 0x4000003B
#define SDLK_F3 0x4000003C
#define SDLK_F4 0x4000003D
#define SDLK_F5 0x4000003E
#define SDLK_F6 0x4000003F
#define SDLK_F7 0x40000040
#define SDLK_F8 0x40000041
#define SDLK_F9 0x40000042
#define SDLK_F10 0x40000043
#define SDLK_F11 0x40000044
#define SDLK_F12 0x40000045

#define SDLK_LSHIFT 0x400000E1
#define SDLK_RSHIFT 0x400000E5
#define SDLK_LCTRL 0x400000E0
#define SDLK_RCTRL 0x400000E4
#define SDLK_LALT 0x400000E2
#define SDLK_RALT 0x400000E6
#define SDLK_CAPSLOCK 0x40000039

#define SDLK_KP_0 0x40000062
#define SDLK_KP_1 0x40000059
#define SDLK_KP_2 0x4000005A
#define SDLK_KP_3 0x4000005B
#define SDLK_KP_4 0x4000005C
#define SDLK_KP_5 0x4000005D
#define SDLK_KP_6 0x4000005E
#define SDLK_KP_7 0x4000005F
#define SDLK_KP_8 0x40000060
#define SDLK_KP_9 0x40000061
#define SDLK_KP_ENTER 0x40000058
#define SDLK_KP_PERIOD 0x40000063
#define SDLK_KP_DIVIDE 0x40000054
#define SDLK_KP_MULTIPLY 0x40000055
#define SDLK_KP_MINUS 0x40000056
#define SDLK_KP_PLUS 0x40000057
#define SDLK_KP_EQUALS 0x40000067

#define SDLK_PRINTSCREEN 0x40000046

inline const char* SDL_GetKeyName(SDL_Keycode key) { (void)key; return ""; }

#endif
