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

#include "libretro.h"
#include "libretro_core.h"
#include "fheroes2_vfs.h"

#include <cstring>
#include <cstdarg>
#include <string>

// Libretro callbacks
static retro_environment_t environ_cb = nullptr;
static retro_video_refresh_t video_cb = nullptr;
static retro_audio_sample_t audio_cb = nullptr;
static retro_audio_sample_batch_t audio_batch_cb = nullptr;
static retro_input_poll_t input_poll_cb = nullptr;
static retro_input_state_t input_state_cb = nullptr;
static retro_log_printf_t log_cb = nullptr;

// Core state
static bool game_loaded = false;
static std::string game_path;
static std::string system_directory;
static std::string save_directory;

// Forward declarations
namespace LibretroCore {
    bool init();
    void deinit();
    void run();
    void reset();
    bool loadGame(const char* path);
    void unloadGame();
    size_t serializeSize();
    bool serialize(void* data, size_t size);
    bool unserialize(const void* data, size_t size);
    void getSystemAVInfo(struct retro_system_av_info* info);
    void setInputState(retro_input_state_t cb);
    void setInputPoll(retro_input_poll_t cb);
    void setVideoRefresh(retro_video_refresh_t cb);
    void setAudioSampleBatch(retro_audio_sample_batch_t cb);
    void setEnvironment(retro_environment_t cb);
    void setLogCallback(retro_log_printf_t cb);
    void setSystemDirectory(const char* dir);
    void setSaveDirectory(const char* dir);
}

void retro_set_environment(retro_environment_t cb)
{
    environ_cb = cb;
    LibretroCore::setEnvironment(cb);

    // Set up core options
    struct retro_core_option_definition options[] = {
        {
            "fheroes2_game_resolution",
            "Game Resolution",
            "Internal game resolution. Higher values require more processing power.",
            {
                { "640x480", "640x480 (Original)" },
                { "800x600", "800x600" },
                { "1024x768", "1024x768" },
                { "1280x960", "1280x960" },
                { nullptr, nullptr }
            },
            "640x480"
        },
        {
            "fheroes2_music_type",
            "Music Type",
            "Type of music to use.",
            {
                { "midi", "MIDI" },
                { "external", "External (OGG/MP3)" },
                { "off", "Off" },
                { nullptr, nullptr }
            },
            "midi"
        },
        {
            "fheroes2_sound_volume",
            "Sound Volume",
            "Sound effects volume.",
            {
                { "0", "0%" },
                { "25", "25%" },
                { "50", "50%" },
                { "75", "75%" },
                { "100", "100%" },
                { nullptr, nullptr }
            },
            "100"
        },
        {
            "fheroes2_music_volume",
            "Music Volume",
            "Music volume.",
            {
                { "0", "0%" },
                { "25", "25%" },
                { "50", "50%" },
                { "75", "75%" },
                { "100", "100%" },
                { nullptr, nullptr }
            },
            "75"
        },
        {
            "fheroes2_animation_speed",
            "Animation Speed",
            "Speed of in-game animations.",
            {
                { "1", "Very Slow" },
                { "2", "Slow" },
                { "5", "Normal" },
                { "7", "Fast" },
                { "10", "Very Fast" },
                { nullptr, nullptr }
            },
            "5"
        },
        { nullptr, nullptr, nullptr, {{ nullptr, nullptr }}, nullptr }
    };

    unsigned version = 0;
    if (cb(RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION, &version) && version >= 1) {
        cb(RETRO_ENVIRONMENT_SET_CORE_OPTIONS, options);
    }

    // This core does not need content to run (it can run standalone)
    bool no_content = true;
    cb(RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME, &no_content);

    // Set up logging
    struct retro_log_callback logging;
    if (cb(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &logging)) {
        log_cb = logging.log;
        LibretroCore::setLogCallback(log_cb);
    }

    // Get system directory
    const char* sys_dir = nullptr;
    if (cb(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, &sys_dir) && sys_dir) {
        system_directory = sys_dir;
        LibretroCore::setSystemDirectory(sys_dir);
    }

    // Get save directory
    const char* save_dir = nullptr;
    if (cb(RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY, &save_dir) && save_dir) {
        save_directory = save_dir;
        LibretroCore::setSaveDirectory(save_dir);
    }

    // Get VFS interface (v3 for directory support)
    struct retro_vfs_interface_info vfs_info = { 3, nullptr };
    if ( cb( RETRO_ENVIRONMENT_GET_VFS_INTERFACE, &vfs_info ) && vfs_info.iface ) {
        fheroes2::vfs::initVFS( vfs_info.iface );
    }
    else if ( !fheroes2::vfs::isVFSAvailable() ) {
        // Only initialize with nullptr if VFS isn't already available
        // (prevents mid-run reset if retro_set_environment is called multiple times)
        fheroes2::vfs::initVFS( nullptr );
    }
}

