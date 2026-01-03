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

#include "libretro_core.h"

#include <cstring>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <memory>
#include <thread>
#include <atomic>
#include <mutex>
#include <future>

#ifdef TARGET_LIBRETRO
// fheroes2 game engine headers
#include "game.h"
#include "agg.h"
#include "screen.h"
#include "screen_libretro.h"
#include "settings.h"
#include "system.h"
#include "image_palette.h"
#include "game_mode.h"
#include "localevent.h"
#include "cursor.h"
#include "localevent_libretro.h"
#include "audio_libretro.h"
#include "audio.h"
#include "audio_manager.h"
#include "dir.h"
#endif

// Log callback needs to be outside namespace for extern linkage
retro_log_printf_t log_cb = nullptr;

namespace LibretroCore {

// Callbacks
static retro_environment_t environ_cb = nullptr;
static retro_video_refresh_t video_cb = nullptr;
static retro_audio_sample_batch_t audio_batch_cb = nullptr;
static retro_input_poll_t input_poll_cb = nullptr;
static retro_input_state_t input_state_cb = nullptr;

// Directories
static std::string system_dir;
static std::string save_dir;

// Video state
static int video_width = DEFAULT_WIDTH;
static int video_height = DEFAULT_HEIGHT;
static std::vector<uint32_t> video_buffer;

// Audio state
static std::vector<int16_t> audio_buffer;
static const size_t AUDIO_BUFFER_SIZE = 2048;

// Input state
static InputState current_input;
static InputState prev_input;

// Game state
static bool initialized = false;
static bool game_running = false;
static std::atomic<bool> should_quit{false};

// Protect lifecycle transitions (load/unload/deinit) from reentrancy.
static std::recursive_mutex g_lifecycleMutex;
static bool g_isUnloading{ false };
static std::atomic<bool> g_shutdownInProgress{ false };
 static std::atomic<bool> g_frontendShutdownRequested{ false };

// Thread for game logic (fheroes2 has its own game loop)
static std::unique_ptr<std::thread> game_thread;
static std::mutex frame_mutex;

// Frame synchronization
static std::atomic<bool> frame_ready{false};
static std::vector<uint32_t> render_buffer;

// Forward declarations for fheroes2 integration
// These will be implemented to interface with the actual game code
namespace FHeroes2 {
    bool initialize(const std::string& dataPath, const std::string& savePath);
    void shutdown();
    void runFrame();
    void handleInput(const InputState& input);
    uint32_t* getFrameBuffer();
    int getFrameWidth();
    int getFrameHeight();
    int16_t* getAudioBuffer(size_t& frameCount);
    void reset();
    size_t getSaveStateSize();
    bool saveState(void* data, size_t size);
    bool loadState(const void* data, size_t size);
    bool isGameThreadRunning();
}

void log(retro_log_level level, const char* fmt, ...)
{
    if (!log_cb) return;
    
    char buffer[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);
    
    log_cb(level, "[fheroes2] %s", buffer);
}

void setEnvironment(retro_environment_t cb)
{
    environ_cb = cb;
}

void setVideoRefresh(retro_video_refresh_t cb)
{
    video_cb = cb;
}

void setAudioSampleBatch(retro_audio_sample_batch_t cb)
{
    audio_batch_cb = cb;
#ifdef TARGET_LIBRETRO
    // Set audio callback on LibretroAudio
    auto& libAudio = fheroes2::libretro::LibretroAudio::instance();
    libAudio.setAudioCallback(cb);
#endif
}

void setInputPoll(retro_input_poll_t cb)
{
    input_poll_cb = cb;
#ifdef TARGET_LIBRETRO
    // Set on LibretroInput only if both callbacks are available
    if (input_poll_cb && input_state_cb) {
        fheroes2::libretro::LibretroInput::instance().setInputCallbacks(input_poll_cb, input_state_cb);
    }
#endif
}

void setInputState(retro_input_state_t cb)
{
    input_state_cb = cb;
#ifdef TARGET_LIBRETRO
    // Set on LibretroInput only if both callbacks are available
    if (input_poll_cb && input_state_cb) {
        fheroes2::libretro::LibretroInput::instance().setInputCallbacks(input_poll_cb, input_state_cb);
    }
#endif
}

void setLogCallback(retro_log_printf_t cb)
{
    log_cb = cb;
}

void setSystemDirectory(const char* dir)
{
    if (dir) {
        system_dir = dir;
    }
}

void setSaveDirectory(const char* dir)
{
    if (dir) {
        save_dir = dir;
    }
}

void updateVariables()
{
    struct retro_variable var;
    
    // Check resolution setting
    var.key = "fheroes2_game_resolution";
    var.value = nullptr;
    if (environ_cb && environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &var) && var.value) {
        int new_width = DEFAULT_WIDTH;
        int new_height = DEFAULT_HEIGHT;
        
        if (strcmp(var.value, "640x480") == 0) {
            new_width = 640;
            new_height = 480;
        } else if (strcmp(var.value, "800x600") == 0) {
            new_width = 800;
            new_height = 600;
        } else if (strcmp(var.value, "1024x768") == 0) {
            new_width = 1024;
            new_height = 768;
        } else if (strcmp(var.value, "1280x960") == 0) {
            new_width = 1280;
            new_height = 960;
        }
        
        if (new_width != video_width || new_height != video_height) {
            video_width = new_width;
            video_height = new_height;
            video_buffer.resize(video_width * video_height);
            render_buffer.resize(video_width * video_height);
            
            // Notify frontend of geometry change
            struct retro_system_av_info av_info;
            getSystemAVInfo(&av_info);
            environ_cb(RETRO_ENVIRONMENT_SET_GEOMETRY, &av_info.geometry);
        }
    }
}

