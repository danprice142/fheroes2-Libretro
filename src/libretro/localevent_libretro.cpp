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

#ifdef TARGET_LIBRETRO

#include "localevent_libretro.h"
#include "localevent.h"

#include <algorithm>
#include <cmath>
#include <mutex>

namespace fheroes2
{
namespace libretro
{

LibretroInput& LibretroInput::instance()
{
    static LibretroInput instance;
    return instance;
}

LibretroInput::LibretroInput()
{
    _currentInput.currentKey = fheroes2::Key::NONE;
}

void LibretroInput::setInputCallbacks( retro_input_poll_t pollCb, retro_input_state_t stateCb )
{
    _inputPollCb = pollCb;
    _inputStateCb = stateCb;
    // Debug: callbacks set
}

void LibretroInput::setKeyboardCallback( retro_keyboard_event_t keyboardCb )
{
    _keyboardCb = keyboardCb;
}

void LibretroInput::setScreenSize( int width, int height )
{
    _screenWidth = width > 0 ? width : 640;
    _screenHeight = height > 0 ? height : 480;
    
    // Center mouse if not set
    if ( _currentInput.mouseX == 320 && _currentInput.mouseY == 240 ) {
        _currentInput.mouseX = _screenWidth / 2;
        _currentInput.mouseY = _screenHeight / 2;
    }
}

static int s_pollMissCount = 0;
static int s_pollSuccessCount = 0;
static std::mutex s_inputMutex;

// Pending events that haven't been consumed yet (namespace scope)
static bool s_pendingLeftPress = false;
static bool s_pendingLeftRelease = false;
static bool s_pendingRightPress = false;
static bool s_pendingRightRelease = false;
static bool s_pendingKeyPress = false;
static fheroes2::Key s_pendingKey = static_cast<fheroes2::Key>( 0 ); // KEY_NONE

// Accessor functions for extern "C" code
bool getPendingLeftPress() { return s_pendingLeftPress; }
void clearPendingLeftPress() { s_pendingLeftPress = false; }
bool getPendingLeftRelease() { return s_pendingLeftRelease; }
void clearPendingLeftRelease() { s_pendingLeftRelease = false; }
bool getPendingRightPress() { return s_pendingRightPress; }
void clearPendingRightPress() { s_pendingRightPress = false; }
bool getPendingRightRelease() { return s_pendingRightRelease; }
void clearPendingRightRelease() { s_pendingRightRelease = false; }
bool getPendingKeyPress() { return s_pendingKeyPress; }
void clearPendingKeyPress() { s_pendingKeyPress = false; }
fheroes2::Key getPendingKey() { return s_pendingKey; }
void clearPendingKey() { s_pendingKey = static_cast<fheroes2::Key>( 0 ); }

// Flag to reset SDL pump state - set by main thread
static bool s_newFrameStarted = false;
void signalNewFrame() { s_newFrameStarted = true; }
bool consumeNewFrameSignal() { bool val = s_newFrameStarted; s_newFrameStarted = false; return val; }

void LibretroInput::pollInputFromMainThread( retro_input_state_t stateCb )
{
    if ( !stateCb ) return;
    
    // Signal that a new frame has started - game thread will reset pump state
    s_newFrameStarted = true;
    
    std::lock_guard<std::mutex> lock( s_inputMutex );
    
    // Save previous state
    _prevInput = _currentInput;
    
    // Reset per-frame states
    _currentInput.mouseLeftPressed = false;
    _currentInput.mouseLeftReleased = false;
    _currentInput.mouseRightPressed = false;
    _currentInput.mouseRightReleased = false;
    _currentInput.mouseDeltaX = 0;
    _currentInput.mouseDeltaY = 0;
    _currentInput.mouseWheelY = 0;
    _currentInput.keyPressed = false;

    // Poll joypad buttons
    _currentInput.joypadUp = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_UP ) != 0;
    _currentInput.joypadDown = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_DOWN ) != 0;
    _currentInput.joypadLeft = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_LEFT ) != 0;
    _currentInput.joypadRight = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_RIGHT ) != 0;
    _currentInput.joypadA = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_A ) != 0;
    _currentInput.joypadB = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_B ) != 0;
    _currentInput.joypadX = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_X ) != 0;
    _currentInput.joypadY = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_Y ) != 0;
    _currentInput.joypadL = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_L ) != 0;
    _currentInput.joypadR = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_R ) != 0;
    _currentInput.joypadL2 = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_L2 ) != 0;
    _currentInput.joypadR2 = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_R2 ) != 0;
    _currentInput.joypadL3 = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_L3 ) != 0;
    _currentInput.joypadR3 = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_R3 ) != 0;
    _currentInput.joypadSelect = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_SELECT ) != 0;
    _currentInput.joypadStart = stateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_START ) != 0;

    // Poll analog sticks
    _currentInput.leftStickX = stateCb( 0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_X );
    _currentInput.leftStickY = stateCb( 0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_Y );
    _currentInput.rightStickX = stateCb( 0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_X );
    _currentInput.rightStickY = stateCb( 0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_Y );

    // Poll mouse
    int16_t mouseDx = stateCb( 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_X );
    int16_t mouseDy = stateCb( 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_Y );
    _currentInput.mouseDeltaX = mouseDx;
    _currentInput.mouseDeltaY = mouseDy;
    _currentInput.mouseX += mouseDx;
    _currentInput.mouseY += mouseDy;

    bool prevLeftHeld = _prevInput.mouseLeftHeld;
    bool prevRightHeld = _prevInput.mouseRightHeld;

    _currentInput.mouseLeftHeld = stateCb( 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_LEFT ) != 0;
    _currentInput.mouseRightHeld = stateCb( 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_RIGHT ) != 0;
    _currentInput.mouseMiddleHeld = stateCb( 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_MIDDLE ) != 0;

    // Detect press/release transitions
    _currentInput.mouseLeftPressed = _currentInput.mouseLeftHeld && !prevLeftHeld;
    _currentInput.mouseLeftReleased = !_currentInput.mouseLeftHeld && prevLeftHeld;
    _currentInput.mouseRightPressed = _currentInput.mouseRightHeld && !prevRightHeld;
    _currentInput.mouseRightReleased = !_currentInput.mouseRightHeld && prevRightHeld;

    // Mouse wheel
    if ( stateCb( 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_WHEELUP ) ) {
        _currentInput.mouseWheelY = 1;
    }
    else if ( stateCb( 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_WHEELDOWN ) ) {
        _currentInput.mouseWheelY = -1;
    }

    // Poll pointer/touch
    int16_t pointerX = stateCb( 0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_X );
    int16_t pointerY = stateCb( 0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_Y );
    _currentInput.pointerPressed = stateCb( 0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_PRESSED ) != 0;

    // Convert pointer coordinates from [-0x7fff, 0x7fff] to screen coordinates
    if ( _currentInput.pointerPressed ) {
        _currentInput.pointerX = ( ( pointerX + 0x7fff ) * _screenWidth ) / 0xffff;
        _currentInput.pointerY = ( ( pointerY + 0x7fff ) * _screenHeight ) / 0xffff;
    }

    // Update mouse from various input sources
    // Only use pointer/analog/dpad if hardware mouse is not actively being used
    const bool hardwareMouseActive = ( mouseDx != 0 || mouseDy != 0 || _currentInput.mouseLeftHeld || _currentInput.mouseRightHeld );
    
    if ( !hardwareMouseActive ) {
        updateMouseFromPointer();
        updateMouseFromAnalog();
        updateMouseFromDpad();
    }

    // Clamp mouse position
    _currentInput.mouseX = std::clamp( _currentInput.mouseX, 0, _screenWidth - 1 );
    _currentInput.mouseY = std::clamp( _currentInput.mouseY, 0, _screenHeight - 1 );

    // Map joypad buttons to mouse clicks
    // A = left click, B = right click
    if ( _currentInput.joypadA && !_prevInput.joypadA ) {
        _currentInput.mouseLeftPressed = true;
        _currentInput.mouseLeftHeld = true;
        s_pendingLeftPress = true; // Queue for game thread
    }
    if ( !_currentInput.joypadA && _prevInput.joypadA ) {
        _currentInput.mouseLeftReleased = true;
        _currentInput.mouseLeftHeld = false;
        s_pendingLeftRelease = true; // Queue for game thread
    }
    if ( _currentInput.joypadA ) {
        _currentInput.mouseLeftHeld = true;
    }

    if ( _currentInput.joypadB && !_prevInput.joypadB ) {
        _currentInput.mouseRightPressed = true;
        _currentInput.mouseRightHeld = true;
        s_pendingRightPress = true; // Queue for game thread
    }
    if ( !_currentInput.joypadB && _prevInput.joypadB ) {
        _currentInput.mouseRightReleased = true;
        _currentInput.mouseRightHeld = false;
        s_pendingRightRelease = true; // Queue for game thread
    }
    if ( _currentInput.joypadB ) {
        _currentInput.mouseRightHeld = true;
    }

    // Also queue actual mouse button clicks
    if ( _currentInput.mouseLeftPressed ) {
        s_pendingLeftPress = true;
    }
    if ( _currentInput.mouseLeftReleased ) {
        s_pendingLeftRelease = true;
    }
    if ( _currentInput.mouseRightPressed ) {
        s_pendingRightPress = true;
    }
    if ( _currentInput.mouseRightReleased ) {
        s_pendingRightRelease = true;
    }

    // Map shoulder buttons to scroll
    if ( _currentInput.joypadL ) {
        _currentInput.mouseWheelY = 1;
    }
    if ( _currentInput.joypadR ) {
        _currentInput.mouseWheelY = -1;
    }

    // Map Start to Escape
    if ( _currentInput.joypadStart && !_prevInput.joypadStart ) {
        _currentInput.currentKey = fheroes2::Key::KEY_ESCAPE;
        _currentInput.keyPressed = true;
        s_pendingKeyPress = true;
        s_pendingKey = fheroes2::Key::KEY_ESCAPE;
    }

    // Map Select to Enter
    if ( _currentInput.joypadSelect && !_prevInput.joypadSelect ) {
        _currentInput.currentKey = fheroes2::Key::KEY_ENTER;
        _currentInput.keyPressed = true;
        s_pendingKeyPress = true;
        s_pendingKey = fheroes2::Key::KEY_ENTER;
    }

    // Map X to Space
    if ( _currentInput.joypadX && !_prevInput.joypadX ) {
        _currentInput.currentKey = fheroes2::Key::KEY_SPACE;
        _currentInput.keyPressed = true;
        s_pendingKeyPress = true;
        s_pendingKey = fheroes2::Key::KEY_SPACE;
    }

    // Map Y to F1 (help)
    if ( _currentInput.joypadY && !_prevInput.joypadY ) {
        _currentInput.currentKey = fheroes2::Key::KEY_F1;
        _currentInput.keyPressed = true;
        s_pendingKeyPress = true;
        s_pendingKey = fheroes2::Key::KEY_F1;
    }
    
    s_pollSuccessCount++;
}

