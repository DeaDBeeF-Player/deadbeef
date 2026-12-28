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

#include <gtest/gtest.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

extern "C" {
#include "../plugins/artwork/cachepath.h"
}

// The folders of the cover cache, in a temporary folder
class ArtworkCachePathTests: public ::testing::Test {
protected:
    char _folder[100];

    void SetUp () override {
        snprintf (_folder, sizeof (_folder), "/tmp/ddb_artwork_test_XXXXXX");
        ASSERT_NE (mkdtemp (_folder), nullptr);
    }

    void TearDown () override {
        rmdir (path ("cache/covers2").c_str ());
        rmdir (path ("cache").c_str ());
        unlink (path ("file").c_str ());
        rmdir (_folder);
    }

    std::string path (const std::string &name) {
        return std::string (_folder) + "/" + name;
    }

    bool isFolder (const std::string &name) {
        struct stat st;
        return stat (path (name).c_str (), &st) == 0 && S_ISDIR (st.st_mode);
    }
};

static std::string
folderPath (const char *path) {
    char *folder = make_folder_path (path);
    std::string res = folder;
    free (folder);
    return res;
}

TEST_F (ArtworkCachePathTests, test_makeFolderPath_file_folder) {
    EXPECT_EQ (folderPath ("/music/album A/01.mp3"), "/music/album A");
    EXPECT_EQ (folderPath ("music/01.mp3"), "music");
    EXPECT_EQ (folderPath ("/music//01.mp3"), "/music");
}

TEST_F (ArtworkCachePathTests, test_makeFolderPath_noFolder_currentFolder) {
    EXPECT_EQ (folderPath ("01.mp3"), ".");
    EXPECT_EQ (folderPath (""), ".");
}

TEST_F (ArtworkCachePathTests, test_makeFolderPath_root_root) {
    EXPECT_EQ (folderPath ("/01.mp3"), "/");
    EXPECT_EQ (folderPath ("//01.mp3"), "/");
    EXPECT_EQ (folderPath ("/"), "/");
}

// The container of a track in it, "zip:///music/a.zip:01.mp3", is given without the scheme and the track
TEST_F (ArtworkCachePathTests, test_makeFolderPath_container_folderOfContainer) {
    EXPECT_EQ (folderPath ("/music/a.zip"), "/music");
    EXPECT_EQ (folderPath ("a.zip"), ".");
}

TEST_F (ArtworkCachePathTests, test_ensureDir_missingFolders_created) {
    EXPECT_EQ (ensure_dir (path ("cache/covers2/a.jpg").c_str ()), 1);
    EXPECT_TRUE (isFolder ("cache/covers2"));
    EXPECT_FALSE (isFolder ("cache/covers2/a.jpg"));
}

TEST_F (ArtworkCachePathTests, test_ensureDir_existingFolder_success) {
    ASSERT_EQ (mkdir (path ("cache").c_str (), 0755), 0);
    EXPECT_EQ (ensure_dir (path ("cache/a.jpg").c_str ()), 1);
}

// Several covers are loaded at the same time, so another thread can create the folder after this one has seen that it's
// missing. The path makes the same happen in one thread: "cache/.." is missing until "cache" was created, and then it exists
// before anybody has created it.
TEST_F (ArtworkCachePathTests, test_ensureDir_folderAppearsMeanwhile_success) {
    EXPECT_EQ (ensure_dir (path ("cache/../cache/covers2/a.jpg").c_str ()), 1);
    EXPECT_TRUE (isFolder ("cache/covers2"));
}

TEST_F (ArtworkCachePathTests, test_ensureDir_fileInTheWay_failure) {
    FILE *fp = fopen (path ("file").c_str (), "wb");
    ASSERT_NE (fp, nullptr);
    fclose (fp);
    EXPECT_EQ (ensure_dir (path ("file/covers2/a.jpg").c_str ()), 0);
    EXPECT_EQ (ensure_dir (path ("file/a.jpg").c_str ()), 0);
}