static void pollInput()
{
    if (!input_state_cb) return;
    
    prev_input = current_input;
    
    // Poll joypad
    current_input.joypadUp = input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_UP) != 0;
    current_input.joypadDown = input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_DOWN) != 0;
    current_input.joypadLeft = input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_LEFT) != 0;
    current_input.joypadRight = input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_RIGHT) != 0;
    current_input.joypadA = input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_A) != 0;
    current_input.joypadB = input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_B) != 0;
    current_input.joypadX = input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_X) != 0;
    current_input.joypadY = input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_Y) != 0;
    current_input.joypadL = input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_L) != 0;
    current_input.joypadR = input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_R) != 0;
    current_input.joypadL2 = input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_L2) != 0;
    current_input.joypadR2 = input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_R2) != 0;
    current_input.joypadSelect = input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_SELECT) != 0;
    current_input.joypadStart = input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_START) != 0;
    
    // Poll analog sticks
    current_input.leftStickX = input_state_cb(0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_X);
    current_input.leftStickY = input_state_cb(0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_Y);
    current_input.rightStickX = input_state_cb(0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_X);
    current_input.rightStickY = input_state_cb(0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_Y);
    
    // Poll mouse
    int16_t mouse_dx = input_state_cb(0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_X);
    int16_t mouse_dy = input_state_cb(0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_Y);
    current_input.mouseDeltaX = mouse_dx;
    current_input.mouseDeltaY = mouse_dy;
    current_input.mouseX += mouse_dx;
    current_input.mouseY += mouse_dy;
    
    // Clamp mouse position to screen bounds
    if (current_input.mouseX < 0) current_input.mouseX = 0;
    if (current_input.mouseY < 0) current_input.mouseY = 0;
    if (current_input.mouseX >= video_width) current_input.mouseX = video_width - 1;
    if (current_input.mouseY >= video_height) current_input.mouseY = video_height - 1;
    
    bool prev_mouse_left = current_input.mouseLeftHeld;
    bool prev_mouse_right = current_input.mouseRightHeld;
    
    current_input.mouseLeftHeld = input_state_cb(0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_LEFT) != 0;
    current_input.mouseRightHeld = input_state_cb(0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_RIGHT) != 0;
    
    current_input.mouseLeftPressed = current_input.mouseLeftHeld && !prev_mouse_left;
    current_input.mouseLeftReleased = !current_input.mouseLeftHeld && prev_mouse_left;
    current_input.mouseRightPressed = current_input.mouseRightHeld && !prev_mouse_right;
    current_input.mouseRightReleased = !current_input.mouseRightHeld && prev_mouse_right;
    
    // Poll pointer (touch)
    int16_t pointer_x = input_state_cb(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_X);
    int16_t pointer_y = input_state_cb(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_Y);
    current_input.pointerPressed = input_state_cb(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_PRESSED) != 0;
    
    // Convert pointer coordinates from [-0x7fff, 0x7fff] to screen coordinates
    if (current_input.pointerPressed) {
        current_input.pointerX = ((pointer_x + 0x7fff) * video_width) / 0xffff;
        current_input.pointerY = ((pointer_y + 0x7fff) * video_height) / 0xffff;
        
        // Also update mouse position from touch
        current_input.mouseX = current_input.pointerX;
        current_input.mouseY = current_input.pointerY;
    }
    
    // Use analog stick to move cursor if significant movement
    const int16_t DEADZONE = 8000;
    if (abs(current_input.leftStickX) > DEADZONE || abs(current_input.leftStickY) > DEADZONE) {
        current_input.mouseX += (current_input.leftStickX / 4096);
        current_input.mouseY += (current_input.leftStickY / 4096);
        
        // Clamp again
        if (current_input.mouseX < 0) current_input.mouseX = 0;
        if (current_input.mouseY < 0) current_input.mouseY = 0;
        if (current_input.mouseX >= video_width) current_input.mouseX = video_width - 1;
        if (current_input.mouseY >= video_height) current_input.mouseY = video_height - 1;
    }
    
    // D-pad also moves cursor
    const int DPAD_SPEED = 8;
    if (current_input.joypadUp) current_input.mouseY -= DPAD_SPEED;
    if (current_input.joypadDown) current_input.mouseY += DPAD_SPEED;
    if (current_input.joypadLeft) current_input.mouseX -= DPAD_SPEED;
    if (current_input.joypadRight) current_input.mouseX += DPAD_SPEED;
    
    // Clamp again after D-pad movement
    if (current_input.mouseX < 0) current_input.mouseX = 0;
    if (current_input.mouseY < 0) current_input.mouseY = 0;
    if (current_input.mouseX >= video_width) current_input.mouseX = video_width - 1;
    if (current_input.mouseY >= video_height) current_input.mouseY = video_height - 1;
    
    // A button simulates left click, B simulates right click
    if (current_input.joypadA && !prev_input.joypadA) {
        current_input.mouseLeftPressed = true;
    }
    if (!current_input.joypadA && prev_input.joypadA) {
        current_input.mouseLeftReleased = true;
    }
    if (current_input.joypadA) {
        current_input.mouseLeftHeld = true;
    }
    
    if (current_input.joypadB && !prev_input.joypadB) {
        current_input.mouseRightPressed = true;
    }
    if (!current_input.joypadB && prev_input.joypadB) {
        current_input.mouseRightReleased = true;
    }
    if (current_input.joypadB) {
        current_input.mouseRightHeld = true;
    }
}

