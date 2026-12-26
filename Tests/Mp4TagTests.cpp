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

#include "conf.h"
#include "logger.h"
#include "playlist.h"
#include "plmeta.h"
#include <deadbeef/common.h>
#include <gtest/gtest.h>
#include <string>
extern "C" {
#include "mp4tagutil.h"
}

class Mp4TagTests : public ::testing::Test {
protected:
    void SetUp () override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
    }

    void TearDown () override {
        pl_item_unref (it);
        conf_free ();
        ddb_logger_free ();
    }

    int readTags (const char *name) {
        std::string path = std::string (dbplugindir) + "/TestData/" + name;
        it = pl_item_alloc_init (path.c_str (), "aac");
        pl_add_meta (it, "title", "Title");
        return mp4_read_metadata ((DB_playItem_t *)it);
    }

    playItem_t *it = nullptr;
};

TEST_F (Mp4TagTests, readTags_notAnMp4File_failsAndKeepsTags) {
    EXPECT_EQ (readTags ("chirp-1sec.mp3"), -1);
    EXPECT_STREQ (pl_find_meta (it, "title"), "Title");
}

TEST_F (Mp4TagTests, readTags_mp4File_replacesTags) {
    EXPECT_EQ (readTags ("opus.mp4"), 0);
    EXPECT_EQ (pl_find_meta (it, "title"), nullptr);
}
