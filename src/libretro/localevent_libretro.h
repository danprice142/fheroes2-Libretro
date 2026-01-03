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

#ifndef LOCALEVENT_LIBRETRO_H
#define LOCALEVENT_LIBRETRO_H

#ifdef TARGET_LIBRETRO

#include <cstdint>
#include <atomic>
#include "libretro.h"
#include "math_base.h"

namespace fheroes2
{
    enum class Key : int32_t;
}

namespace fheroes2
{
namespace libretro
{

// Input state from libretro frontend
struct LibretroInputState
{
    // Mouse position (in screen coordinates)
    int32_t mouseX = 320;
    int32_t mouseY = 240;
    int32_t mouseDeltaX = 0;
    int32_t mouseDeltaY = 0;
    
    // Mouse buttons
    bool mouseLeftPressed = false;
    bool mouseLeftReleased = false;
    bool mouseRightPressed = false;
    bool mouseRightReleased = false;
    bool mouseLeftHeld = false;
    bool mouseRightHeld = false;
    bool mouseMiddleHeld = false;
    
    // Mouse wheel
    int32_t mouseWheelY = 0;
    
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
    bool joypadL3 = false;
    bool joypadR3 = false;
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
    
    // Keyboard state
    fheroes2::Key currentKey;
    bool keyPressed = false;
    int32_t keyModifiers = 0;
};

// Libretro input handler
class LibretroInput
{
public:
    static LibretroInput& instance();

    void setInputCallbacks( retro_input_poll_t pollCb, retro_input_state_t stateCb );
    void setKeyboardCallback( retro_keyboard_event_t keyboardCb );
    
    // Poll input from libretro frontend (called from game thread - may have threading issues)
    void pollInput();
    
    // Poll input from main thread - thread-safe, called during runFrame
    void pollInputFromMainThread( retro_input_state_t stateCb );
    
    // Get current input state
    const LibretroInputState& getInputState() const { return _currentInput; }
    
    // Set screen dimensions for coordinate conversion
    void setScreenSize( int width, int height );
    
    // Process input and update LocalEvent
    void processInput();
    
    // Check if quit was requested
    bool isQuitRequested() const { return _quitRequested.load( std::memory_order_relaxed ); }
    void requestQuit() { _quitRequested.store( true, std::memory_order_relaxed ); }
    void clearQuitRequest() { _quitRequested.store( false, std::memory_order_relaxed ); }

private:
    LibretroInput();
    ~LibretroInput() = default;

    LibretroInput( const LibretroInput& ) = delete;
    LibretroInput& operator=( const LibretroInput& ) = delete;

    retro_input_poll_t _inputPollCb{ nullptr };
    retro_input_state_t _inputStateCb{ nullptr };
    retro_keyboard_event_t _keyboardCb{ nullptr };
    
    LibretroInputState _currentInput;
    LibretroInputState _prevInput;
    
    int _screenWidth{ 640 };
    int _screenHeight{ 480 };
    
    std::atomic<bool> _quitRequested{ false };
    
    // Cursor movement speed for gamepad
    static constexpr int CURSOR_SPEED = 8;
    static constexpr int16_t ANALOG_DEADZONE = 8000;
    
    // Convert libretro key to fheroes2 key
    static fheroes2::Key convertKey( unsigned keycode );
    
    // Update mouse position from various input sources
    void updateMouseFromAnalog();
    void updateMouseFromDpad();
    void updateMouseFromPointer();
};

// Initialize libretro input system
void initLibretroInput();

// Get key modifiers
int32_t getLibretroKeyModifiers();

} // namespace libretro
} // namespace fheroes2

#endif // TARGET_LIBRETRO

#endif // LOCALEVENT_LIBRETRO_H
