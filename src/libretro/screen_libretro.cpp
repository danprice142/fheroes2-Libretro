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

#include "screen_libretro.h"
#include "screen.h"
#include "image.h"
#include "cursor.h"
#include <algorithm>
#include <cstring>

// Include real palette functions from engine
#include "image_palette.h"

namespace fheroes2
{
namespace libretro
{

static LibretroRenderEngine* g_libretroEngine = nullptr;

LibretroRenderEngine::LibretroRenderEngine()
{
    // Initialize palette - try game palette first, fall back to grayscale
    _palette32.resize( 256 );
    const uint8_t* gamePalette = fheroes2::getGamePalette();
    if ( gamePalette != nullptr ) {
        // Game palette uses 6-bit VGA values (0-63), scale to 8-bit (0-255)
        for ( int i = 0; i < 256; ++i ) {
            const int offset = i * 3;
            const uint8_t r = static_cast<uint8_t>( std::min( 255, static_cast<int>( gamePalette[offset] ) * 4 ) );
            const uint8_t g = static_cast<uint8_t>( std::min( 255, static_cast<int>( gamePalette[offset + 1] ) * 4 ) );
            const uint8_t b = static_cast<uint8_t>( std::min( 255, static_cast<int>( gamePalette[offset + 2] ) * 4 ) );
            _palette32[i] = 0xFF000000 | ( r << 16 ) | ( g << 8 ) | b;
        }
    }
    else {
        // Fallback to grayscale if game palette not yet loaded
        for ( int i = 0; i < 256; ++i ) {
            _palette32[i] = 0xFF000000 | ( i << 16 ) | ( i << 8 ) | i;
        }
    }
    
    g_libretroEngine = this;
}

LibretroRenderEngine::~LibretroRenderEngine()
{
    clear();
    if ( g_libretroEngine == this ) {
        g_libretroEngine = nullptr;
    }
}

void LibretroRenderEngine::toggleFullScreen()
{
    // Libretro handles fullscreen through frontend
    // Call base class method
    BaseRenderEngine::toggleFullScreen();
}

bool LibretroRenderEngine::isFullScreen() const
{
    // Always report as fullscreen in libretro context
    return true;
}

std::vector<ResolutionInfo> LibretroRenderEngine::getAvailableResolutions() const
{
    // Return standard resolutions supported by libretro
    return {
        { 640, 480 },
        { 800, 600 },
        { 1024, 768 },
        { 1280, 960 },
        { 1280, 720 },
        { 1920, 1080 }
    };
}

void LibretroRenderEngine::setTitle( const std::string & /*title*/ )
{
    // Libretro frontend handles window title
}

void LibretroRenderEngine::setIcon( const Image & /*icon*/ )
{
    // Libretro frontend handles window icon
}

Rect LibretroRenderEngine::getActiveWindowROI() const
{
    return { 0, 0, _width, _height };
}

Size LibretroRenderEngine::getCurrentScreenResolution() const
{
    return { _width, _height };
}

void LibretroRenderEngine::setVSync( const bool /*enable*/ )
{
    // VSync is controlled by libretro frontend
}

Point LibretroRenderEngine::getWindowPos() const
{
    return { 0, 0 };
}

void LibretroRenderEngine::setWindowPos( const Point /*pos*/ )
{
    // Window position is controlled by libretro frontend
}

void LibretroRenderEngine::setVideoCallback( retro_video_refresh_t cb )
{
    _videoCallback = cb;
}

uint32_t* LibretroRenderEngine::getFrameBuffer()
{
    return _frameBuffer.data();
}

int LibretroRenderEngine::getFrameWidth() const
{
    return _width;
}

int LibretroRenderEngine::getFrameHeight() const
{
    return _height;
}

int LibretroRenderEngine::getFramePitch() const
{
    return _width * sizeof( uint32_t );
}

void LibretroRenderEngine::submitFrame()
{
    if ( _videoCallback && !_frameBuffer.empty() ) {
        _videoCallback( _frameBuffer.data(), _width, _height, _width * sizeof( uint32_t ) );
    }
}

LibretroRenderEngine* LibretroRenderEngine::create()
{
    return new LibretroRenderEngine();
}

void LibretroRenderEngine::clear()
{
    _frameBuffer.clear();
    _surface8bit.clear();
    _allocated = false;
}

void LibretroRenderEngine::render( const Display & display, const Rect & /*roi*/ )
{
    if ( !_allocated || _frameBuffer.empty() ) {
        return;
    }

    // Read directly from Display's 8-bit image buffer
    const uint8_t * src = display.image();
    if ( src == nullptr ) {
        return;
    }

    const int displayW = display.width();
    const int displayH = display.height();
    
    // Always convert the FULL frame, not just ROI - avoids grainy/partial updates
    const int copyW = std::min( _width, displayW );
    const int copyH = std::min( _height, displayH );
    const int pixelCount = copyW * copyH;
    
    // Fast path: if dimensions match exactly, do a simple linear conversion
    if ( copyW == displayW && copyW == _width ) {
        for ( int i = 0; i < pixelCount; ++i ) {
            _frameBuffer[i] = _palette32[src[i]];
        }
    }
    else {
        // Handle pitch mismatch
        for ( int y = 0; y < copyH; ++y ) {
            const uint8_t * srcRow = src + y * displayW;
            uint32_t * dstRow = _frameBuffer.data() + y * _width;
            for ( int x = 0; x < copyW; ++x ) {
                dstRow[x] = _palette32[srcRow[x]];
            }
        }
    }
}

bool LibretroRenderEngine::allocate( ResolutionInfo & resolutionInfo, bool /*isFullScreen*/ )
{
    clear();

    _width = resolutionInfo.gameWidth;
    _height = resolutionInfo.gameHeight;

    if ( _width < 1 ) _width = 640;
    if ( _height < 1 ) _height = 480;

    // Allocate 8-bit surface
    _surface8bit.resize( _width * _height, 0 );

    // Allocate 32-bit frame buffer
    _frameBuffer.resize( _width * _height, 0xFF000000 );

    _allocated = true;
    
    // Refresh palette from Display after allocation
    const fheroes2::Display & display = fheroes2::Display::instance();
    const uint8_t * currentPalette = display.getCurrentPalette();
    if ( currentPalette != nullptr ) {
        for ( int i = 0; i < 256; ++i ) {
            const uint8_t * value = currentPalette + i * 3;
            _palette32[i] = 0xFF000000 | ( value[0] << 16 ) | ( value[1] << 8 ) | value[2];
        }
    }

    return true;
}

bool LibretroRenderEngine::isMouseCursorActive() const
{
    // Always use software cursor in libretro
    return false;
}

void LibretroRenderEngine::updatePalette( const std::vector<uint8_t> & colorIds )
{
    // This is called by Display::changePalette() with StandardPaletteIndexes() (256 indexes 0-255)
    // We need to look up colors from Display::getCurrentPalette() which is already 8-bit scaled
    
    if ( colorIds.size() != 256 ) {
        return;
    }
    
    // Get the current palette from Display (already 8-bit scaled via PALPalette())
    const fheroes2::Display & display = fheroes2::Display::instance();
    const uint8_t * currentPalette = display.getCurrentPalette();
    
    if ( currentPalette == nullptr ) {
        // Fallback to game palette with scaling if Display palette not available
        const uint8_t* gamePalette = fheroes2::getGamePalette();
        if ( gamePalette != nullptr ) {
            for ( int i = 0; i < 256; ++i ) {
                const int paletteIndex = colorIds[i];
                const int offset = paletteIndex * 3;
                const uint8_t r = static_cast<uint8_t>( std::min( 255, static_cast<int>( gamePalette[offset] ) * 4 ) );
                const uint8_t g = static_cast<uint8_t>( std::min( 255, static_cast<int>( gamePalette[offset + 1] ) * 4 ) );
                const uint8_t b = static_cast<uint8_t>( std::min( 255, static_cast<int>( gamePalette[offset + 2] ) * 4 ) );
                _palette32[i] = 0xFF000000 | ( r << 16 ) | ( g << 8 ) | b;
            }
        }
        return;
    }
    
    // Use currentPalette (already 8-bit) to look up colors by index
    for ( int i = 0; i < 256; ++i ) {
        const int paletteIndex = colorIds[i];
        const uint8_t * value = currentPalette + paletteIndex * 3;
        const uint8_t r = value[0];
        const uint8_t g = value[1];
        const uint8_t b = value[2];
        _palette32[i] = 0xFF000000 | ( r << 16 ) | ( g << 8 ) | b;
    }
}

void LibretroRenderEngine::convertToXRGB8888( const uint8_t* src, uint32_t* dst, int width, int height )
{
    const int pixelCount = width * height;
    for ( int i = 0; i < pixelCount; ++i ) {
        dst[i] = _palette32[src[i]];
    }
}

LibretroRenderEngine& getLibretroEngine()
{
    if ( g_libretroEngine == nullptr ) {
        // Create engine if not exists
        g_libretroEngine = new LibretroRenderEngine();
    }
    return *g_libretroEngine;
}

void initLibretroEngine()
{
    if ( g_libretroEngine == nullptr ) {
        g_libretroEngine = new LibretroRenderEngine();
    }
    
    // Enable cursor visibility and set initial theme for libretro software emulation
    fheroes2::Cursor& cursor = fheroes2::cursor();
    cursor.show( true );
    
    // Set default pointer theme to load cursor image sprite
    ::Cursor::Get().SetThemes( ::Cursor::POINTER );
}

} // namespace libretro
} // namespace fheroes2

#endif // TARGET_LIBRETRO
