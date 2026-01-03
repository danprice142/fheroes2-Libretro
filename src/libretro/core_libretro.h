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

#ifndef CORE_LIBRETRO_H
#define CORE_LIBRETRO_H

#ifdef TARGET_LIBRETRO

#include <string>
#include <set>

namespace fheroes2
{
namespace libretro
{

// System initialization components (mirrors fheroes2::SystemInitializationComponent)
enum class SystemComponent
{
    Audio,
    Video,
    GameController
};

// Core initialization
class CoreInitializer
{
public:
    CoreInitializer( const std::set<SystemComponent>& components );
    ~CoreInitializer();

    CoreInitializer( const CoreInitializer& ) = delete;
    CoreInitializer& operator=( const CoreInitializer& ) = delete;

    bool isInitialized() const { return _initialized; }

private:
    bool _initialized{ false };
};

// Hardware initialization (placeholder for libretro)
class HardwareInitializer
{
public:
    HardwareInitializer();
    ~HardwareInitializer();

    HardwareInitializer( const HardwareInitializer& ) = delete;
    HardwareInitializer& operator=( const HardwareInitializer& ) = delete;
};

// Check if a component is initialized
bool isComponentInitialized( SystemComponent component );

// Set the data path for the game
void setDataPath( const std::string& path );
const std::string& getDataPath();

// Set the save path for the game  
void setSavePath( const std::string& path );
const std::string& getSavePath();

// Initialize libretro core systems
bool initCore();
void deinitCore();

} // namespace libretro
} // namespace fheroes2

#endif // TARGET_LIBRETRO

#endif // CORE_LIBRETRO_H
