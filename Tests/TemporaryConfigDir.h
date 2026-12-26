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

#ifndef TemporaryConfigDir_h
#define TemporaryConfigDir_h

#include <gtest/gtest.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <deadbeef/common.h>

/// While it exists, dbconfdir is an empty temporary folder, which no other test and no other run of the tests uses.
/// For the tests which start the streamer: it saves its DSP chain when it's freed. As a member of the test class it
/// exists from before SetUp until after TearDown.
class TemporaryConfigDir {
public:
    TemporaryConfigDir () {
        memcpy (_saved, dbconfdir, sizeof (_saved));
        snprintf (_folder, sizeof (_folder), "/tmp/ddb_config_test_XXXXXX");
        if (!mkdtemp (_folder)) {
            _folder[0] = 0;
            ADD_FAILURE () << "no temporary folder for the settings";
            return;
        }
        snprintf (dbconfdir, sizeof (dbconfdir), "%s", _folder);
    }

    ~TemporaryConfigDir () {
        memcpy (dbconfdir, _saved, sizeof (dbconfdir));
        if (!_folder[0]) {
            return;
        }
        // only the files which the streamer makes
        const char *names[] = { "dspconfig", "dspconfig.tmp" };
        for (const char *name : names) {
            char path[PATH_MAX];
            snprintf (path, sizeof (path), "%s/%s", _folder, name);
            unlink (path);
        }
        EXPECT_EQ (rmdir (_folder), 0) << "unexpected files in " << _folder;
    }

    TemporaryConfigDir (const TemporaryConfigDir &) = delete;
    TemporaryConfigDir &operator= (const TemporaryConfigDir &) = delete;

private:
    char _folder[64];
    char _saved[PATH_MAX];
};

#endif /* TemporaryConfigDir_h */