bool init()
{
    // Initialize video buffer
    video_buffer.resize(video_width * video_height);
    render_buffer.resize(video_width * video_height);
    
    // Initialize audio buffer
    audio_buffer.resize(AUDIO_BUFFER_SIZE * 2); // Stereo
    
    // Initialize input
    current_input = InputState();
    prev_input = InputState();
    current_input.mouseX = video_width / 2;
    current_input.mouseY = video_height / 2;
    
    initialized = true;
    
    return true;
}

static void deinit_impl();

void deinit()
{
    std::unique_lock<std::recursive_mutex> lock( g_lifecycleMutex );

    if ( !initialized ) {
        return;
    }

    // Ensure game is unloaded before tearing down core state.
    if ( game_running ) {
        // Avoid holding the lifecycle lock while shutdown joins the game thread.
        // unloadGame() will take care of its own locking.
    }

    // Release lock and unload if needed.
    const bool shouldUnload = game_running;

    // (Scope trick) unlock before calling unloadGame().
    // NOLINTNEXTLINE(bugprone-empty-catch)
    try {
        lock.unlock();
    }
    catch ( ... ) {
        // nothing
    }

    if ( shouldUnload ) {
        unloadGame();
    }

    lock.lock();

    // Re-run deinit logic with safe ordering.
    deinit_impl();
}

static void deinit_impl()
{
    // Null callbacks so we can't call into frontend after deinit.
    video_cb = nullptr;
    audio_batch_cb = nullptr;
    input_poll_cb = nullptr;
    input_state_cb = nullptr;

    video_buffer.clear();
    render_buffer.clear();
    audio_buffer.clear();

    initialized = false;
}

bool loadGame(const char* path)
{
    // Determine data path
    std::string data_path;
    if (path && strlen(path) > 0) {
        data_path = path;
        // If path points to a file, get its directory
        size_t last_sep = data_path.find_last_of("/\\");
        if (last_sep != std::string::npos) {
            data_path = data_path.substr(0, last_sep);
        }
    } else if (!system_dir.empty()) {
        data_path = system_dir + "/fheroes2";
    } else {
        log(RETRO_LOG_ERROR, "No game path or system directory available\n");
        return false;
    }
    
    // Determine save path
    std::string save_path = save_dir.empty() ? data_path : save_dir;
    
    // Initialize fheroes2
    if (!FHeroes2::initialize(data_path, save_path)) {
        log(RETRO_LOG_ERROR, "Failed to initialize fheroes2\n");
        return false;
    }
    
    game_running = true;
    should_quit = false;
    
    // Update variables from core options
    updateVariables();
    
    return true;
}