void LibretroInput::pollInput()
{
    // This method is called from game thread - just read the already-polled state
    // The actual polling happens in pollInputFromMainThread from the main thread
    s_pollMissCount++; // Track that this old method was called
    return;

    // Poll joypad buttons
    _currentInput.joypadUp = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_UP ) != 0;
    _currentInput.joypadDown = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_DOWN ) != 0;
    _currentInput.joypadLeft = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_LEFT ) != 0;
    _currentInput.joypadRight = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_RIGHT ) != 0;
    _currentInput.joypadA = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_A ) != 0;
    _currentInput.joypadB = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_B ) != 0;
    _currentInput.joypadX = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_X ) != 0;
    _currentInput.joypadY = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_Y ) != 0;
    _currentInput.joypadL = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_L ) != 0;
    _currentInput.joypadR = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_R ) != 0;
    _currentInput.joypadL2 = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_L2 ) != 0;
    _currentInput.joypadR2 = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_R2 ) != 0;
    _currentInput.joypadL3 = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_L3 ) != 0;
    _currentInput.joypadR3 = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_R3 ) != 0;
    _currentInput.joypadSelect = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_SELECT ) != 0;
    _currentInput.joypadStart = _inputStateCb( 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_START ) != 0;

    // Poll analog sticks
    _currentInput.leftStickX = _inputStateCb( 0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_X );
    _currentInput.leftStickY = _inputStateCb( 0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_Y );
    _currentInput.rightStickX = _inputStateCb( 0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_X );
    _currentInput.rightStickY = _inputStateCb( 0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_Y );

    // Poll mouse
    int16_t mouseDx = _inputStateCb( 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_X );
    int16_t mouseDy = _inputStateCb( 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_Y );
    _currentInput.mouseDeltaX = mouseDx;
    _currentInput.mouseDeltaY = mouseDy;
    _currentInput.mouseX += mouseDx;
    _currentInput.mouseY += mouseDy;

    bool prevLeftHeld = _currentInput.mouseLeftHeld;
    bool prevRightHeld = _currentInput.mouseRightHeld;

    _currentInput.mouseLeftHeld = _inputStateCb( 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_LEFT ) != 0;
    _currentInput.mouseRightHeld = _inputStateCb( 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_RIGHT ) != 0;
    _currentInput.mouseMiddleHeld = _inputStateCb( 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_MIDDLE ) != 0;

    // Detect press/release transitions
    _currentInput.mouseLeftPressed = _currentInput.mouseLeftHeld && !prevLeftHeld;
    _currentInput.mouseLeftReleased = !_currentInput.mouseLeftHeld && prevLeftHeld;
    _currentInput.mouseRightPressed = _currentInput.mouseRightHeld && !prevRightHeld;
    _currentInput.mouseRightReleased = !_currentInput.mouseRightHeld && prevRightHeld;

    // Mouse wheel
    if ( _inputStateCb( 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_WHEELUP ) ) {
        _currentInput.mouseWheelY = 1;
    }
    else if ( _inputStateCb( 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_WHEELDOWN ) ) {
        _currentInput.mouseWheelY = -1;
    }

    // Poll pointer/touch
    int16_t pointerX = _inputStateCb( 0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_X );
    int16_t pointerY = _inputStateCb( 0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_Y );
    _currentInput.pointerPressed = _inputStateCb( 0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_PRESSED ) != 0;

    // Convert pointer coordinates from [-0x7fff, 0x7fff] to screen coordinates
    if ( _currentInput.pointerPressed ) {
        _currentInput.pointerX = ( ( pointerX + 0x7fff ) * _screenWidth ) / 0xffff;
        _currentInput.pointerY = ( ( pointerY + 0x7fff ) * _screenHeight ) / 0xffff;
    }

    // Update mouse from various input sources
    // Only use pointer/analog/dpad if hardware mouse is not actively being used
    const bool hardwareMouseActive = ( mouseDx != 0 || mouseDy != 0 || _currentInput.mouseLeftHeld || _currentInput.mouseRightHeld );
    
    if ( !hardwareMouseActive ) {
        updateMouseFromPointer();
        updateMouseFromAnalog();
        updateMouseFromDpad();
    }

    // Clamp mouse position
    _currentInput.mouseX = std::clamp( _currentInput.mouseX, 0, _screenWidth - 1 );
    _currentInput.mouseY = std::clamp( _currentInput.mouseY, 0, _screenHeight - 1 );

    // Map joypad buttons to mouse clicks
    // A = left click, B = right click
    if ( _currentInput.joypadA && !_prevInput.joypadA ) {
        _currentInput.mouseLeftPressed = true;
        _currentInput.mouseLeftHeld = true;
    }
    if ( !_currentInput.joypadA && _prevInput.joypadA ) {
        _currentInput.mouseLeftReleased = true;
        _currentInput.mouseLeftHeld = false;
    }
    if ( _currentInput.joypadA ) {
        _currentInput.mouseLeftHeld = true;
    }

    if ( _currentInput.joypadB && !_prevInput.joypadB ) {
        _currentInput.mouseRightPressed = true;
        _currentInput.mouseRightHeld = true;
    }
    if ( !_currentInput.joypadB && _prevInput.joypadB ) {
        _currentInput.mouseRightReleased = true;
        _currentInput.mouseRightHeld = false;
    }
    if ( _currentInput.joypadB ) {
        _currentInput.mouseRightHeld = true;
    }

    // Map shoulder buttons to scroll
    if ( _currentInput.joypadL ) {
        _currentInput.mouseWheelY = 1;
    }
    if ( _currentInput.joypadR ) {
        _currentInput.mouseWheelY = -1;
    }

    // Map Start to Escape
    if ( _currentInput.joypadStart && !_prevInput.joypadStart ) {
        _currentInput.currentKey = fheroes2::Key::KEY_ESCAPE;
        _currentInput.keyPressed = true;
    }

    // Map Select to Enter
    if ( _currentInput.joypadSelect && !_prevInput.joypadSelect ) {
        _currentInput.currentKey = fheroes2::Key::KEY_ENTER;
        _currentInput.keyPressed = true;
    }

    // Map X to Space
    if ( _currentInput.joypadX && !_prevInput.joypadX ) {
        _currentInput.currentKey = fheroes2::Key::KEY_SPACE;
        _currentInput.keyPressed = true;
    }

    // Map Y to F1 (help)
    if ( _currentInput.joypadY && !_prevInput.joypadY ) {
        _currentInput.currentKey = fheroes2::Key::KEY_F1;
        _currentInput.keyPressed = true;
    }
}

