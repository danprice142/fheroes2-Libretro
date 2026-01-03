###########################################################################
#   fheroes2: https://github.com/ihhub/fheroes2                           #
#   Copyright (C) 2024                                                    #
#                                                                         #
#   This program is free software; you can redistribute it and/or modify  #
#   it under the terms of the GNU General Public License as published by  #
#   the Free Software Foundation; either version 2 of the License, or     #
#   (at your option) any later version.                                   #
#                                                                         #
#   This program is distributed in the hope that it will be useful,       #
#   but WITHOUT ANY WARRANTY; without even the implied warranty of        #
#   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         #
#   GNU General Public License for more details.                          #
#                                                                         #
#   You should have received a copy of the GNU General Public License     #
#   along with this program; if not, write to the                         #
#   Free Software Foundation, Inc.,                                       #
#   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             #
###########################################################################

cmake_minimum_required(VERSION 3.16)

project(fheroes2_libretro VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Define source files
set(LIBRETRO_SOURCES
    libretro.cpp
    libretro_core.cpp
    screen_libretro.cpp
    audio_libretro.cpp
    stb_vorbis.cpp
    localevent_libretro.cpp
    core_libretro.cpp
    fheroes2_vfs.cpp
)

# Create the shared library
add_library(fheroes2_libretro SHARED ${LIBRETRO_SOURCES})

# Set target properties
set_target_properties(fheroes2_libretro PROPERTIES
    PREFIX ""
    OUTPUT_NAME "fheroes2_libretro"
)

# Platform-specific settings
if(WIN32)
    target_compile_definitions(fheroes2_libretro PRIVATE TARGET_LIBRETRO _WIN32)
    set_target_properties(fheroes2_libretro PROPERTIES SUFFIX ".dll")
elseif(APPLE)
    target_compile_definitions(fheroes2_libretro PRIVATE TARGET_LIBRETRO)
    set_target_properties(fheroes2_libretro PROPERTIES SUFFIX ".dylib")
else()
    target_compile_definitions(fheroes2_libretro PRIVATE TARGET_LIBRETRO)
    set_target_properties(fheroes2_libretro PROPERTIES SUFFIX ".so")
    target_compile_options(fheroes2_libretro PRIVATE -fPIC)
endif()

# Include directories
target_include_directories(fheroes2_libretro PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../engine
    ${CMAKE_CURRENT_SOURCE_DIR}/../fheroes2
)

# Compiler warnings
if(MSVC)
    target_compile_options(fheroes2_libretro PRIVATE /W4)
else()
    target_compile_options(fheroes2_libretro PRIVATE -Wall -Wextra)
endif()

# Debug/Release settings
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(fheroes2_libretro PRIVATE WITH_DEBUG)
else()
    target_compile_definitions(fheroes2_libretro PRIVATE NDEBUG)
endif()

# Export only retro_* symbols on Unix
if(UNIX AND NOT APPLE)
    set_target_properties(fheroes2_libretro PROPERTIES
        LINK_FLAGS "-Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/link.T"
    )
endif()

# Installation
install(TARGETS fheroes2_libretro
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)