void unloadGame()
{
    bool doShutdown = false;

    {
        std::lock_guard<std::recursive_mutex> lock( g_lifecycleMutex );

        if ( !game_running ) {
            return;
        }

        if ( g_isUnloading ) {
            return;
        }

        g_isUnloading = true;
        g_shutdownInProgress = true;

        // Request a quit event so the game's LocalEvent loops can exit immediately.
#ifdef TARGET_LIBRETRO
        fheroes2::libretro::LibretroInput::instance().requestQuit();
#endif

        should_quit = true;
        doShutdown = true;
        // Mark as not running immediately so retro_run stops doing work.
        game_running = false;
    }

    if ( doShutdown ) {
        // IMPORTANT: do not hold lifecycle locks while joining threads inside shutdown.
        FHeroes2::shutdown();
    }

    {
        std::lock_guard<std::recursive_mutex> lock( g_lifecycleMutex );
        g_isUnloading = false;
        g_shutdownInProgress = false;
    }
}

void run()
{
    if ( g_shutdownInProgress ) {
        return;
    }
    if (!game_running) return;

    if ( g_frontendShutdownRequested.exchange( false ) ) {
        if ( environ_cb ) {
            environ_cb( RETRO_ENVIRONMENT_SHUTDOWN, nullptr );
        }
        return;
    }
    
    // Check for variable updates
    bool updated = false;
    if (environ_cb && environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE, &updated) && updated) {
        updateVariables();
    }
    
    // Poll input
    pollInput();
    
    // Pass input to fheroes2
    FHeroes2::handleInput(current_input);
    
    // Run one frame of game logic
    FHeroes2::runFrame();
    
    // Get frame buffer from fheroes2
    uint32_t* frame = FHeroes2::getFrameBuffer();
    int frame_width = FHeroes2::getFrameWidth();
    int frame_height = FHeroes2::getFrameHeight();
    
    // Sync video dimensions with frame dimensions
    if (frame_width > 0 && frame_height > 0 && (frame_width != video_width || frame_height != video_height)) {
        video_width = frame_width;
        video_height = frame_height;
        video_buffer.resize(video_width * video_height);
        render_buffer.resize(video_width * video_height);
        
        // Notify frontend of geometry change
        if (environ_cb) {
            struct retro_game_geometry geometry;
            geometry.base_width = video_width;
            geometry.base_height = video_height;
            geometry.max_width = 1920;
            geometry.max_height = 1080;
            geometry.aspect_ratio = (float)video_width / (float)video_height;
            environ_cb(RETRO_ENVIRONMENT_SET_GEOMETRY, &geometry);
        }
    }
    
    // Copy frame to video buffer (includes cursor drawn by game's software emulation)
    if (frame && frame_width > 0 && frame_height > 0) {
        size_t copy_size = std::min((size_t)(frame_width * frame_height), video_buffer.size());
        memcpy(video_buffer.data(), frame, copy_size * sizeof(uint32_t));
    }
    
    // Submit video frame
    if (video_cb) {
        video_cb(video_buffer.data(), video_width, video_height, video_width * sizeof(uint32_t));
    }
    
    // Get audio from fheroes2
    size_t audio_frames = 0;
    int16_t* audio = FHeroes2::getAudioBuffer(audio_frames);
    
    if (audio && audio_frames > 0 && audio_batch_cb) {
        audio_batch_cb(audio, audio_frames);
    } else if (audio_batch_cb) {
        // Submit silence if no audio available
        size_t silence_frames = (size_t)(SAMPLE_RATE / FPS);
        audio_buffer.assign(silence_frames * 2, 0);
        audio_batch_cb(audio_buffer.data(), silence_frames);
    }
}

void reset()
{
    if (game_running) {
        FHeroes2::reset();
    }
    
    // Reset input state
    current_input = InputState();
    prev_input = InputState();
    current_input.mouseX = video_width / 2;
    current_input.mouseY = video_height / 2;
}

size_t serializeSize()
{
    if (!game_running) return 0;
    return FHeroes2::getSaveStateSize();
}

bool serialize(void* data, size_t size)
{
    if (!game_running || !data || size == 0) return false;
    return FHeroes2::saveState(data, size);
}

bool unserialize(const void* data, size_t size)
{
    if (!game_running || !data || size == 0) return false;
    return FHeroes2::loadState(data, size);
}

void getSystemAVInfo(struct retro_system_av_info* info)
{
    if (!info) return;
    
    memset(info, 0, sizeof(*info));
    
    info->geometry.base_width = video_width;
    info->geometry.base_height = video_height;
    info->geometry.max_width = MAX_WIDTH;
    info->geometry.max_height = MAX_HEIGHT;
    info->geometry.aspect_ratio = (float)video_width / (float)video_height;
    
    info->timing.fps = FPS;
    info->timing.sample_rate = SAMPLE_RATE;
}

const InputState& getInputState()
{
    return current_input;
}

uint32_t* getVideoBuffer()
{
    return video_buffer.data();
}

int getVideoWidth()
{
    return video_width;
}

int getVideoHeight()
{
    return video_height;
}

int getVideoPitch()
{
    return video_width * sizeof(uint32_t);
}

int16_t* getAudioBuffer()
{
    return audio_buffer.data();
}

