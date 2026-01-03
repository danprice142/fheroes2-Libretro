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

#include "audio_libretro.h"
#include "audio.h"  // For Music::PlaybackMode enum

#include <algorithm>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <fstream>
#include <optional>
#include <utility>
#include <string>
#include <map>
#include <vector>

// stb_vorbis is compiled into the libretro target (see src/libretro/CMakeLists.txt)
// Forward declaration for decode helper.
extern "C" int stb_vorbis_decode_memory( const unsigned char * mem, int len, int * channels, int * sample_rate, short ** output );

// Forward declarations
struct ListFiles;

namespace fheroes2
{
namespace libretro
{

LibretroAudio& LibretroAudio::instance()
{
    static LibretroAudio instance;
    return instance;
}

LibretroAudio::LibretroAudio()
{
    // Initialize sound channels
    for ( int i = 0; i < MAX_SOUND_CHANNELS; ++i ) {
        _soundChannels[i] = SoundChannel();
    }
}

LibretroAudio::~LibretroAudio()
{
    quit();
}

void LibretroAudio::init()
{
    std::lock_guard<std::mutex> lock( _mutex );
    
    // Allocate mix buffer for one frame (60fps = ~735 samples per frame at 44100Hz)
    const size_t samplesPerFrame = SAMPLE_RATE / 60;
    _mixBuffer.resize( samplesPerFrame * CHANNELS, 0 );
    
    _initialized = true;
}

void LibretroAudio::quit()
{
    std::lock_guard<std::mutex> lock( _mutex );
    
    stopAllSounds();
    stopMusic();
    
    _mixBuffer.clear();
    _initialized = false;
}

void LibretroAudio::setAudioCallback( retro_audio_sample_batch_t cb )
{
    _audioCallback = cb;
}

void LibretroAudio::submitAudio()
{
    if ( !_audioCallback || !_initialized ) {
        return;
    }

    std::lock_guard<std::mutex> lock( _mutex );

    const size_t samplesPerFrame = SAMPLE_RATE / 60;
    
    // Clear mix buffer
    std::fill( _mixBuffer.begin(), _mixBuffer.end(), 0 );
    
    // Mix audio
    if ( !_muted ) {
        mixAudio( _mixBuffer.data(), samplesPerFrame );
    }
    
    // Submit to libretro frontend
    _audioCallback( _mixBuffer.data(), samplesPerFrame );
}

int LibretroAudio::playSound( const uint8_t* data, uint32_t size, bool loop )
{
    std::lock_guard<std::mutex> lock( _mutex );
    
    // Find free channel
    for ( int i = 0; i < MAX_SOUND_CHANNELS; ++i ) {
        if ( !_soundChannels[i].active ) {
            _soundChannels[i].data = data;
            _soundChannels[i].size = size;
            _soundChannels[i].position = 0;
            _soundChannels[i].loop = loop;
            _soundChannels[i].active = true;
            // Keep per-channel volume at 100. Master volume is applied during mixing.
            _soundChannels[i].volume = 100;
            _soundChannels[i].panAngle = 0;
            _soundChannels[i].distance = 0;
            
            return i;
        }
    }
    
    return -1; // No free channel
}

void LibretroAudio::stopSound( int channel )
{
    std::lock_guard<std::mutex> lock( _mutex );
    
    if ( channel >= 0 && channel < MAX_SOUND_CHANNELS ) {
        _soundChannels[channel].active = false;
    }
}

void LibretroAudio::stopAllSounds()
{
    for ( int i = 0; i < MAX_SOUND_CHANNELS; ++i ) {
        _soundChannels[i].active = false;
    }
}

bool LibretroAudio::isSoundPlaying( int channel ) const
{
    std::lock_guard<std::mutex> lock( _mutex );
    
    if ( channel >= 0 && channel < MAX_SOUND_CHANNELS ) {
        return _soundChannels[channel].active;
    }
    return false;
}

void LibretroAudio::setSoundVolume( int volumePercent )
{
    _soundVolume = std::clamp( volumePercent, 0, 100 );
}

void LibretroAudio::setSoundPosition( int channel, int16_t angle, uint8_t distance )
{
    std::lock_guard<std::mutex> lock( _mutex );
    
    if ( channel >= 0 && channel < MAX_SOUND_CHANNELS ) {
        _soundChannels[channel].panAngle = angle;
        _soundChannels[channel].distance = distance;
    }
}

void LibretroAudio::playMusic( const uint8_t* data, size_t size, bool loop )
{
    std::lock_guard<std::mutex> lock( _mutex );
    
    _music.data.assign( data, data + size );
    _music.pcm.clear();
    _music.position = 0;
    _music.sampleRate = SAMPLE_RATE;
    _music.channels = CHANNELS;
    _music.loop = loop;
    _music.playing = true;
    // Keep per-track volume at 100. Master volume is applied during mixing.
    _music.volume = 100;
}

void LibretroAudio::playMusicPCM( const int16_t* samples, size_t frames, int sampleRate, int channels, bool loop )
{
    std::lock_guard<std::mutex> lock( _mutex );

    if ( samples == nullptr || frames == 0 || sampleRate <= 0 || ( channels != 1 && channels != 2 ) ) {
        _music.playing = false;
        _music.pcm.clear();
        _music.data.clear();
        _music.position = 0;
        return;
    }

    const size_t sampleCount = frames * static_cast<size_t>( channels );
    _music.pcm.assign( samples, samples + sampleCount );
    _music.data.clear();
    _music.position = 0;
    _music.sampleRate = sampleRate;
    _music.channels = channels;
    _music.loop = loop;
    _music.playing = true;
    _music.volume = 100;
}

void LibretroAudio::stopMusic()
{
    std::lock_guard<std::mutex> lock( _mutex );
    
    _music.playing = false;
    _music.data.clear();
    _music.pcm.clear();
    _music.position = 0;
}

bool LibretroAudio::isMusicPlaying() const
{
    return _music.playing;
}

void LibretroAudio::setMusicVolume( int volumePercent )
{
    _musicVolume = std::clamp( volumePercent, 0, 100 );
    // Do not mirror master volume into per-track volume to avoid double scaling.
}

void LibretroAudio::mute()
{
    _muted = true;
}

void LibretroAudio::unmute()
{
    _muted = false;
}

const int16_t* LibretroAudio::getMixBuffer( size_t frames )
{
    std::lock_guard<std::mutex> lock( _mutex );
    
    if ( !_initialized ) {
        return nullptr;
    }
    
    // Resize buffer if needed
    const size_t requiredSize = frames * CHANNELS;
    if ( _mixBuffer.size() < requiredSize ) {
        _mixBuffer.resize( requiredSize, 0 );
    }
    
    // Clear mix buffer
    std::fill( _mixBuffer.begin(), _mixBuffer.begin() + requiredSize, 0 );
    
    // Mix audio if not muted
    if ( !_muted ) {
        mixAudio( _mixBuffer.data(), frames );
    }
    
    return _mixBuffer.data();
}

// Helper: Parse WAV header and return pointer to PCM data and format info
struct WavInfo {
    const uint8_t* pcmData;
    size_t pcmSize;
    uint16_t channels;
    uint32_t sampleRate;
    uint16_t bitsPerSample;
    bool valid;
};

static WavInfo parseWavHeader( const uint8_t* data, size_t size )
{
    WavInfo info = { nullptr, 0, 0, 0, 0, false };
    
    if ( size < 44 ) {
        return info;
    }
    
    // Check RIFF header
    if ( data[0] != 'R' || data[1] != 'I' || data[2] != 'F' || data[3] != 'F' ) {
        return info;
    }
    
    // Check WAVE format
    if ( data[8] != 'W' || data[9] != 'A' || data[10] != 'V' || data[11] != 'E' ) {
        return info;
    }
    
    // Parse fmt chunk (assuming it starts at offset 12)
    if ( data[12] != 'f' || data[13] != 'm' || data[14] != 't' || data[15] != ' ' ) {
        return info;
    }
    
    // Read format info (little-endian)
    info.channels = data[22] | ( data[23] << 8 );
    info.sampleRate = data[24] | ( data[25] << 8 ) | ( data[26] << 16 ) | ( data[27] << 24 );
    info.bitsPerSample = data[34] | ( data[35] << 8 );
    
    // Find data chunk
    size_t offset = 36;
    while ( offset + 8 < size ) {
        if ( data[offset] == 'd' && data[offset+1] == 'a' && data[offset+2] == 't' && data[offset+3] == 'a' ) {
            uint32_t dataSize = data[offset+4] | ( data[offset+5] << 8 ) | ( data[offset+6] << 16 ) | ( data[offset+7] << 24 );
            info.pcmData = data + offset + 8;
            info.pcmSize = std::min( static_cast<size_t>(dataSize), size - offset - 8 );
            info.valid = true;
            break;
        }
        offset++;
    }
    
    return info;
}

void LibretroAudio::mixAudio( int16_t* buffer, size_t frames )
{
    // Mix sound effects
    // Game audio format: 8-bit unsigned mono @ 22050 Hz
    // Output format: 16-bit signed stereo @ 44100 Hz
    
    for ( int ch = 0; ch < MAX_SOUND_CHANNELS; ++ch ) {
        SoundChannel& channel = _soundChannels[ch];
        if ( !channel.active || channel.data == nullptr ) {
            continue;
        }

        // Parse WAV header to get actual PCM data
        WavInfo wav = parseWavHeader( channel.data, channel.size );
        if ( !wav.valid || wav.pcmData == nullptr ) {
            // Not a valid WAV, skip
            channel.active = false;
            continue;
        }
        
        const float volumeScale = channel.volume / 100.0f * _soundVolume / 100.0f;
        
        // Calculate stereo panning based on angle
        const float panRad = channel.panAngle * 3.14159f / 180.0f;
        const float leftGain = std::cos( panRad / 2.0f + 3.14159f / 4.0f );
        const float rightGain = std::sin( panRad / 2.0f + 3.14159f / 4.0f );
        
        // Distance attenuation
        const float distAtten = 1.0f - ( channel.distance / 255.0f );
        
        // Calculate resampling ratio: how many source samples per output sample
        // If source is 22050 Hz and output is 44100 Hz, ratio = 0.5 (we read 0.5 source samples per output sample)
        // This means we upsample by 2x (duplicate/interpolate)
        const double resampleRatio = static_cast<double>(wav.sampleRate) / static_cast<double>(SAMPLE_RATE);
        
        // Use a floating-point position for smooth resampling
        double srcPosition = static_cast<double>(channel.position);
        
        // Process each output frame
        for ( size_t i = 0; i < frames; ++i ) {
            const size_t srcPos = static_cast<size_t>(srcPosition);
            
            if ( srcPos >= wav.pcmSize ) {
                // End of sound
                if ( channel.loop ) {
                    channel.position = 0;
                    srcPosition = 0.0;
                }
                else {
                    channel.active = false;
                }
                break;
            }
            
            int32_t sample = 0;
            
            if ( wav.bitsPerSample == 8 ) {
                // 8-bit unsigned: convert to 16-bit signed
                // 8-bit range: 0-255, center at 128
                // 16-bit range: -32768 to 32767
                const uint8_t rawSample = wav.pcmData[srcPos];
                sample = ( static_cast<int32_t>(rawSample) - 128 ) * 256;
            }
            else if ( wav.bitsPerSample == 16 ) {
                // 16-bit signed
                const int16_t* src16 = reinterpret_cast<const int16_t*>(wav.pcmData);
                sample = src16[srcPos];
            }
            
            // Apply volume and attenuation
            const int32_t scaledSample = static_cast<int32_t>( sample * volumeScale * distAtten );
            
            // Mix to stereo output with panning
            const size_t outIdx = i * 2;
            buffer[outIdx] = static_cast<int16_t>( std::clamp( 
                buffer[outIdx] + static_cast<int32_t>( scaledSample * leftGain ), -32768, 32767 ) );
            buffer[outIdx + 1] = static_cast<int16_t>( std::clamp( 
                buffer[outIdx + 1] + static_cast<int32_t>( scaledSample * rightGain ), -32768, 32767 ) );
            
            // Advance source position by resample ratio
            srcPosition += resampleRatio;
        }
        
        // Store the integer part for next call
        channel.position = static_cast<size_t>(srcPosition);
    }

    // Mix music
    if ( _music.playing ) {
        // Prefer decoded PCM buffer if available (External OGG)
        if ( !_music.pcm.empty() ) {
            const float volumeScale = ( _music.volume / 100.0f ) * ( _musicVolume / 100.0f );
            const double resampleRatio = static_cast<double>( _music.sampleRate ) / static_cast<double>( SAMPLE_RATE );
            double srcPosition = static_cast<double>( _music.position );

            const size_t totalFrames = _music.pcm.size() / static_cast<size_t>( _music.channels );

            for ( size_t i = 0; i < frames; ++i ) {
                const size_t srcFrame = static_cast<size_t>( srcPosition );
                if ( srcFrame >= totalFrames ) {
                    if ( _music.loop ) {
                        _music.position = 0;
                        srcPosition = 0.0;
                    }
                    else {
                        _music.playing = false;
                    }
                    break;
                }

                int32_t left = 0;
                int32_t right = 0;

                if ( _music.channels == 1 ) {
                    const int16_t s = _music.pcm[srcFrame];
                    left = s;
                    right = s;
                }
                else {
                    const size_t base = srcFrame * 2;
                    left = _music.pcm[base + 0];
                    right = _music.pcm[base + 1];
                }

                left = static_cast<int32_t>( left * volumeScale );
                right = static_cast<int32_t>( right * volumeScale );

                const size_t outIdx = i * 2;
                buffer[outIdx] = static_cast<int16_t>( std::clamp( buffer[outIdx] + left, -32768, 32767 ) );
                buffer[outIdx + 1] = static_cast<int16_t>( std::clamp( buffer[outIdx + 1] + right, -32768, 32767 ) );

                srcPosition += resampleRatio;
            }

            _music.position = static_cast<size_t>( srcPosition );
        }
        else if ( !_music.data.empty() ) {
            // MIDI bytes or other unsupported formats: keep playing flag but output nothing.
        }
    }
}

} // namespace libretro
} // namespace fheroes2

