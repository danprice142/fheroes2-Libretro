/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2024                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/

#ifndef LIBRETRO_CORE_H
#define LIBRETRO_CORE_H

#include "libretro.h"
#include <cstdint>
#include <string>

namespace LibretroCore {

// Core initialization and deinitialization
bool init();
void deinit();

// Game loading and unloading
bool loadGame(const char* path);
void unloadGame();

// Main loop
void run();
void reset();

// Save state support
size_t serializeSize();
bool serialize(void* data, size_t size);
bool unserialize(const void* data, size_t size);

// AV info
void getSystemAVInfo(struct retro_system_av_info* info);

// Callback setters
void setEnvironment(retro_environment_t cb);
void setVideoRefresh(retro_video_refresh_t cb);
void setAudioSampleBatch(retro_audio_sample_batch_t cb);
void setInputPoll(retro_input_poll_t cb);
void setInputState(retro_input_state_t cb);
void setLogCallback(retro_log_printf_t cb);

// Directory setters
void setSystemDirectory(const char* dir);
void setSaveDirectory(const char* dir);

// Configuration
void updateVariables();

// Video dimensions
constexpr int DEFAULT_WIDTH = 640;
constexpr int DEFAULT_HEIGHT = 480;
constexpr int MAX_WIDTH = 1920;
constexpr int MAX_HEIGHT = 1080;
constexpr double FPS = 60.0;
constexpr double SAMPLE_RATE = 44100.0;

// Input state structure
struct InputState {
    // Mouse position (in screen coordinates)
    int32_t mouseX = 0;
    int32_t mouseY = 0;
    int32_t mouseDeltaX = 0;
    int32_t mouseDeltaY = 0;
    
    // Mouse buttons
    bool mouseLeftPressed = false;
    bool mouseLeftReleased = false;
    bool mouseRightPressed = false;
    bool mouseRightReleased = false;
    bool mouseLeftHeld = false;
    bool mouseRightHeld = false;
    
    // Joypad state
    bool joypadUp = false;
    bool joypadDown = false;
    bool joypadLeft = false;
    bool joypadRight = false;
    bool joypadA = false;
    bool joypadB = false;
    bool joypadX = false;
    bool joypadY = false;
    bool joypadL = false;
    bool joypadR = false;
    bool joypadL2 = false;
    bool joypadR2 = false;
    bool joypadSelect = false;
    bool joypadStart = false;
    
    // Analog sticks
    int16_t leftStickX = 0;
    int16_t leftStickY = 0;
    int16_t rightStickX = 0;
    int16_t rightStickY = 0;
    
    // Pointer/touch state
    int32_t pointerX = 0;
    int32_t pointerY = 0;
    bool pointerPressed = false;
    
    // Keyboard state (basic keys)
    bool keyEscape = false;
    bool keyEnter = false;
    bool keySpace = false;
};

// Get current input state
const InputState& getInputState();

// Video buffer access
uint32_t* getVideoBuffer();
int getVideoWidth();
int getVideoHeight();
int getVideoPitch();

// Audio buffer access
int16_t* getAudioBuffer();
size_t getAudioFrames();

// Logging helper
void log(retro_log_level level, const char* fmt, ...);

} // namespace LibretroCore

#endif // LIBRETRO_CORE_H
