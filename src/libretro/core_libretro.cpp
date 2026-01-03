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

#include "core_libretro.h"
#include "audio_libretro.h"
#include "audio.h"  // For global Audio namespace declarations
#include "screen_libretro.h"
#include "localevent_libretro.h"

namespace fheroes2
{
namespace libretro
{

static std::string g_dataPath;
static std::string g_savePath;
static std::set<SystemComponent> g_initializedComponents;
static bool g_coreInitialized = false;

CoreInitializer::CoreInitializer( const std::set<SystemComponent>& components )
{
    for ( const auto& component : components ) {
        switch ( component ) {
        case SystemComponent::Audio:
            ::Audio::Init();
            g_initializedComponents.insert( SystemComponent::Audio );
            break;
        case SystemComponent::Video:
            initLibretroEngine();
            g_initializedComponents.insert( SystemComponent::Video );
            break;
        case SystemComponent::GameController:
            initLibretroInput();
            g_initializedComponents.insert( SystemComponent::GameController );
            break;
        }
    }
    
    _initialized = true;
}

CoreInitializer::~CoreInitializer()
{
    if ( g_initializedComponents.count( SystemComponent::Audio ) > 0 ) {
        LibretroAudio::instance().quit();
    }
    
    g_initializedComponents.clear();
    _initialized = false;
}

HardwareInitializer::HardwareInitializer()
{
    // No hardware-specific initialization needed for libretro
}

HardwareInitializer::~HardwareInitializer()
{
    // No hardware-specific cleanup needed for libretro
}

bool isComponentInitialized( SystemComponent component )
{
    return g_initializedComponents.count( component ) > 0;
}

void setDataPath( const std::string& path )
{
    g_dataPath = path;
}

const std::string& getDataPath()
{
    return g_dataPath;
}

void setSavePath( const std::string& path )
{
    g_savePath = path;
}

const std::string& getSavePath()
{
    return g_savePath;
}

bool initCore()
{
    if ( g_coreInitialized ) {
        return true;
    }

    // Initialize audio
    ::Audio::Init();
    g_initializedComponents.insert( SystemComponent::Audio );

    // Initialize video (render engine)
    initLibretroEngine();
    g_initializedComponents.insert( SystemComponent::Video );

    // Initialize input
    initLibretroInput();
    g_initializedComponents.insert( SystemComponent::GameController );

    g_coreInitialized = true;
    return true;
}

void deinitCore()
{
    if ( !g_coreInitialized ) {
        return;
    }

    if ( g_initializedComponents.count( SystemComponent::Audio ) > 0 ) {
        LibretroAudio::instance().quit();
    }

    g_initializedComponents.clear();
    g_coreInitialized = false;
}

} // namespace libretro
} // namespace fheroes2

#endif // TARGET_LIBRETRO