// ============================================================================
// GLOBAL namespace Audio/Mixer/Music functions for compatibility with game code
// These MUST be at global scope to override engine/audio.cpp functions
// ============================================================================

namespace Audio
{
    void Init()
    {
        fheroes2::libretro::LibretroAudio::instance().init();
    }

    void Quit()
    {
        fheroes2::libretro::LibretroAudio::instance().quit();
    }

    void Mute()
    {
        fheroes2::libretro::LibretroAudio::instance().mute();
    }

    void Unmute()
    {
        fheroes2::libretro::LibretroAudio::instance().unmute();
    }

    bool isValid()
    {
        return fheroes2::libretro::LibretroAudio::instance().isValid();
    }
}

namespace Mixer
{
    void SetChannels( const int num )
    {
        (void)num; // LibretroAudio has fixed channel count
    }

    int getChannelCount()
    {
        return fheroes2::libretro::LibretroAudio::MAX_SOUND_CHANNELS;
    }

    int Play( const uint8_t * ptr, const uint32_t size, const bool loop, const std::optional<std::pair<int16_t, uint8_t>> position )
    {
        int channelId = fheroes2::libretro::LibretroAudio::instance().playSound( ptr, size, loop );
        if ( channelId >= 0 && position ) {
            fheroes2::libretro::LibretroAudio::instance().setSoundPosition( channelId, position->first, position->second );
        }
        return channelId;
    }

