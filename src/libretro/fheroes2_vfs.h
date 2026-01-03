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

#ifndef FHEROES2_VFS_H
#define FHEROES2_VFS_H

#ifdef TARGET_LIBRETRO

#include <cstdint>
#include <cstddef>
#include <string>

// Forward declarations
struct retro_vfs_interface;

namespace fheroes2
{
namespace vfs
{

// VFS file handle wrapper
class File
{
public:
    File();
    ~File();

    // Disable copy
    File( const File & ) = delete;
    File & operator=( const File & ) = delete;

    // Move support
    File( File && other ) noexcept;
    File & operator=( File && other ) noexcept;

    // Open/close
    bool open( const char * path, const char * mode );
    void close();
    bool isOpen() const;

    // Read/write
    size_t read( void * buffer, size_t size, size_t count );
    size_t write( const void * buffer, size_t size, size_t count );

    // Seek/tell
    int seek( int64_t offset, int whence );
    int64_t tell() const;
    int64_t size() const;

    // Flush
    int flush();

    // Get path
    const char * getPath() const;

private:
    void * _handle; // Either retro_vfs_file_handle* or FILE*
    bool _usingVFS;
    std::string _path;
};

// VFS directory handle wrapper
class Directory
{
public:
    Directory();
    ~Directory();

    // Disable copy
    Directory( const Directory & ) = delete;
    Directory & operator=( const Directory & ) = delete;

    // Open/close
    bool open( const char * path, bool includeHidden = false );
    void close();
    bool isOpen() const;

    // Read directory entries
    bool readNext();
    const char * getCurrentName() const;
    bool isCurrentDir() const;

private:
    void * _handle; // Either retro_vfs_dir_handle* or DIR*
    bool _usingVFS;
    std::string _currentName;
#ifndef TARGET_LIBRETRO
    void * _dirent; // struct dirent* for non-VFS
#endif
};

// File/directory operations
bool fileExists( const char * path );
bool directoryExists( const char * path );
int64_t getFileSize( const char * path );
bool removeFile( const char * path );
bool renameFile( const char * oldPath, const char * newPath );
bool createDirectory( const char * path );

// Initialize VFS with libretro interface (call from retro_set_environment)
void initVFS( const retro_vfs_interface * vfsInterface );

// Check if VFS is available
bool isVFSAvailable();

} // namespace vfs
} // namespace fheroes2

#endif // TARGET_LIBRETRO

#endif // FHEROES2_VFS_H
