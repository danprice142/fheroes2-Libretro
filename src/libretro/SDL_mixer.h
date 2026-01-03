// SDL_mixer stub header for libretro builds
#ifndef SDL_MIXER_H_LIBRETRO_STUB
#define SDL_MIXER_H_LIBRETRO_STUB

#include <cstdint>
#include "SDL_rwops.h"

#define MIX_MAX_VOLUME 128
#define MIX_DEFAULT_FORMAT 0x8010
#define MIX_DEFAULT_FREQUENCY 44100
#define MIX_DEFAULT_CHANNELS 2

#define MIX_INIT_FLAC 0x00000001
#define MIX_INIT_MOD 0x00000002
#define MIX_INIT_MP3 0x00000008
#define MIX_INIT_OGG 0x00000010
#define MIX_INIT_MID 0x00000020
#define MIX_INIT_OPUS 0x00000040

typedef struct Mix_Chunk {
    int allocated;
    uint8_t* abuf;
    uint32_t alen;
    uint8_t volume;
} Mix_Chunk;

typedef struct Mix_Music Mix_Music;

// Stub functions
inline int Mix_OpenAudio(int freq, uint16_t format, int channels, int chunksize) { 
    (void)freq; (void)format; (void)channels; (void)chunksize; return 0; 
}
inline void Mix_CloseAudio() {}
inline int Mix_AllocateChannels(int numchans) { (void)numchans; return numchans; }
inline int Mix_PlayChannel(int channel, Mix_Chunk* chunk, int loops) { 
    (void)channel; (void)chunk; (void)loops; return 0; 
}
inline int Mix_HaltChannel(int channel) { (void)channel; return 0; }
inline int Mix_Playing(int channel) { (void)channel; return 0; }
inline int Mix_SetPosition(int channel, int16_t angle, uint8_t distance) { 
    (void)channel; (void)angle; (void)distance; return 1; 
}
inline int Mix_Volume(int channel, int volume) { 
    (void)channel; 
    if (volume < 0) return MIX_MAX_VOLUME;
    return volume; 
}
inline int Mix_VolumeChunk(Mix_Chunk* chunk, int volume) { 
    (void)chunk; 
    if (volume < 0) return MIX_MAX_VOLUME;
    return volume; 
}
inline Mix_Chunk* Mix_LoadWAV_RW(void* src, int freesrc) { (void)src; (void)freesrc; return nullptr; }
inline void Mix_FreeChunk(Mix_Chunk* chunk) { (void)chunk; }
inline Mix_Music* Mix_LoadMUS(const char* file) { (void)file; return nullptr; }
inline Mix_Music* Mix_LoadMUS_RW(void* src, int freesrc) { (void)src; (void)freesrc; return nullptr; }
inline int Mix_PlayMusic(Mix_Music* music, int loops) { (void)music; (void)loops; return 0; }
inline void Mix_FreeMusic(Mix_Music* music) { (void)music; }
inline int Mix_HaltMusic() { return 0; }
inline int Mix_PlayingMusic() { return 0; }
inline int Mix_VolumeMusic(int volume) { (void)volume; return volume; }
inline int Mix_FadeInMusic(Mix_Music* music, int loops, int ms) { 
    (void)music; (void)loops; (void)ms; return 0; 
}
inline int Mix_SetMusicPosition(double position) { (void)position; return 0; }
inline const char* Mix_GetError() { return ""; }
inline void Mix_ChannelFinished(void (*channel_finished)(int channel)) { (void)channel_finished; }
inline void Mix_HookMusicFinished(void (*music_finished)(void)) { (void)music_finished; }
inline int Mix_Init(int flags) { (void)flags; return flags; }
inline int Mix_QuerySpec(int* frequency, uint16_t* format, int* channels) {
    if (frequency) *frequency = MIX_DEFAULT_FREQUENCY;
    if (format) *format = MIX_DEFAULT_FORMAT;
    if (channels) *channels = MIX_DEFAULT_CHANNELS;
    return 1;
}
inline int Mix_FadeInMusicPos(Mix_Music* music, int loops, int ms, double position) {
    (void)music; (void)loops; (void)ms; (void)position; return 0;
}
inline void Mix_Pause(int channel) { (void)channel; }
inline void Mix_Resume(int channel) { (void)channel; }
inline int Mix_SetSoundFonts(const char* paths) { (void)paths; return 1; }
inline void Mix_Quit() {}

#endif
