/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2020 - 2024                                             *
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

#include "agg_file.h"

#include <cctype>
#include <cstdint>
#include <iterator>
#include <string>

#ifdef TARGET_LIBRETRO
#include "libretro.h"
extern retro_log_printf_t log_cb;
#endif

namespace fheroes2
{
    bool AGGFile::open( const std::string & fileName )
    {
#ifdef TARGET_LIBRETRO
        if ( log_cb ) {
            log_cb( RETRO_LOG_INFO, "[AGGFile::open] Opening '%s'\n", fileName.c_str() );
        }
#endif
        if ( !_stream.open( fileName, "rb" ) ) {
#ifdef TARGET_LIBRETRO
            if ( log_cb ) {
                log_cb( RETRO_LOG_ERROR, "[AGGFile::open] Failed to open '%s'\n", fileName.c_str() );
            }
#endif
            return false;
        }

        const size_t size = _stream.size();
        const size_t count = _stream.getLE16();
#ifdef TARGET_LIBRETRO
        if ( log_cb ) {
            log_cb( RETRO_LOG_INFO, "[AGGFile::open] file='%s' size=%zu count=%zu\n", fileName.c_str(), size, count );
        }
#endif
        const size_t fileRecordSize = sizeof( uint32_t ) * 3;

        if ( count * ( fileRecordSize + _maxFilenameSize ) >= size ) {
            return false;
        }

        ROStreamBuf fileEntries = _stream.getStreamBuf( count * fileRecordSize );
#ifdef TARGET_LIBRETRO
        if ( log_cb ) {
            log_cb( RETRO_LOG_DEBUG, "[AGGFile::open] fileEntries buffer size=%zu\n", fileEntries.size() );
        }
#endif
        const size_t nameEntriesSize = _maxFilenameSize * count;
        _stream.seek( size - nameEntriesSize );
        ROStreamBuf nameEntries = _stream.getStreamBuf( nameEntriesSize );
#ifdef TARGET_LIBRETRO
        if ( log_cb ) {
            log_cb( RETRO_LOG_DEBUG, "[AGGFile::open] nameEntries buffer size=%zu (expected %zu)\n", nameEntries.size(), nameEntriesSize );
        }
#endif

        size_t hashMismatches = 0;
        for ( size_t i = 0; i < count; ++i ) {
            std::string name = nameEntries.getString( _maxFilenameSize );

            // Check 32-bit filename hash.
            const uint32_t storedHash = fileEntries.getLE32();
            const uint32_t calculatedHash = calculateAggFilenameHash( name );
            if ( storedHash != calculatedHash ) {
                // Hash check failed. AGG file is corrupted.
#ifdef TARGET_LIBRETRO
                if ( log_cb && hashMismatches < 10 ) {
                    log_cb( RETRO_LOG_ERROR, "[AGGFile::open] Hash mismatch at index %zu: name='%s' stored=0x%08X calc=0x%08X\n",
                            i, name.c_str(), storedHash, calculatedHash );
                }
#endif
                hashMismatches++;
                _files.clear();
                return false;
            }

            const uint32_t fileOffset = fileEntries.getLE32();
            const uint32_t fileSize = fileEntries.getLE32();
            _files.try_emplace( std::move( name ), std::make_pair( fileSize, fileOffset ) );
        }

#ifdef TARGET_LIBRETRO
        if ( log_cb ) {
            log_cb( RETRO_LOG_INFO, "[AGGFile::open] Loaded %zu file entries (expected %zu)\n", _files.size(), count );
            // Log first few entries to verify - use INFO to ensure visibility
            size_t logged = 0;
            for ( const auto& [fname, info] : _files ) {
                if ( logged++ < 10 ) {
                    log_cb( RETRO_LOG_INFO, "[AGGFile::open] Entry[%zu]: '%s' offset=%u size=%u\n",
                            logged-1, fname.c_str(), info.second, info.first );
                }
            }
        }
#endif

        if ( _files.size() != count ) {
            _files.clear();
            return false;
        }

        return !_stream.fail();
    }