void LibretroInput::updateMouseFromAnalog()
{
    // Use left analog stick for cursor movement
    if ( std::abs( _currentInput.leftStickX ) > ANALOG_DEADZONE ||
         std::abs( _currentInput.leftStickY ) > ANALOG_DEADZONE ) {
        
        float speedMultiplier = 1.0f;
        
        // L2/R2 for speed adjustment
        if ( _currentInput.joypadL2 ) {
            speedMultiplier = 0.5f; // Slow
        }
        else if ( _currentInput.joypadR2 ) {
            speedMultiplier = 2.0f; // Fast
        }
        
        _currentInput.mouseX += static_cast<int32_t>( _currentInput.leftStickX / 4096.0f * speedMultiplier );
        _currentInput.mouseY += static_cast<int32_t>( _currentInput.leftStickY / 4096.0f * speedMultiplier );
    }
}

void LibretroInput::updateMouseFromDpad()
{
    int speed = CURSOR_SPEED;
    
    // L2/R2 for speed adjustment
    if ( _currentInput.joypadL2 ) {
        speed = CURSOR_SPEED / 2;
    }
    else if ( _currentInput.joypadR2 ) {
        speed = CURSOR_SPEED * 2;
    }

    if ( _currentInput.joypadUp ) {
        _currentInput.mouseY -= speed;
    }
    if ( _currentInput.joypadDown ) {
        _currentInput.mouseY += speed;
    }
    if ( _currentInput.joypadLeft ) {
        _currentInput.mouseX -= speed;
    }
    if ( _currentInput.joypadRight ) {
        _currentInput.mouseX += speed;
    }
}