    void setVolume( const int volumePercentage )
    {
        fheroes2::libretro::LibretroAudio::instance().setSoundVolume( volumePercentage );
    }

    void setPosition( const int channelId, const int16_t angle, const uint8_t distance )
    {
        fheroes2::libretro::LibretroAudio::instance().setSoundPosition( channelId, angle, distance );
    }

    void Stop( const int channelId )
    {
        if ( channelId < 0 ) {
            fheroes2::libretro::LibretroAudio::instance().stopAllSounds();
        }
        else {
            fheroes2::libretro::LibretroAudio::instance().stopSound( channelId );
        }
    }

    bool isPlaying( const int channelId )
    {
        return fheroes2::libretro::LibretroAudio::instance().isSoundPlaying( channelId );
    }
}

// Music database for storing loaded tracks
static std::map<uint64_t, std::vector<uint8_t>> g_musicDatabase;

namespace Music
{
    bool Play( const uint64_t musicUID, const PlaybackMode playbackMode )
    {
        auto it = g_musicDatabase.find( musicUID );
        if ( it == g_musicDatabase.end() ) {
            return false;
        }
        
        bool loop = ( playbackMode == PlaybackMode::RESUME_AND_PLAY_INFINITE || 
                      playbackMode == PlaybackMode::REWIND_AND_PLAY_INFINITE );
        fheroes2::libretro::LibretroAudio::instance().playMusic( it->second.data(), it->second.size(), loop );
        return true;
    }

