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

#ifndef SaveFiles_h
#define SaveFiles_h

// (the headers of the player define macros "min" and "max", so they come last)
#include <algorithm>
#include <csignal>
#include <dirent.h>
#include <fstream>
#include <gtest/gtest.h>
#include <iterator>
#include <string>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include "conf.h"
#include "logger.h"
#include "messagepump.h"
#include <deadbeef/common.h>
#include <deadbeef/deadbeef.h>

extern DB_functions_t *deadbeef;

typedef std::vector<std::string> Strings;

/// For the tests of functions which save files. The temporary folder of a test has the folders "conf", which is the one of
/// the settings while the test runs, and "other", for the files of the links. The names of files are relative to it.
class SaveFilesTests : public ::testing::Test {
protected:
    void SetUp () override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
        messagepump_init ();
        _savedApi = deadbeef;
        memcpy (_savedConfDir, dbconfdir, sizeof (_savedConfDir));
        memcpy (_savedStateDir, dbstatedir, sizeof (_savedStateDir));
        ASSERT_NE (mkdtemp (_folder), nullptr);
        for (const char *name : {
                 "conf", "conf/playlists", "conf/presets", "conf/presets/dsp", "conf/presets/encoders", "other" }) {
            ASSERT_EQ (mkdir (path (name).c_str (), 0755), 0);
        }
        snprintf (dbconfdir, sizeof (dbconfdir), "%s", path ("conf").c_str ());
        snprintf (dbstatedir, sizeof (dbstatedir), "%s", path ("conf").c_str ());
    }

    void TearDown () override {
        deadbeef = _savedApi;
        memcpy (dbconfdir, _savedConfDir, sizeof (dbconfdir));
        memcpy (dbstatedir, _savedStateDir, sizeof (dbstatedir));
        removeFolder (_folder);
        conf_free ();
        ddb_logger_free ();
    }

    std::string path (const std::string &name) {
        return std::string (_folder) + "/" + name;
    }

    void write (const std::string &name, const std::string &data) {
        std::ofstream file (path (name), std::ios::binary | std::ios::trunc);
        file << data;
        file.close ();
        EXPECT_TRUE (file.good ()) << name;
    }

    std::string read (const std::string &name) {
        std::ifstream file (path (name), std::ios::binary);
        if (!file) {
            return "(no file)";
        }
        return std::string (std::istreambuf_iterator<char> (file), std::istreambuf_iterator<char> ());
    }

    void link (const std::string &target, const std::string &name) {
        ASSERT_EQ (symlink (target.c_str (), path (name).c_str ()), 0) << name;
    }

    /// The text of the link, or "(no link)"
    std::string linkTarget (const std::string &name) {
        char target[PATH_MAX];
        ssize_t length = readlink (path (name).c_str (), target, sizeof (target));
        return length < 0 ? "(no link)" : std::string (target, length);
    }

    int mode (const std::string &name) {
        struct stat st;
        return stat (path (name).c_str (), &st) ? -1 : (int)(st.st_mode & 0777);
    }

    static Strings filesIn (const std::string &folder) {
        Strings names;
        DIR *dir = opendir (folder.c_str ());
        while (struct dirent *entry = dir ? readdir (dir) : nullptr) {
            const std::string name = entry->d_name;
            if (name != "." && name != "..") {
                names.push_back (name);
            }
        }
        if (dir) {
            closedir (dir);
        }
        std::sort (names.begin (), names.end ());
        return names;
    }

    Strings files (const std::string &folder) {
        return filesIn (path (folder));
    }

    /// Links are removed, not followed
    static void removeFolder (const std::string &folder) {
        for (const std::string &name : filesIn (folder)) {
            const std::string file = folder + "/" + name;
            struct stat st;
            if (lstat (file.c_str (), &st) == 0 && S_ISDIR (st.st_mode)) {
                removeFolder (file);
            }
            else {
                unlink (file.c_str ());
            }
        }
        rmdir (folder.c_str ());
    }

    /// Calls the function while nothing can be written to files. What is still in a buffer fails when the file is closed.
    template <typename Function> static int onFullDisk (Function save) {
        struct rlimit oldLimit;
        getrlimit (RLIMIT_FSIZE, &oldLimit);
        struct rlimit limit = oldLimit;
        limit.rlim_cur = 0;
        auto oldHandler = signal (SIGXFSZ, SIG_IGN);
        setrlimit (RLIMIT_FSIZE, &limit);
        int res = save ();
        setrlimit (RLIMIT_FSIZE, &oldLimit);
        signal (SIGXFSZ, oldHandler);
        return res;
    }

    /// `name` is a file which `save` writes, in a folder with no other files. After a failure the old file is still there,
    /// and is the only one. When it's a link, it stays one, and its file is written.
    template <typename Function>
    void expectSafeSaving (const std::string &name, const std::string &expected, Function save) {
        const std::string folder = name.substr (0, name.rfind ('/'));
        const std::string fileName = name.substr (folder.size () + 1);

        write (name, "old");
        EXPECT_EQ (onFullDisk (save), -1);
        EXPECT_EQ (read (name), "old");
        EXPECT_EQ (files (folder), Strings ({ fileName }));

        EXPECT_EQ (save (), 0);
        EXPECT_EQ (read (name), expected);
        EXPECT_EQ (files (folder), Strings ({ fileName }));

        unlink (path (name).c_str ());
        write ("other/real", "old");
        link (path ("other/real"), name);
        EXPECT_EQ (onFullDisk (save), -1);
        EXPECT_EQ (read ("other/real"), "old");
        EXPECT_EQ (save (), 0);
        EXPECT_EQ (linkTarget (name), path ("other/real"));
        EXPECT_EQ (read ("other/real"), expected);
        EXPECT_EQ (files (folder), Strings ({ fileName }));
        EXPECT_EQ (files ("other"), Strings ({ "real" }));
    }

    char _folder[64] = "/tmp/ddb_save_test_XXXXXX";
    char _savedConfDir[PATH_MAX];
    char _savedStateDir[PATH_MAX];
    DB_functions_t *_savedApi;
};

#endif /* SaveFiles_h */