void LibretroInput::updateMouseFromPointer()
{
    // If touch/pointer is active, use it for mouse position
    if ( _currentInput.pointerPressed ) {
        _currentInput.mouseX = _currentInput.pointerX;
        _currentInput.mouseY = _currentInput.pointerY;
        
        // Touch also triggers left click
        if ( !_prevInput.pointerPressed ) {
            _currentInput.mouseLeftPressed = true;
            _currentInput.mouseLeftHeld = true;
        }
    }
    else if ( _prevInput.pointerPressed ) {
        _currentInput.mouseLeftReleased = true;
        _currentInput.mouseLeftHeld = false;
    }
}

fheroes2::Key LibretroInput::convertKey( unsigned keycode )
{
    switch ( keycode ) {
    case RETROK_BACKSPACE: return fheroes2::Key::KEY_BACKSPACE;
    case RETROK_TAB: return fheroes2::Key::KEY_TAB;
    case RETROK_RETURN: return fheroes2::Key::KEY_ENTER;
    case RETROK_ESCAPE: return fheroes2::Key::KEY_ESCAPE;
    case RETROK_SPACE: return fheroes2::Key::KEY_SPACE;
    case RETROK_DELETE: return fheroes2::Key::KEY_DELETE;
    case RETROK_UP: return fheroes2::Key::KEY_UP;
    case RETROK_DOWN: return fheroes2::Key::KEY_DOWN;
    case RETROK_LEFT: return fheroes2::Key::KEY_LEFT;
    case RETROK_RIGHT: return fheroes2::Key::KEY_RIGHT;
    case RETROK_PAGEUP: return fheroes2::Key::KEY_PAGE_UP;
    case RETROK_PAGEDOWN: return fheroes2::Key::KEY_PAGE_DOWN;
    case RETROK_HOME: return fheroes2::Key::KEY_HOME;
    case RETROK_END: return fheroes2::Key::KEY_END;
    case RETROK_F1: return fheroes2::Key::KEY_F1;
    case RETROK_F2: return fheroes2::Key::KEY_F2;
    case RETROK_F3: return fheroes2::Key::KEY_F3;
    case RETROK_F4: return fheroes2::Key::KEY_F4;
    case RETROK_F5: return fheroes2::Key::KEY_F5;
    case RETROK_F6: return fheroes2::Key::KEY_F6;
    case RETROK_F7: return fheroes2::Key::KEY_F7;
    case RETROK_F8: return fheroes2::Key::KEY_F8;
    case RETROK_F9: return fheroes2::Key::KEY_F9;
    case RETROK_F10: return fheroes2::Key::KEY_F10;
    case RETROK_F11: return fheroes2::Key::KEY_F11;
    case RETROK_F12: return fheroes2::Key::KEY_F12;
    case RETROK_LSHIFT: return fheroes2::Key::KEY_LEFT_SHIFT;
    case RETROK_RSHIFT: return fheroes2::Key::KEY_RIGHT_SHIFT;
    case RETROK_LCTRL: return fheroes2::Key::KEY_LEFT_CONTROL;
    case RETROK_RCTRL: return fheroes2::Key::KEY_RIGHT_CONTROL;
    case RETROK_LALT: return fheroes2::Key::KEY_LEFT_ALT;
    case RETROK_RALT: return fheroes2::Key::KEY_RIGHT_ALT;
    case RETROK_0: return fheroes2::Key::KEY_0;
    case RETROK_1: return fheroes2::Key::KEY_1;
    case RETROK_2: return fheroes2::Key::KEY_2;
    case RETROK_3: return fheroes2::Key::KEY_3;
    case RETROK_4: return fheroes2::Key::KEY_4;
    case RETROK_5: return fheroes2::Key::KEY_5;
    case RETROK_6: return fheroes2::Key::KEY_6;
    case RETROK_7: return fheroes2::Key::KEY_7;
    case RETROK_8: return fheroes2::Key::KEY_8;
    case RETROK_9: return fheroes2::Key::KEY_9;
    case RETROK_a: return fheroes2::Key::KEY_A;
    case RETROK_b: return fheroes2::Key::KEY_B;
    case RETROK_c: return fheroes2::Key::KEY_C;
    case RETROK_d: return fheroes2::Key::KEY_D;
    case RETROK_e: return fheroes2::Key::KEY_E;
    case RETROK_f: return fheroes2::Key::KEY_F;
    case RETROK_g: return fheroes2::Key::KEY_G;
    case RETROK_h: return fheroes2::Key::KEY_H;
    case RETROK_i: return fheroes2::Key::KEY_I;
    case RETROK_j: return fheroes2::Key::KEY_J;
    case RETROK_k: return fheroes2::Key::KEY_K;
    case RETROK_l: return fheroes2::Key::KEY_L;
    case RETROK_m: return fheroes2::Key::KEY_M;
    case RETROK_n: return fheroes2::Key::KEY_N;
    case RETROK_o: return fheroes2::Key::KEY_O;
    case RETROK_p: return fheroes2::Key::KEY_P;
    case RETROK_q: return fheroes2::Key::KEY_Q;
    case RETROK_r: return fheroes2::Key::KEY_R;
    case RETROK_s: return fheroes2::Key::KEY_S;
    case RETROK_t: return fheroes2::Key::KEY_T;
    case RETROK_u: return fheroes2::Key::KEY_U;
    case RETROK_v: return fheroes2::Key::KEY_V;
    case RETROK_w: return fheroes2::Key::KEY_W;
    case RETROK_x: return fheroes2::Key::KEY_X;
    case RETROK_y: return fheroes2::Key::KEY_Y;
    case RETROK_z: return fheroes2::Key::KEY_Z;
    default: return fheroes2::Key::NONE;
    }
}

