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

#ifndef SCREEN_LIBRETRO_H
#define SCREEN_LIBRETRO_H

#ifdef TARGET_LIBRETRO

#include <cstdint>
#include <vector>
#include <string>

#include "screen.h"
#include "libretro.h"

namespace fheroes2
{
namespace libretro
{
    // Libretro render engine implementation
    class LibretroRenderEngine : public BaseRenderEngine
    {
    public:
        LibretroRenderEngine();
        ~LibretroRenderEngine() override;

        void toggleFullScreen() override;
        bool isFullScreen() const override;
        std::vector<ResolutionInfo> getAvailableResolutions() const override;
        void setTitle( const std::string & title ) override;
        void setIcon( const Image & icon ) override;
        Rect getActiveWindowROI() const override;
        Size getCurrentScreenResolution() const override;
        void setVSync( const bool enable ) override;
        Point getWindowPos() const override;
        void setWindowPos( const Point pos ) override;

        // Libretro-specific methods
        void setVideoCallback( retro_video_refresh_t cb );
        uint32_t* getFrameBuffer();
        int getFrameWidth() const;
        int getFrameHeight() const;
        int getFramePitch() const;

        // Submit frame to libretro frontend
        void submitFrame();

        // Get the 32-bit XRGB8888 palette
        const uint32_t* getPalette() const { return _palette32.data(); }

        static LibretroRenderEngine* create();

    protected:
        void clear() override;
        void render( const Display & display, const Rect & roi ) override;
        bool allocate( ResolutionInfo & resolutionInfo, bool isFullScreen ) override;
        bool isMouseCursorActive() const override;
        void updatePalette( const std::vector<uint8_t> & palette ) override;

    private:
        retro_video_refresh_t _videoCallback{ nullptr };
        
        // Frame buffer in XRGB8888 format
        std::vector<uint32_t> _frameBuffer;
        
        // 8-bit surface for game rendering
        std::vector<uint8_t> _surface8bit;
        
        // 32-bit palette (256 colors in XRGB8888 format)
        std::vector<uint32_t> _palette32;
        
        int _width{ 640 };
        int _height{ 480 };
        
        bool _allocated{ false };
        
        // Convert 8-bit paletted image to 32-bit XRGB8888
        void convertToXRGB8888( const uint8_t* src, uint32_t* dst, int width, int height );
    };

    // Global access to libretro render engine
    LibretroRenderEngine& getLibretroEngine();
    
    // Set up the libretro render engine as the active engine
    void initLibretroEngine();

} // namespace libretro
} // namespace fheroes2

#endif // TARGET_LIBRETRO

#endif // SCREEN_LIBRETRO_H