    std::vector<uint8_t> AGGFile::read( const std::string & fileName )
    {
        auto it = _files.find( fileName );
        if ( it == _files.end() ) {
#ifdef TARGET_LIBRETRO
            if ( log_cb ) {
                log_cb( RETRO_LOG_WARN, "[AGGFile::read] File '%s' not found in AGG (have %zu entries)\n", fileName.c_str(), _files.size() );
                // Check if it's a case issue - look for similar names
                for ( const auto& [fname, info] : _files ) {
                    if ( fname.size() == fileName.size() ) {
                        bool similar = true;
                        for ( size_t i = 0; i < fname.size() && similar; ++i ) {
                            if ( std::toupper(fname[i]) != std::toupper(fileName[i]) ) similar = false;
                        }
                        if ( similar ) {
                            log_cb( RETRO_LOG_WARN, "[AGGFile::read] CASE MISMATCH: searched='%s' have='%s'\n", 
                                    fileName.c_str(), fname.c_str() );
                        }
                    }
                }
            }
#endif
            return {};
        }

        const auto [fileSize, fileOffset] = it->second;
#ifdef TARGET_LIBRETRO
        if ( log_cb && fileSize > 1000 ) {
            log_cb( RETRO_LOG_DEBUG, "[AGGFile::read] file='%s' offset=%u size=%u\n", fileName.c_str(), fileOffset, fileSize );
        }
#endif
        if ( fileSize > 0 ) {
            const size_t posBefore = _stream.tell();
            _stream.seek( fileOffset );
            const size_t posAfterSeek = _stream.tell();
            std::vector<uint8_t> data = _stream.getRaw( fileSize );
            const size_t posAfterRead = _stream.tell();
#ifdef TARGET_LIBRETRO
            if ( log_cb ) {
                // Log size mismatch as error
                if ( data.size() != fileSize ) {
                    log_cb( RETRO_LOG_ERROR, "[AGGFile::read] SIZE MISMATCH: file='%s' expected=%u got=%zu\n", 
                            fileName.c_str(), fileSize, data.size() );
                }
                // Log position and first bytes - USE INFO to avoid filtering
                static int readCount = 0;
                if ( readCount++ < 20 && data.size() > 0 ) {
                    log_cb( RETRO_LOG_INFO, "[AGGFile::read] SUCCESS #%d: '%s' offset=%u size=%u pos:%zu->%zu->%zu bytes=[%02X %02X %02X %02X]\n",
                            readCount, fileName.c_str(), fileOffset, fileSize, posBefore, posAfterSeek, posAfterRead,
                            data[0], data.size() > 1 ? data[1] : 0,
                            data.size() > 2 ? data[2] : 0, data.size() > 3 ? data[3] : 0 );
                }
            }
#endif
            return data;
        }

        return {};
    }

    uint32_t calculateAggFilenameHash( const std::string_view str )
    {
        uint32_t hash = 0;
        uint32_t sum = 0;

        for ( auto iter = str.rbegin(); iter != str.rend(); ++iter ) {
            const unsigned char c = static_cast<unsigned char>( std::toupper( static_cast<unsigned char>( *iter ) ) );

            hash = ( hash << 5 ) + ( hash >> 25 );

            sum += c;
            hash += sum + c;
        }

        return hash;
    }
}

IStreamBase & operator>>( IStreamBase & stream, fheroes2::ICNHeader & icn )
{
    icn.offsetX = static_cast<int16_t>( stream.getLE16() );
    icn.offsetY = static_cast<int16_t>( stream.getLE16() );
    icn.width = stream.getLE16();
    icn.height = stream.getLE16();
    icn.animationFrames = stream.get();
    icn.offsetData = stream.getLE32();

    return stream;
}
