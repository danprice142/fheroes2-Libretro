###########################################################################
#   fheroes2: https://github.com/ihhub/fheroes2                           #
#   Copyright (C) 2022 - 2025                                             #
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

file(GLOB_RECURSE FHEROES2_SOURCES CONFIGURE_DEPENDS *.cpp)

add_compile_options("$<$<COMPILE_LANG_AND_ID:C,AppleClang,Clang,GNU>:${GNU_CC_WARN_OPTS}>")
add_compile_options("$<$<COMPILE_LANG_AND_ID:CXX,AppleClang,Clang,GNU>:${GNU_CXX_WARN_OPTS}>")
add_compile_options("$<$<OR:$<COMPILE_LANG_AND_ID:C,MSVC>,$<COMPILE_LANG_AND_ID:CXX,MSVC>>:${MSVC_CC_WARN_OPTS}>")

if(ENABLE_LIBRETRO)
	# Build as libretro core (shared library)
	file(GLOB LIBRETRO_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/libretro/*.cpp)
	
	# Exclude fheroes2.cpp (contains main()) from libretro build
	list(FILTER FHEROES2_SOURCES EXCLUDE REGEX ".*fheroes2\\.cpp$")
	
	add_library(fheroes2_libretro SHARED ${FHEROES2_SOURCES} ${LIBRETRO_SOURCES})
	
	target_compile_definitions(
		fheroes2_libretro
		PRIVATE
		$<$<OR:$<COMPILE_LANG_AND_ID:C,MSVC>,$<COMPILE_LANG_AND_ID:CXX,MSVC>>:_CRT_SECURE_NO_WARNINGS>
		$<$<CONFIG:Debug>:WITH_DEBUG>
		TARGET_LIBRETRO
		)
	
	set_target_properties(fheroes2_libretro PROPERTIES PREFIX "")
	set_target_properties(fheroes2_libretro PROPERTIES OUTPUT_NAME "fheroes2_libretro")
	
	if(WIN32)
		set_target_properties(fheroes2_libretro PROPERTIES SUFFIX ".dll")
	elseif(APPLE)
		set_target_properties(fheroes2_libretro PROPERTIES SUFFIX ".dylib")
	else()
		set_target_properties(fheroes2_libretro PROPERTIES SUFFIX ".so")
		target_compile_options(fheroes2_libretro PRIVATE -fPIC)
	endif()
	
	target_include_directories(
		fheroes2_libretro
		PRIVATE
		${CMAKE_SOURCE_DIR}/src/libretro
		agg
		ai
		army
		audio
		battle
		campaign
		castle
		dialog
		editor
		game
		gui
		h2d
		heroes
		image
		kingdom
		maps
		monster
		resource
		spell
		system
		world
		)
	
	target_link_libraries(fheroes2_libretro engine)
	
	# Copy to project root
	add_custom_command(
		TARGET fheroes2_libretro POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy
		$<TARGET_FILE:fheroes2_libretro>
		${PROJECT_SOURCE_DIR}/$<TARGET_FILE_NAME:fheroes2_libretro>
		)

elseif(MACOS_APP_BUNDLE)
	set(FHEROES2_ICON ${CMAKE_CURRENT_SOURCE_DIR}/../resources/fheroes2.icns)
	set_source_files_properties(${FHEROES2_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)

	add_executable(fheroes2 MACOSX_BUNDLE ${FHEROES2_ICON} ${FHEROES2_SOURCES} ${TRANSLATION_DATA})

	target_compile_definitions(
		fheroes2
		PRIVATE
		$<$<CONFIG:Debug>:WITH_DEBUG>
		$<$<BOOL:${MACOS_APP_BUNDLE}>:MACOS_APP_BUNDLE>
		)

	target_link_libraries(fheroes2 "-framework CoreFoundation")

	set_target_properties(fheroes2 PROPERTIES MACOSX_BUNDLE_BUNDLE_NAME ${CMAKE_PROJECT_NAME})
	set_target_properties(fheroes2 PROPERTIES MACOSX_BUNDLE_BUNDLE_VERSION ${CMAKE_PROJECT_VERSION})
	set_target_properties(fheroes2 PROPERTIES MACOSX_BUNDLE_EXECUTABLE_NAME fheroes2)
	set_target_properties(fheroes2 PROPERTIES MACOSX_BUNDLE_GUI_IDENTIFIER org.fheroes2.${CMAKE_PROJECT_NAME})
	set_target_properties(fheroes2 PROPERTIES MACOSX_BUNDLE_ICON_FILE fheroes2.icns)
	set_target_properties(fheroes2 PROPERTIES MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/../resources/Info.plist.in)
	set_target_properties(fheroes2 PROPERTIES MACOSX_BUNDLE_SHORT_VERSION_STRING ${CMAKE_PROJECT_VERSION})
else()
	cmake_path(
		ABSOLUTE_PATH FHEROES2_DATA
		BASE_DIRECTORY ${CMAKE_INSTALL_PREFIX}
		NORMALIZE
		OUTPUT_VARIABLE FHEROES2_DATA_ABSOLUTE
		)

	add_executable(
		fheroes2
		${FHEROES2_SOURCES}
		${CMAKE_CURRENT_SOURCE_DIR}/../resources/fheroes2.manifest
		${CMAKE_CURRENT_SOURCE_DIR}/../resources/fheroes2.rc
		)

	target_compile_definitions(
		fheroes2
		PRIVATE
		# MSVC: suppress deprecation warnings
		$<$<OR:$<COMPILE_LANG_AND_ID:C,MSVC>,$<COMPILE_LANG_AND_ID:CXX,MSVC>>:_CRT_SECURE_NO_WARNINGS>
		$<$<CONFIG:Debug>:WITH_DEBUG>
		FHEROES2_DATA=${FHEROES2_DATA_ABSOLUTE}
		)

	# Copy executable to root of the project.
	add_custom_command(
		TARGET fheroes2 POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy
		$<TARGET_FILE:fheroes2>
		${PROJECT_SOURCE_DIR}/$<TARGET_FILE_NAME:fheroes2>
		)

	install(TARGETS fheroes2 DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

if(NOT ENABLE_LIBRETRO)
	target_include_directories(
		fheroes2
		PRIVATE
		agg
		ai
		army
		audio
		battle
		campaign
		castle
		dialog
		editor
		game
		gui
		h2d
		heroes
		image
		kingdom
		maps
		monster
		resource
		spell
		system
		world
		)

	target_link_libraries(
		fheroes2
		engine
		${USE_SDL_VERSION}::${USE_SDL_VERSION}main
		)
endif()