void initLibretroInput()
{
    // Initialize the LibretroInput singleton
    LibretroInput::instance();
}

} // namespace libretro
} // namespace fheroes2

// SDL event bridge - convert libretro input to SDL events
#include "SDL_events.h"

static int g_eventIndex = 0;
static bool g_hasMouseMotion = false;
static bool g_hasMouseButtonDown = false;
static bool g_hasMouseButtonUp = false;
static bool g_hasKeyDown = false;
static bool g_pumpedThisFrame = false;

// Wrapper functions to access namespace-scope pending flags from extern "C"
static bool getPendingLeftPress_wrapper() { return fheroes2::libretro::getPendingLeftPress(); }
static void clearPendingLeftPress_wrapper() { fheroes2::libretro::clearPendingLeftPress(); }
static bool getPendingLeftRelease_wrapper() { return fheroes2::libretro::getPendingLeftRelease(); }
static void clearPendingLeftRelease_wrapper() { fheroes2::libretro::clearPendingLeftRelease(); }
static bool getPendingRightPress_wrapper() { return fheroes2::libretro::getPendingRightPress(); }
static void clearPendingRightPress_wrapper() { fheroes2::libretro::clearPendingRightPress(); }
static bool getPendingRightRelease_wrapper() { return fheroes2::libretro::getPendingRightRelease(); }
static void clearPendingRightRelease_wrapper() { fheroes2::libretro::clearPendingRightRelease(); }
static bool getPendingKeyPress_wrapper() { return fheroes2::libretro::getPendingKeyPress(); }
static void clearPendingKeyPress_wrapper() { fheroes2::libretro::clearPendingKeyPress(); }
static fheroes2::Key getPendingKey_wrapper() { return fheroes2::libretro::getPendingKey(); }
static void clearPendingKey_wrapper() { fheroes2::libretro::clearPendingKey(); }
static bool consumeNewFrameSignal_wrapper() { return fheroes2::libretro::consumeNewFrameSignal(); }

