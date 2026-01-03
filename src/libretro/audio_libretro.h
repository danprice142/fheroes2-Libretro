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

#ifndef AUDIO_LIBRETRO_H
#define AUDIO_LIBRETRO_H

#ifdef TARGET_LIBRETRO

#include <cstdint>
#include <cstddef>
#include <vector>
#include <mutex>

#include "libretro.h"

namespace fheroes2
{
namespace libretro
{

// Libretro audio system
class LibretroAudio
{
public:
    static LibretroAudio& instance();

    void init();
    void quit();

    void setAudioCallback( retro_audio_sample_batch_t cb );

    // Mix and submit audio for one frame
    void submitAudio();

    // Sound effect playback
    int playSound( const uint8_t* data, uint32_t size, bool loop );
    void stopSound( int channel );
    void stopAllSounds();
    bool isSoundPlaying( int channel ) const;
    void setSoundVolume( int volumePercent );
    void setSoundPosition( int channel, int16_t angle, uint8_t distance );

    // Music playback
    void playMusic( const uint8_t* data, size_t size, bool loop );
    void playMusicPCM( const int16_t* samples, size_t frames, int sampleRate, int channels, bool loop );
    void stopMusic();
    bool isMusicPlaying() const;
    void setMusicVolume( int volumePercent );

    // Mute/unmute
    void mute();
    void unmute();
    bool isMuted() const { return _muted; }

    bool isValid() const { return _initialized; }

    // Get mix buffer for direct access (mixes audio and returns pointer)
    const int16_t* getMixBuffer( size_t frames );

    // Configuration
    static constexpr int SAMPLE_RATE = 44100;
    static constexpr int CHANNELS = 2; // Stereo
    static constexpr int MAX_SOUND_CHANNELS = 16;

private:
    LibretroAudio();
    ~LibretroAudio();

    LibretroAudio( const LibretroAudio& ) = delete;
    LibretroAudio& operator=( const LibretroAudio& ) = delete;

    retro_audio_sample_batch_t _audioCallback{ nullptr };

    // Audio mixing buffer
    std::vector<int16_t> _mixBuffer;

    // Sound channels
    struct SoundChannel
    {
        const uint8_t* data{ nullptr };
        uint32_t size{ 0 };
        uint32_t position{ 0 };
        bool loop{ false };
        bool active{ false };
        int volume{ 100 }; // 0-100
        int16_t panAngle{ 0 };
        uint8_t distance{ 0 };
    };

    SoundChannel _soundChannels[MAX_SOUND_CHANNELS];

    // Music state
    struct MusicState
    {
        std::vector<uint8_t> data;
        std::vector<int16_t> pcm;
        size_t position{ 0 };
        int sampleRate{ SAMPLE_RATE };
        int channels{ CHANNELS };
        bool loop{ false };
        bool playing{ false };
        int volume{ 100 };
    };

    MusicState _music;

    int _soundVolume{ 100 };
    int _musicVolume{ 75 };
    bool _muted{ false };
    bool _initialized{ false };

    mutable std::mutex _mutex;

    // Mix audio from all sources
    void mixAudio( int16_t* buffer, size_t frames );
};

// Audio namespace functions for compatibility
namespace Audio
{
    void Init();
    void Quit();
    void Mute();
    void Unmute();
    bool isValid();
}

// Mixer namespace functions for compatibility
namespace Mixer
{
    void SetChannels( int num );
    int getChannelCount();
    int Play( const uint8_t* ptr, uint32_t size, bool loop );
    void setVolume( int volumePercentage );
    void setPosition( int channelId, int16_t angle, uint8_t distance );
    void Stop( int channelId = -1 );
    bool isPlaying( int channelId );
}

// Music namespace functions for compatibility
namespace Music
{
    void Play( const uint8_t* data, size_t size, bool loop );
    void setVolume( int volumePercentage );
    void Stop();
    bool isPlaying();
}

} // namespace libretro
} // namespace fheroes2

#endif // TARGET_LIBRETRO

#endif // AUDIO_LIBRETRO_H
