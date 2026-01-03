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

#include "fheroes2_vfs.h"
#include "libretro.h"

#include <cstdio>
#include <cstring>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <sys/stat.h>
// Undefine Windows macros that conflict with VFS member names
#ifdef stat
#undef stat
#endif
#ifdef mkdir
#undef mkdir
#endif
#else
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#endif

namespace fheroes2
{
namespace vfs
{

// Global VFS interface pointer
static const retro_vfs_interface * g_vfsInterface = nullptr;

void initVFS( const retro_vfs_interface * vfsInterface )
{
    g_vfsInterface = vfsInterface;
}

bool isVFSAvailable()
{
    return g_vfsInterface != nullptr;
}

// Convert fopen mode string to VFS flags
static unsigned modeToVFSFlags( const char * mode )
{
    if ( !mode || !mode[0] )
        return 0;

    unsigned flags = 0;

    // Parse mode string
    bool read = false;
    bool write = false;
    bool append = false;
    bool update = false;

    for ( const char * p = mode; *p; ++p ) {
        switch ( *p ) {
        case 'r':
            read = true;
            break;
        case 'w':
            write = true;
            break;
        case 'a':
            write = true;
            append = true;
            break;
        case '+':
            update = true;
            break;
        case 'b':
        case 't':
            // Binary/text mode flags - ignored by VFS
            break;
        default:
            break;
        }
    }

    if ( update ) {
        flags = RETRO_VFS_FILE_ACCESS_READ | RETRO_VFS_FILE_ACCESS_WRITE;
        if ( !write && !append ) {
            // r+ mode - don't truncate existing file
            flags |= RETRO_VFS_FILE_ACCESS_UPDATE_EXISTING;
        }
    }
    else if ( write || append ) {
        flags = RETRO_VFS_FILE_ACCESS_WRITE;
        if ( append ) {
            // Append mode - preserve existing content
            flags |= RETRO_VFS_FILE_ACCESS_UPDATE_EXISTING;
        }
    }
    else if ( read ) {
        flags = RETRO_VFS_FILE_ACCESS_READ;
    }

    return flags;
}

// File implementation
File::File()
    : _handle( nullptr )
    , _usingVFS( false )
{
}

File::~File()
{
    // Only close if we have a valid handle and it's safe to do so
    // Don't call close() during static destruction when g_vfsInterface might be gone
    if ( _handle && _usingVFS && g_vfsInterface && g_vfsInterface->close ) {
        g_vfsInterface->close( static_cast<retro_vfs_file_handle *>( _handle ) );
        _handle = nullptr;
    }
    else if ( _handle && !_usingVFS ) {
        std::fclose( static_cast<FILE *>( _handle ) );
        _handle = nullptr;
    }
}

File::File( File && other ) noexcept
    : _handle( other._handle )
    , _usingVFS( other._usingVFS )
    , _path( std::move( other._path ) )
{
    other._handle = nullptr;
    other._usingVFS = false;
}

File & File::operator=( File && other ) noexcept
{
    if ( this != &other ) {
        close();
        _handle = other._handle;
        _usingVFS = other._usingVFS;
        _path = std::move( other._path );
        other._handle = nullptr;
        other._usingVFS = false;
    }
    return *this;
}

bool File::open( const char * path, const char * mode )
{
    close();

    if ( !path || !mode )
        return false;

    _path = path;

    if ( g_vfsInterface && g_vfsInterface->open ) {
        const unsigned flags = modeToVFSFlags( mode );
        if ( flags == 0 )
            return false;

        _handle = g_vfsInterface->open( path, flags, RETRO_VFS_FILE_ACCESS_HINT_NONE );
        if ( _handle ) {
            _usingVFS = true;
            return true;
        }

        // VFS open failed, fall through to stdio
    }

    // Fallback to stdio
    _handle = std::fopen( path, mode );
    _usingVFS = false;
    return _handle != nullptr;
}

void File::close()
{
    if ( !_handle )
        return;

    if ( _usingVFS ) {
        if ( g_vfsInterface && g_vfsInterface->close ) {
            g_vfsInterface->close( static_cast<retro_vfs_file_handle *>( _handle ) );
        }
        // If VFS interface is gone, we can't close properly - just leak the handle
        // This can happen during shutdown when VFS is cleaned up before files
    }
    else {
        std::fclose( static_cast<FILE *>( _handle ) );
    }

    _handle = nullptr;
    _usingVFS = false;
    _path.clear();
}

bool File::isOpen() const
{
    return _handle != nullptr;
}

size_t File::read( void * buffer, size_t size, size_t count )
{
    if ( !_handle || !buffer || size == 0 || count == 0 ) {
        return 0;
    }

    if ( _usingVFS ) {
        if ( g_vfsInterface && g_vfsInterface->read ) {
            const uint64_t toRead = static_cast<uint64_t>( size ) * count;
            const int64_t bytesRead = g_vfsInterface->read( static_cast<retro_vfs_file_handle *>( _handle ), buffer, toRead );
            
            if ( bytesRead < 0 ) {
                return 0;
            }
            
            return static_cast<size_t>( bytesRead ) / size;
        }

        return 0;
    }

    return std::fread( buffer, size, count, static_cast<FILE *>( _handle ) );
}

size_t File::write( const void * buffer, size_t size, size_t count )
{
    if ( !_handle || !buffer || size == 0 || count == 0 )
        return 0;

    if ( _usingVFS ) {
        if ( g_vfsInterface && g_vfsInterface->write ) {
            const uint64_t toWrite = static_cast<uint64_t>( size ) * count;
            const int64_t bytesWritten = g_vfsInterface->write( static_cast<retro_vfs_file_handle *>( _handle ), buffer, toWrite );
            if ( bytesWritten < 0 )
                return 0;
            return static_cast<size_t>( bytesWritten ) / size;
        }

        return 0;
    }

    return std::fwrite( buffer, size, count, static_cast<FILE *>( _handle ) );
}

int File::seek( int64_t offset, int whence )
{
    if ( !_handle )
        return -1;

    if ( _usingVFS ) {
        if ( !( g_vfsInterface && g_vfsInterface->seek ) ) {
            return -1;
        }

        int vfsWhence = RETRO_VFS_SEEK_POSITION_START;
        if ( whence == SEEK_CUR )
            vfsWhence = RETRO_VFS_SEEK_POSITION_CURRENT;
        else if ( whence == SEEK_END )
            vfsWhence = RETRO_VFS_SEEK_POSITION_END;

        const int64_t result = g_vfsInterface->seek( static_cast<retro_vfs_file_handle *>( _handle ), offset, vfsWhence );
        return ( result < 0 ) ? -1 : 0;
    }

#ifdef _WIN32
    return _fseeki64( static_cast<FILE *>( _handle ), offset, whence );
#else
    return fseeko( static_cast<FILE *>( _handle ), offset, whence );
#endif
}

int64_t File::tell() const
{
    if ( !_handle )
        return -1;

    if ( _usingVFS ) {
        if ( g_vfsInterface && g_vfsInterface->tell ) {
            return g_vfsInterface->tell( static_cast<retro_vfs_file_handle *>( _handle ) );
        }

        return -1;
    }

#ifdef _WIN32
    return _ftelli64( static_cast<FILE *>( _handle ) );
#else
    return ftello( static_cast<FILE *>( _handle ) );
#endif
}

int64_t File::size() const
{
    if ( !_handle )
        return -1;

    if ( _usingVFS ) {
        if ( g_vfsInterface && g_vfsInterface->size ) {
            return g_vfsInterface->size( static_cast<retro_vfs_file_handle *>( _handle ) );
        }

        return -1;
    }

    // Fallback: save position, seek to end, get position, restore position
    const int64_t currentPos = tell();
    if ( currentPos < 0 )
        return -1;

    File * mutableThis = const_cast<File *>( this );
    if ( mutableThis->seek( 0, SEEK_END ) != 0 )
        return -1;

    const int64_t fileSize = tell();
    mutableThis->seek( currentPos, SEEK_SET );
    return fileSize;
}

int File::flush()
{
    if ( !_handle )
        return -1;

    if ( _usingVFS ) {
        if ( g_vfsInterface && g_vfsInterface->flush ) {
            return g_vfsInterface->flush( static_cast<retro_vfs_file_handle *>( _handle ) );
        }

        return -1;
    }

    return std::fflush( static_cast<FILE *>( _handle ) );
}

const char * File::getPath() const
{
    if ( !_handle )
        return nullptr;

    if ( _usingVFS ) {
        if ( g_vfsInterface && g_vfsInterface->get_path ) {
            return g_vfsInterface->get_path( static_cast<retro_vfs_file_handle *>( _handle ) );
        }

        return _path.empty() ? nullptr : _path.c_str();
    }

    return _path.empty() ? nullptr : _path.c_str();
}

// Directory implementation
Directory::Directory()
    : _handle( nullptr )
    , _usingVFS( false )
#ifndef TARGET_LIBRETRO
    , _dirent( nullptr )
#endif
{
}

Directory::~Directory()
{
    // Safe cleanup - check VFS interface is still valid
    if ( _handle && _usingVFS && g_vfsInterface && g_vfsInterface->closedir ) {
        g_vfsInterface->closedir( static_cast<retro_vfs_dir_handle *>( _handle ) );
        _handle = nullptr;
    }
#ifndef _WIN32
    else if ( _handle && !_usingVFS ) {
        ::closedir( static_cast<DIR *>( _handle ) );
        _handle = nullptr;
    }
#endif
}

bool Directory::open( const char * path, bool includeHidden )
{
    close();

    if ( !path )
        return false;

    if ( g_vfsInterface && g_vfsInterface->opendir ) {
        _handle = g_vfsInterface->opendir( path, includeHidden );
        if ( _handle ) {
            _usingVFS = true;
            return true;
        }
    }

#ifndef _WIN32
    // Fallback to POSIX opendir
    _handle = ::opendir( path );
    _usingVFS = false;
    return _handle != nullptr;
#else
    // Windows doesn't have opendir in standard library
    return false;
#endif
}

void Directory::close()
{
    if ( !_handle )
        return;

    if ( _usingVFS ) {
        if ( g_vfsInterface && g_vfsInterface->closedir ) {
            g_vfsInterface->closedir( static_cast<retro_vfs_dir_handle *>( _handle ) );
        }
        // If VFS interface is gone, we can't close properly
    }
#ifndef _WIN32
    else {
        ::closedir( static_cast<DIR *>( _handle ) );
    }
#endif

    _handle = nullptr;
    _usingVFS = false;
    _currentName.clear();
}

bool Directory::isOpen() const
{
    return _handle != nullptr;
}

bool Directory::readNext()
{
    if ( !_handle )
        return false;

    if ( _usingVFS ) {
        if ( !( g_vfsInterface && g_vfsInterface->readdir ) ) {
            return false;
        }

        if ( !g_vfsInterface->readdir( static_cast<retro_vfs_dir_handle *>( _handle ) ) )
            return false;

        if ( g_vfsInterface->dirent_get_name ) {
            const char * name = g_vfsInterface->dirent_get_name( static_cast<retro_vfs_dir_handle *>( _handle ) );
            _currentName = name ? name : "";
        }
        return true;
    }

#ifndef _WIN32
    struct dirent * entry = ::readdir( static_cast<DIR *>( _handle ) );
    if ( !entry )
        return false;

    _currentName = entry->d_name;
    _dirent = entry;
    return true;
#else
    return false;
#endif
}

const char * Directory::getCurrentName() const
{
    return _currentName.empty() ? nullptr : _currentName.c_str();
}

bool Directory::isCurrentDir() const
{
    if ( !_handle )
        return false;

    if ( _usingVFS ) {
        if ( g_vfsInterface && g_vfsInterface->dirent_is_dir ) {
            return g_vfsInterface->dirent_is_dir( static_cast<retro_vfs_dir_handle *>( _handle ) );
        }

        return false;
    }

#ifndef _WIN32
    if ( _dirent ) {
        struct dirent * entry = static_cast<struct dirent *>( _dirent );
#ifdef _DIRENT_HAVE_D_TYPE
        if ( entry->d_type != DT_UNKNOWN )
            return entry->d_type == DT_DIR;
#endif
    }
#endif

    return false;
}

// File/directory operations
bool fileExists( const char * path )
{
    if ( !path )
        return false;

    if ( g_vfsInterface && g_vfsInterface->stat ) {
        int32_t size = 0;
        const int result = g_vfsInterface->stat( path, &size );
        return ( result & RETRO_VFS_STAT_IS_VALID ) && !( result & RETRO_VFS_STAT_IS_DIRECTORY );
    }

#ifdef _WIN32
    struct _stat st;
    if ( _stat( path, &st ) != 0 )
        return false;
    return ( st.st_mode & _S_IFREG ) != 0;
#else
    struct stat st;
    if ( ::stat( path, &st ) != 0 )
        return false;
    return S_ISREG( st.st_mode );
#endif
}

bool directoryExists( const char * path )
{
    if ( !path )
        return false;

    if ( g_vfsInterface && g_vfsInterface->stat ) {
        int32_t size = 0;
        const int result = g_vfsInterface->stat( path, &size );
        return ( result & RETRO_VFS_STAT_IS_VALID ) && ( result & RETRO_VFS_STAT_IS_DIRECTORY );
    }

#ifdef _WIN32
    struct _stat st;
    if ( _stat( path, &st ) != 0 )
        return false;
    return ( st.st_mode & _S_IFDIR ) != 0;
#else
    struct stat st;
    if ( ::stat( path, &st ) != 0 )
        return false;
    return S_ISDIR( st.st_mode );
#endif
}

int64_t getFileSize( const char * path )
{
    if ( !path )
        return -1;

    if ( g_vfsInterface && g_vfsInterface->stat ) {
        int32_t size = 0;
        const int result = g_vfsInterface->stat( path, &size );
        if ( ( result & RETRO_VFS_STAT_IS_VALID ) && !( result & RETRO_VFS_STAT_IS_DIRECTORY ) ) {
            return size;
        }
        return -1;
    }

#ifdef _WIN32
    struct _stat st;
    if ( _stat( path, &st ) != 0 )
        return -1;
#else
    struct stat st;
    if ( ::stat( path, &st ) != 0 )
        return -1;
#endif

    return static_cast<int64_t>( st.st_size );
}

bool removeFile( const char * path )
{
    if ( !path )
        return false;

    if ( g_vfsInterface && g_vfsInterface->remove ) {
        return g_vfsInterface->remove( path ) == 0;
    }

    return std::remove( path ) == 0;
}

bool renameFile( const char * oldPath, const char * newPath )
{
    if ( !oldPath || !newPath )
        return false;

    if ( g_vfsInterface && g_vfsInterface->rename ) {
        return g_vfsInterface->rename( oldPath, newPath ) == 0;
    }

    return std::rename( oldPath, newPath ) == 0;
}

bool createDirectory( const char * path )
{
    if ( !path )
        return false;

    if ( g_vfsInterface && g_vfsInterface->mkdir ) {
        const int result = g_vfsInterface->mkdir( path );
        return result == 0 || result == -2; // 0 = created, -2 = already exists
    }

#ifdef _WIN32
    return _mkdir( path ) == 0 || errno == EEXIST;
#else
    return ::mkdir( path, 0755 ) == 0 || errno == EEXIST;
#endif
}

} // namespace vfs
} // namespace fheroes2

#endif // TARGET_LIBRETRO