    void Play( const uint64_t musicUID, const std::vector<uint8_t> & v, const PlaybackMode playbackMode )
    {
        // Store in database
        g_musicDatabase[musicUID] = v;
        
        bool loop = ( playbackMode == PlaybackMode::RESUME_AND_PLAY_INFINITE || 
                      playbackMode == PlaybackMode::REWIND_AND_PLAY_INFINITE );
        fheroes2::libretro::LibretroAudio::instance().playMusic( v.data(), v.size(), loop );
    }

    void Play( const uint64_t musicUID, const std::string & file, const PlaybackMode playbackMode )
    {
        bool loop = ( playbackMode == PlaybackMode::RESUME_AND_PLAY_INFINITE || 
                      playbackMode == PlaybackMode::REWIND_AND_PLAY_INFINITE );

        // Currently we only implement External OGG via stb_vorbis.
        // Read file into memory using standard C++ IO.
        std::vector<uint8_t> fileData;
        {
            std::ifstream in( file, std::ios::binary );
            if ( !in ) {
                return;
            }
            in.seekg( 0, std::ios::end );
            const std::streamoff size = in.tellg();
            in.seekg( 0, std::ios::beg );
            if ( size <= 0 ) {
                return;
            }
            fileData.resize( static_cast<size_t>( size ) );
            in.read( reinterpret_cast<char*>( fileData.data() ), size );
        }

        int channels = 0;
        int sampleRate = 0;
        short* output = nullptr;
        const int frames = stb_vorbis_decode_memory( fileData.data(), static_cast<int>( fileData.size() ), &channels, &sampleRate, &output );
        if ( frames <= 0 || output == nullptr ) {
            return;
        }

        // Transfer ownership into LibretroAudio and free stb allocation.
        fheroes2::libretro::LibretroAudio::instance().playMusicPCM( reinterpret_cast<const int16_t*>( output ),
                                                                    static_cast<size_t>( frames ), sampleRate, channels, loop );
        free( output );

        // Cache raw file bytes as well (optional) so the UID is considered "loaded".
        g_musicDatabase[musicUID] = std::move( fileData );
    }

    void setVolume( const int volumePercentage )
    {
        fheroes2::libretro::LibretroAudio::instance().setMusicVolume( volumePercentage );
    }

    void Stop()
    {
        fheroes2::libretro::LibretroAudio::instance().stopMusic();
    }

    bool isPlaying()
    {
        return fheroes2::libretro::LibretroAudio::instance().isMusicPlaying();
    }
    
    void SetFadeInMs( const int /* fadeInMs */ )
    {
        // Not implemented for libretro
    }
    
    void setMidiSoundFonts( const ListFiles & /* files */ )
    {
        // Not implemented for libretro
    }
    
    void setMidiTimidityCfg( const std::string & /* path */ )
    {
        // Not implemented for libretro
    }
    
    std::vector<uint8_t> Xmi2Mid( const std::vector<uint8_t> & buf )
    {
        // Just return the buffer as-is for now
        return buf;
    }
}

#endif // TARGET_LIBRETRO