extern "C" {

static int g_pumpCount = 0;

void SDL_PumpEvents_Libretro()
{
    // Input is already polled from main thread via pollInputFromMainThread()
    // Read pending events that haven't been consumed yet
    const auto& input = fheroes2::libretro::LibretroInput::instance().getInputState();
    
    g_eventIndex = 0;
    // Always generate mouse motion events for cursor visibility, not just when mouse moves
    g_hasMouseMotion = true;
    
    // Use pending flags instead of per-frame flags (pending persists until consumed)
    bool leftPress = getPendingLeftPress_wrapper();
    bool rightPress = getPendingRightPress_wrapper();
    bool leftRelease = getPendingLeftRelease_wrapper();
    bool rightRelease = getPendingRightRelease_wrapper();
    
    g_hasMouseButtonDown = leftPress || rightPress;
    g_hasMouseButtonUp = leftRelease || rightRelease;
    g_hasKeyDown = getPendingKeyPress_wrapper();
    
    g_pumpCount++;
    g_pumpedThisFrame = false; // Reset for next poll cycle
}

static int s_pollEventCalls = 0;
static bool s_quitEventDelivered = false;

int SDL_PollEvent_Libretro(SDL_Event* event)
{
    if (!event) return 0;
    
    s_pollEventCalls++;
    
    // Check if main thread signaled a new frame - reset pump state
    if (consumeNewFrameSignal_wrapper()) {
        g_pumpedThisFrame = false;
    }
    
    // Auto-pump events on first poll of each frame
    if (!g_pumpedThisFrame) {
        SDL_PumpEvents_Libretro();
        g_pumpedThisFrame = true;
    }
    
    auto & inputSystem = fheroes2::libretro::LibretroInput::instance();
    const auto& input = inputSystem.getInputState();

    // Allow core shutdown to break out of event loops cleanly.
    // Important: behave like SDL - push a single SDL_QUIT event, then report no more events.
    if ( inputSystem.isQuitRequested() ) {
        if ( !s_quitEventDelivered ) {
            event->type = SDL_QUIT;
            s_quitEventDelivered = true;
            return 1;
        }

        return 0;
    }

    // Reset quit delivery state when not shutting down.
    s_quitEventDelivered = false;
    
    // Generate events in order
    if (g_eventIndex == 0 && g_hasMouseMotion) {
        event->type = SDL_MOUSEMOTION;
        event->motion.x = input.mouseX;
        event->motion.y = input.mouseY;
        event->motion.xrel = input.mouseDeltaX;
        event->motion.yrel = input.mouseDeltaY;
        event->motion.state = input.mouseLeftHeld ? 1 : 0; // SDL_BUTTON_LMASK = 1
        g_eventIndex++;
        return 1;
    }
    
    if (g_eventIndex <= 1 && g_hasMouseButtonDown) {
        if (getPendingLeftPress_wrapper()) {
            event->type = SDL_MOUSEBUTTONDOWN;
            event->button.button = 1; // SDL_BUTTON_LEFT
            event->button.state = SDL_PRESSED;
            event->button.x = input.mouseX;
            event->button.y = input.mouseY;
            event->button.clicks = 1;
            clearPendingLeftPress_wrapper(); // Consume the event
            g_hasMouseButtonDown = getPendingRightPress_wrapper(); // Still have right pending?
            g_eventIndex = 2;
            return 1;
        }
        if (getPendingRightPress_wrapper()) {
            event->type = SDL_MOUSEBUTTONDOWN;
            event->button.button = 3; // SDL_BUTTON_RIGHT
            event->button.state = SDL_PRESSED;
            event->button.x = input.mouseX;
            event->button.y = input.mouseY;
            event->button.clicks = 1;
            clearPendingRightPress_wrapper(); // Consume the event
            g_hasMouseButtonDown = false;
            g_eventIndex = 2;
            return 1;
        }
    }
    
    if (g_eventIndex <= 2 && g_hasMouseButtonUp) {
        if (getPendingLeftRelease_wrapper()) {
            event->type = SDL_MOUSEBUTTONUP;
            event->button.button = 1; // SDL_BUTTON_LEFT
            event->button.state = SDL_RELEASED;
            event->button.x = input.mouseX;
            event->button.y = input.mouseY;
            event->button.clicks = 1;
            clearPendingLeftRelease_wrapper(); // Consume the event
            g_hasMouseButtonUp = getPendingRightRelease_wrapper(); // Still have right pending?
            g_eventIndex = 3;
            return 1;
        }
        if (getPendingRightRelease_wrapper()) {
            event->type = SDL_MOUSEBUTTONUP;
            event->button.button = 3; // SDL_BUTTON_RIGHT
            event->button.state = SDL_RELEASED;
            event->button.x = input.mouseX;
            event->button.y = input.mouseY;
            event->button.clicks = 1;
            clearPendingRightRelease_wrapper(); // Consume the event
            g_hasMouseButtonUp = false;
            g_eventIndex = 3;
            return 1;
        }
    }
    
    if (g_eventIndex <= 3 && g_hasKeyDown) {
        event->type = SDL_KEYDOWN;
        event->key.state = SDL_PRESSED;
        event->key.repeat = 0;
        // Map fheroes2::Key to SDL keycode
        fheroes2::Key pendingKey = getPendingKey_wrapper();
        switch (pendingKey) {
            case fheroes2::Key::KEY_ESCAPE: event->key.keysym.sym = 27; break; // SDLK_ESCAPE
            case fheroes2::Key::KEY_ENTER: event->key.keysym.sym = 13; break; // SDLK_RETURN
            case fheroes2::Key::KEY_SPACE: event->key.keysym.sym = 32; break; // SDLK_SPACE
            case fheroes2::Key::KEY_F1: event->key.keysym.sym = 1073741882; break; // SDLK_F1
            default: event->key.keysym.sym = 0; break;
        }
        clearPendingKeyPress_wrapper(); // Consume the event
        clearPendingKey_wrapper();
        g_hasKeyDown = false;
        g_eventIndex = 4;
        return 1;
    }
    
    return 0; // No more events
}

} // extern "C"

#endif // TARGET_LIBRETRO