size_t getAudioFrames()
{
    return audio_buffer.size() / 2;
}

// Real fheroes2 game engine integration
namespace FHeroes2 {

static std::vector<uint32_t> frame_buffer;
static std::vector<int16_t> audio_buf;
static int fb_width = DEFAULT_WIDTH;
static int fb_height = DEFAULT_HEIGHT;
static bool game_initialized = false;
static fheroes2::GameMode current_game_mode = fheroes2::GameMode::MAIN_MENU;
static std::vector<uint8_t> current_palette(256 * 3);
static std::unique_ptr<AGG::AGGInitializer> agg_initializer;
static std::unique_ptr<std::thread> game_thread;
static std::atomic<bool> game_thread_running{false};
static std::mutex frame_mutex;
static std::vector<uint32_t> thread_frame_buffer;
static std::atomic<uint32_t> thread_frame_seq{ 0 };

// Audio manager - CRITICAL: must be initialized after AGG and Audio::Init()
static std::unique_ptr<AudioManager::AudioInitializer> audio_manager_initializer;

// Forward declaration
static void gameThreadFunc();

bool initialize(const std::string& dataPath, const std::string& savePath)
{
#ifdef TARGET_LIBRETRO
    try {
        // Set up fheroes2 paths
        Settings& conf = Settings::Get();
        
        // The dataPath from libretro is typically: "D:/RetroArch/system/fheroes2"
        // But AGGInitializer searches in "data/" subdirectory from the program path
        // We need files at: "D:/RetroArch/system/data/heroes2.agg"
        // So set program path to: "D:/RetroArch/system"
        
        std::string basePath = savePath; // Use save directory as base
        
        // If savePath is like "saves/fheroes2", find the RetroArch root
        size_t savePos = basePath.find("saves");
        if (savePos != std::string::npos) {
            basePath = basePath.substr(0, savePos);
            // Remove trailing slash
            if (!basePath.empty() && (basePath.back() == '/' || basePath.back() == '\\')) {
                basePath.pop_back();
            }
            basePath = System::concatPath(basePath, "system");
        }
        
        // Root directory handling for libretro:
        // - Original data lives in RetroArch system dir under "data/" (e.g. system/data/heroes2.agg)
        // - Community assets (maps/music/etc) are commonly placed under "system/fheroes2/"
        // The engine uses Settings::GetRootDirs() for file discovery (maps are searched via FindFiles("maps", ...)).
        // GetRootDirs includes BOTH:
        //   - env var FHEROES2_DATA (single path)
        //   - parent directory of Settings::_programPath
        // So we set:
        //   - FHEROES2_DATA = <basePath> (to keep data/ working)
        //   - programPath = <basePath>/fheroes2/<dummy_file> if that directory exists, so maps/ resolves to system/fheroes2/maps
        const std::string fheroes2Root = System::concatPath( basePath, "fheroes2" );
        const bool fheroes2RootExists = System::IsDirectory( fheroes2Root );

#if defined(_WIN32)
        _putenv_s( "FHEROES2_DATA", basePath.c_str() );
#else
        setenv( "FHEROES2_DATA", basePath.c_str(), 1 );
#endif

        // Set the program path - GetRootDirs uses GetParentDirectory(_programPath)
        // So we need to set path to a "file" inside the directory we want as an additional root.
        const std::string programRootDir = fheroes2RootExists ? fheroes2Root : basePath;
        const std::string programPath = System::concatPath( programRootDir, "fheroes2_libretro" );
        conf.SetProgramPath( programPath.c_str() );
        
        // Verify files exist before initializing (in data/ subdirectory)
        std::string dataDir = System::concatPath(basePath, "data");
        std::string heroes2AggPath = System::concatPath(dataDir, "heroes2.agg");
        
        if (!System::IsFile(heroes2AggPath)) {
            log(RETRO_LOG_ERROR, "heroes2.agg not found at %s\n", dataDir.c_str());
            return false;
        }
        
        // Initialize AGG file system
        try {
            agg_initializer = std::make_unique<AGG::AGGInitializer>();
            const std::string& origPath = agg_initializer->getOriginalAGGFilePath();
            
            if (origPath.empty()) {
                log(RETRO_LOG_ERROR, "AGGInitializer failed to find original AGG file\n");
                return false;
            }
        }
        catch (const std::exception& e) {
            log(RETRO_LOG_ERROR, "Failed to initialize AGG file system: %s\n", e.what());
            return false;
        }
        
        // Set resolution
        fb_width = video_width;
        fb_height = video_height;
        frame_buffer.resize(fb_width * fb_height);
        
        fheroes2::Display& display = fheroes2::Display::instance();
        fheroes2::ResolutionInfo resInfo;
        resInfo.gameWidth = fb_width;
        resInfo.gameHeight = fb_height;
        resInfo.screenWidth = fb_width;
        resInfo.screenHeight = fb_height;
        display.setResolution(resInfo);
        
        // Load palette
        const std::vector<uint8_t> paletteData = AGG::getDataFromAggFile("KB.PAL", false);
        if (!paletteData.empty()) {
            fheroes2::setGamePalette(paletteData);
            
            // CRITICAL: Update Display's palette and trigger engine updatePalette
            // This matches what the PC version does in fheroes2.cpp
            display.changePalette(nullptr, true);
            
            if (paletteData.size() >= 768) {
                std::copy(paletteData.begin(), paletteData.begin() + 768, current_palette.begin());
            }
        } else {
            log(RETRO_LOG_ERROR, "[PALETTE] KB.PAL load FAILED - palette will be wrong!\n");
        }
        
        // Initialize audio
        Audio::Init();
        
        const std::string& origAggPath = agg_initializer->getOriginalAGGFilePath();
        const std::string& expAggPath = agg_initializer->getExpansionAGGFilePath();
        ListFiles midiSoundFonts;
        std::string timidityCfgPath;
        
        try {
            audio_manager_initializer = std::make_unique<AudioManager::AudioInitializer>(
                origAggPath, expAggPath, midiSoundFonts, timidityCfgPath);
        }
        catch (const std::exception& e) {
            log(RETRO_LOG_ERROR, "Failed to initialize audio: %s\n", e.what());
        }
        
        // Initialize game
        Game::Init();
        
        game_initialized = true;
        current_game_mode = fheroes2::GameMode::MAIN_MENU;
        
        // Capture completed frames from the game thread during Display::render().
        // LibretroRenderEngine::render() is called by Display::render() and converts
        // the 8-bit image to 32-bit XRGB8888 in its frame buffer.
        // We copy from the engine's buffer to thread_frame_buffer for thread safety.
        {
            fheroes2::Display & display = fheroes2::Display::instance();
            display.subscribe(
                []( std::vector<uint8_t> & ) {
                    return false;
                },
                []() {
                    // Get the LibretroRenderEngine's frame buffer (already converted to XRGB8888)
                    fheroes2::libretro::LibretroRenderEngine & engine = fheroes2::libretro::getLibretroEngine();
                    const uint32_t * engineBuffer = engine.getFrameBuffer();
                    const int w = engine.getFrameWidth();
                    const int h = engine.getFrameHeight();
                    
                    if ( engineBuffer == nullptr || w <= 0 || h <= 0 ) {
                        return;
                    }

                    const size_t pixelCount = static_cast<size_t>( w ) * static_cast<size_t>( h );

                    std::lock_guard<std::mutex> lock( frame_mutex );
                    if ( thread_frame_buffer.size() != pixelCount ) {
                        thread_frame_buffer.resize( pixelCount );
                    }

                    std::memcpy( thread_frame_buffer.data(), engineBuffer, pixelCount * sizeof( uint32_t ) );
                    thread_frame_seq.fetch_add( 1, std::memory_order_release );
                } );
        }
         
        // Start game thread
        game_thread_running = true;
        thread_frame_buffer.resize(fb_width * fb_height);
        game_thread = std::make_unique<std::thread>(gameThreadFunc);
        
        return true;
    }
    catch (const std::exception& ex) {
        log(RETRO_LOG_ERROR, "Exception during initialization: %s\n", ex.what());
        return false;
    }
#else
    (void)dataPath;
    (void)savePath;
    log(RETRO_LOG_ERROR, "Not compiled with TARGET_LIBRETRO\n");
    return false;
#endif
}

void shutdown()
{
#ifdef TARGET_LIBRETRO
    if (game_initialized) {
        // Reinforce quit request in case shutdown was triggered before the event system saw it.
        fheroes2::libretro::LibretroInput::instance().requestQuit();

        // Stop game thread
        game_thread_running = false;
        if (game_thread && game_thread->joinable()) {
            game_thread->join();
        }
        game_thread.reset();

        audio_manager_initializer.reset();

        fheroes2::Display::instance().release();
        agg_initializer.reset();
        game_initialized = false;
    }
#endif
    frame_buffer.clear();
    thread_frame_buffer.clear();
    audio_buf.clear();
}

static void gameThreadFunc()
{
    try {
        int loopCount = 0;
        bool isFirstRun = Settings::Get().isFirstGameRun();

        // Keep behavior aligned with upstream Game::mainGameLoop(), but remain abortable
        // via game_thread_running flag (RetroArch shutdown).
        bool isProbablyDemoVersion = false;
        
        // Run the main game loop
        while ( game_thread_running ) {
            loopCount++;
            
            // Check if quit was requested from input system
            if (fheroes2::libretro::LibretroInput::instance().isQuitRequested()) {
                current_game_mode = fheroes2::GameMode::QUIT_GAME;
            }

            switch ( current_game_mode ) {
            case fheroes2::GameMode::QUIT_GAME:
                // Ensure LocalEvent and SDL pump loops exit immediately.
                fheroes2::libretro::LibretroInput::instance().requestQuit();

                // Request frontend shutdown, but dispatch it from the main libretro thread.
                g_frontendShutdownRequested.store( true );
                game_thread_running = false;
                break;
            case fheroes2::GameMode::MAIN_MENU:
                current_game_mode = Game::MainMenu( isFirstRun );
                isFirstRun = false;
                break;
            case fheroes2::GameMode::NEW_GAME:
                current_game_mode = Game::NewGame( isProbablyDemoVersion );
                isProbablyDemoVersion = false;
                break;
            case fheroes2::GameMode::LOAD_GAME:
                current_game_mode = Game::LoadGame();
                break;
            case fheroes2::GameMode::HIGHSCORES_STANDARD:
                current_game_mode = Game::DisplayHighScores( false );
                break;
            case fheroes2::GameMode::HIGHSCORES_CAMPAIGN:
                current_game_mode = Game::DisplayHighScores( true );
                break;
            case fheroes2::GameMode::CREDITS:
                current_game_mode = Game::Credits();
                break;
            case fheroes2::GameMode::NEW_STANDARD:
                current_game_mode = Game::NewStandard();
                break;
            case fheroes2::GameMode::NEW_SUCCESSION_WARS_CAMPAIGN:
                current_game_mode = Game::NewSuccessionWarsCampaign();
                break;
            case fheroes2::GameMode::NEW_PRICE_OF_LOYALTY_CAMPAIGN:
                current_game_mode = Game::NewPriceOfLoyaltyCampaign();
                break;
            case fheroes2::GameMode::NEW_BATTLE_ONLY:
                current_game_mode = Game::NewBattleOnly();
                break;
            case fheroes2::GameMode::LOAD_STANDARD:
                current_game_mode = Game::LoadStandard();
                break;
            case fheroes2::GameMode::LOAD_CAMPAIGN:
                current_game_mode = Game::LoadCampaign();
                break;
            case fheroes2::GameMode::LOAD_HOT_SEAT:
                current_game_mode = Game::LoadHotseat();
                break;
            case fheroes2::GameMode::SELECT_SCENARIO_ONE_HUMAN_PLAYER:
            case fheroes2::GameMode::SELECT_SCENARIO_TWO_HUMAN_PLAYERS:
            case fheroes2::GameMode::SELECT_SCENARIO_THREE_HUMAN_PLAYERS:
            case fheroes2::GameMode::SELECT_SCENARIO_FOUR_HUMAN_PLAYERS:
            case fheroes2::GameMode::SELECT_SCENARIO_FIVE_HUMAN_PLAYERS:
            case fheroes2::GameMode::SELECT_SCENARIO_SIX_HUMAN_PLAYERS: {
                const uint8_t humanPlayerCount = static_cast<uint8_t>( static_cast<int>( current_game_mode )
                                                                      - static_cast<int>( fheroes2::GameMode::SELECT_SCENARIO_ONE_HUMAN_PLAYER ) );
                current_game_mode = Game::SelectScenario( humanPlayerCount + 1 );
                break;
            }
            case fheroes2::GameMode::START_GAME:
                current_game_mode = Game::StartGame();
                break;
            case fheroes2::GameMode::SELECT_CAMPAIGN_SCENARIO:
                current_game_mode = Game::SelectCampaignScenario( fheroes2::GameMode::MAIN_MENU, false );
                break;
            case fheroes2::GameMode::COMPLETE_CAMPAIGN_SCENARIO:
                current_game_mode = Game::CompleteCampaignScenario( false );
                break;
            case fheroes2::GameMode::COMPLETE_CAMPAIGN_SCENARIO_FROM_LOAD_FILE:
                current_game_mode = Game::CompleteCampaignScenario( true );
                while ( current_game_mode == fheroes2::GameMode::SELECT_CAMPAIGN_SCENARIO ) {
                    current_game_mode = Game::SelectCampaignScenario( fheroes2::GameMode::LOAD_CAMPAIGN, false );
                }
                break;
            case fheroes2::GameMode::START_BATTLE_ONLY_MODE:
                current_game_mode = Game::StartBattleOnly();
                break;
            default:
                log( RETRO_LOG_ERROR, "[GAME] Unhandled game mode: %d. Forcing MAIN_MENU to avoid deadlock.\n", static_cast<int>( current_game_mode ) );
                current_game_mode = fheroes2::GameMode::MAIN_MENU;
                break;
            }
            
            // Small yield to prevent CPU spinning
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
    catch (const std::exception& ex) {
        log(RETRO_LOG_ERROR, "Exception in game thread: %s\n", ex.what());
    }
}

void runFrame()
{
#ifdef TARGET_LIBRETRO
    if (!game_initialized) return;
    
    static int frameCount = 0;
    static int nonZeroPixels = 0;
    
    try {
        // Poll input from main thread and update LibretroInput
        // This is critical - libretro callbacks must be called from main thread
        if (input_poll_cb) {
            input_poll_cb();
        }
        if (input_poll_cb && input_state_cb) {
            // Update LibretroInput with fresh data from main thread
            auto& libInput = fheroes2::libretro::LibretroInput::instance();
            libInput.pollInputFromMainThread(input_state_cb);
        }
        
        // Get the display buffer from the game thread
        fheroes2::Display& display = fheroes2::Display::instance();
        
        // Detect resolution changes from the game
        int newWidth = display.width();
        int newHeight = display.height();
        if (newWidth > 0 && newHeight > 0 && (newWidth != fb_width || newHeight != fb_height)) {
            fb_width = newWidth;
            fb_height = newHeight;
            frame_buffer.resize(fb_width * fb_height);
            {
                std::lock_guard<std::mutex> lock( frame_mutex );
                thread_frame_buffer.resize( static_cast<size_t>( fb_width ) * static_cast<size_t>( fb_height ) );
            }
            video_width = fb_width;
            video_height = fb_height;
            video_buffer.resize(video_width * video_height);
            render_buffer.resize(video_width * video_height);
            
            // Update LibretroInput screen dimensions
            auto& libInput = fheroes2::libretro::LibretroInput::instance();
            libInput.setScreenSize(fb_width, fb_height);
            
            // Notify frontend of geometry change
            if (environ_cb) {
                struct retro_game_geometry geometry;
                geometry.base_width = fb_width;
                geometry.base_height = fb_height;
                geometry.max_width = 1920;
                geometry.max_height = 1080;
                geometry.aspect_ratio = (float)fb_width / (float)fb_height;
                environ_cb(RETRO_ENVIRONMENT_SET_GEOMETRY, &geometry);
            }
        }
        
        // Present the last fully rendered frame produced by the game thread.
        // This avoids tearing by never reading Display::image() from the main thread.
        {
            std::lock_guard<std::mutex> lock( frame_mutex );
            if ( thread_frame_buffer.size() == static_cast<size_t>( fb_width ) * static_cast<size_t>( fb_height ) ) {
                if ( frame_buffer.size() != thread_frame_buffer.size() ) {
                    frame_buffer.resize( thread_frame_buffer.size() );
                }
                std::memcpy( frame_buffer.data(), thread_frame_buffer.data(), thread_frame_buffer.size() * sizeof( uint32_t ) );
            }
        }
        
        frameCount++;
    }
    catch (const std::exception& ex) {
        log(RETRO_LOG_ERROR, "Exception in runFrame: %s\n", ex.what());
    }
#endif
}

void handleInput(const InputState& input)
{
#ifdef TARGET_LIBRETRO
    if (!game_initialized) return;
    
    // Convert libretro input to fheroes2 LocalEvent
    // This is a simplified version - full implementation would need more mapping
    (void)input;
    // TODO: Map input to fheroes2's LocalEvent system
#else
    (void)input;
#endif
}

uint32_t* getFrameBuffer()
{
    return frame_buffer.data();
}

int getFrameWidth()
{
    return fb_width;
}

int getFrameHeight()
{
    return fb_height;
}

int16_t* getAudioBuffer(size_t& frameCount)
{
    // Use LibretroAudio to get mixed audio
    auto& libAudio = fheroes2::libretro::LibretroAudio::instance();
    frameCount = (size_t)(SAMPLE_RATE / FPS);
    
    // Get the mix buffer from LibretroAudio
    const int16_t* mixBuffer = libAudio.getMixBuffer(frameCount);
    if (mixBuffer) {
        audio_buf.resize(frameCount * 2);
        std::memcpy(audio_buf.data(), mixBuffer, frameCount * 2 * sizeof(int16_t));
    } else {
        // Fallback to silence
        audio_buf.resize(frameCount * 2, 0);
    }
    return audio_buf.data();
}

void reset()
{
}

size_t getSaveStateSize()
{
    // Placeholder - actual save state size would be returned here
    return 0;
}

bool saveState(void* data, size_t size)
{
    (void)data;
    (void)size;
    return false; // Not implemented yet
}

bool loadState(const void* data, size_t size)
{
    (void)data;
    (void)size;
    return false; // Not implemented yet
}

bool isGameThreadRunning()
{
    return game_thread_running;
}

} // namespace FHeroes2

} // namespace LibretroCore
