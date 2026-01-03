// SDL_timer stub header for libretro builds
#ifndef SDL_TIMER_H_LIBRETRO_STUB
#define SDL_TIMER_H_LIBRETRO_STUB

#include <cstdint>
#include <chrono>
#include <thread>

inline uint32_t SDL_GetTicks() {
    static auto start = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count());
}

inline uint64_t SDL_GetTicks64() {
    static auto start = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count());
}

inline void SDL_Delay(uint32_t ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

inline uint64_t SDL_GetPerformanceCounter() {
    return std::chrono::steady_clock::now().time_since_epoch().count();
}

inline uint64_t SDL_GetPerformanceFrequency() {
    return std::chrono::steady_clock::period::den / std::chrono::steady_clock::period::num;
}

#endif
