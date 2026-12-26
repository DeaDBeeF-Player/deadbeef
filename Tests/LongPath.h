/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2026 Oleksiy Yakovenko and other contributors

    This software is provided 'as-is', without any express or implied
    warranty.  In no event will the authors be held liable for any damages
    arising from the use of this software.

    Permission is granted to anyone to use this software for any purpose,
    including commercial applications, and to alter it and redistribute it
    freely, subject to the following restrictions:

    1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.

    2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

#ifndef LongPath_h
#define LongPath_h

#include <algorithm>
#include <fstream>
#include <gtest/gtest.h>
#include <iterator>
#include <limits.h>
#include <stdlib.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

/// A temporary folder of its own, with as many folders inside of each other as are needed to give a file in the last one
/// a path of the wanted length. The longest path which the system can open has PATH_MAX - 1 bytes.
class LongPath {
public:
    LongPath (const std::string &fileName, size_t length = PATH_MAX - 1) {
        char base[] = "/tmp/ddb_long_path_test_XXXXXX";
        char resolved[PATH_MAX];
        if (!mkdtemp (base) || !realpath (base, resolved)) { // on macOS, /tmp is a link to a longer path
            ADD_FAILURE () << "no temporary folder";
            return;
        }
        folder = resolved;
        _folders.push_back (folder);
        const size_t folderLength = length - 1 - fileName.size ();
        while (folder.size () < folderLength) {
            size_t left = folderLength - folder.size () - 1;
            size_t n = std::min<size_t> (left, 200);
            if (left - n == 1) {
                n--; // one byte isn't enough for the next folder
            }
            folder += "/" + std::string (n, 'd');
            if (mkdir (folder.c_str (), 0755)) {
                ADD_FAILURE () << "can't make a folder with a path of " << folder.size () << " bytes";
                return;
            }
            _folders.push_back (folder);
        }
        path = folder + "/" + fileName;
        EXPECT_EQ (path.size (), length);
    }

    ~LongPath () {
        if (!path.empty ()) {
            unlink (path.c_str ());
        }
        for (auto it = _folders.rbegin (); it != _folders.rend (); ++it) {
            EXPECT_EQ (rmdir (it->c_str ()), 0) << "unexpected files in " << *it;
        }
    }

    LongPath (const LongPath &) = delete;
    LongPath &operator= (const LongPath &) = delete;

    void write (const std::string &data) {
        std::ofstream f (path, std::ios::binary | std::ios::trunc);
        f << data;
        f.close ();
        EXPECT_TRUE (f.good ()) << "can't write to a file with a path of " << path.size () << " bytes";
    }

    /// The content of the file, or "no file"
    std::string read () const {
        std::ifstream f (path, std::ios::binary);
        if (!f) {
            return "no file";
        }
        return std::string ((std::istreambuf_iterator<char> (f)), std::istreambuf_iterator<char> ());
    }

    std::string folder;
    std::string path;

private:
    std::vector<std::string> _folders;
};

#endif /* LongPath_h */