void retro_set_video_refresh(retro_video_refresh_t cb)
{
    video_cb = cb;
    LibretroCore::setVideoRefresh(cb);
}

void retro_set_audio_sample(retro_audio_sample_t cb)
{
    audio_cb = cb;
}

void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb)
{
    audio_batch_cb = cb;
    LibretroCore::setAudioSampleBatch(cb);
}

void retro_set_input_poll(retro_input_poll_t cb)
{
    input_poll_cb = cb;
    LibretroCore::setInputPoll(cb);
}

void retro_set_input_state(retro_input_state_t cb)
{
    input_state_cb = cb;
    LibretroCore::setInputState(cb);
}

void retro_init(void)
{
    LibretroCore::init();
}

void retro_deinit(void)
{
    LibretroCore::deinit();
}

unsigned retro_api_version(void)
{
    return RETRO_API_VERSION;
}

void retro_get_system_info(struct retro_system_info *info)
{
    memset(info, 0, sizeof(*info));
    info->library_name = "fheroes2";
    info->library_version = "1.1.0";
    info->valid_extensions = ""; // No specific extension needed
    info->need_fullpath = true;  // We need the full path to the game data directory
    info->block_extract = false;
}

void retro_get_system_av_info(struct retro_system_av_info *info)
{
    LibretroCore::getSystemAVInfo(info);
}

void retro_set_controller_port_device(unsigned port, unsigned device)
{
    (void)port;
    (void)device;
    // Handle controller configuration
}

void retro_reset(void)
{
    LibretroCore::reset();
}

void retro_run(void)
{
    // Poll input
    if (input_poll_cb) {
        input_poll_cb();
    }

    // Run one frame
    LibretroCore::run();
}

size_t retro_serialize_size(void)
{
    return LibretroCore::serializeSize();
}

bool retro_serialize(void *data, size_t size)
{
    return LibretroCore::serialize(data, size);
}

bool retro_unserialize(const void *data, size_t size)
{
    return LibretroCore::unserialize(data, size);
}

void retro_cheat_reset(void)
{
    // No cheats supported
}

void retro_cheat_set(unsigned index, bool enabled, const char *code)
{
    (void)index;
    (void)enabled;
    (void)code;
    // No cheats supported
}

bool retro_load_game(const struct retro_game_info *game)
{
    // Set pixel format to XRGB8888
    enum retro_pixel_format fmt = RETRO_PIXEL_FORMAT_XRGB8888;
    if (!environ_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &fmt)) {
        return false;
    }

    // Set up input descriptors
    struct retro_input_descriptor desc[] = {
        { 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_UP, "Cursor Up" },
        { 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_DOWN, "Cursor Down" },
        { 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_LEFT, "Cursor Left" },
        { 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_RIGHT, "Cursor Right" },
        { 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_A, "Left Click / Confirm" },
        { 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_B, "Right Click / Cancel" },
        { 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_X, "Open Menu" },
        { 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_Y, "Quick Save" },
        { 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_L, "Scroll Left" },
        { 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_R, "Scroll Right" },
        { 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_L2, "Scroll Up" },
        { 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_R2, "Scroll Down" },
        { 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_SELECT, "Toggle Minimap" },
        { 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_START, "Pause / System Menu" },
        { 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_X, "Mouse X" },
        { 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_Y, "Mouse Y" },
        { 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_LEFT, "Mouse Left Button" },
        { 0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_RIGHT, "Mouse Right Button" },
        { 0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_X, "Touch X" },
        { 0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_Y, "Touch Y" },
        { 0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_PRESSED, "Touch Press" },
        { 0, 0, 0, 0, nullptr }
    };
    environ_cb(RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS, desc);

    // Load the game
    const char* path = game ? game->path : nullptr;
    if (path) {
        game_path = path;
    }

    game_loaded = LibretroCore::loadGame(path);
    return game_loaded;
}

bool retro_load_game_special(unsigned game_type, const struct retro_game_info *info, size_t num_info)
{
    (void)game_type;
    (void)info;
    (void)num_info;
    return false;
}

void retro_unload_game(void)
{
    if (game_loaded) {
        LibretroCore::unloadGame();
        game_loaded = false;
        game_path.clear();
    }
}

unsigned retro_get_region(void)
{
    return RETRO_REGION_NTSC;
}

void *retro_get_memory_data(unsigned id)
{
    (void)id;
    return nullptr;
}

size_t retro_get_memory_size(unsigned id)
{
    (void)id;
    return 0;
}
