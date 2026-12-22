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
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <deadbeef/common.h>
#include "conf.h"
#include "logger.h"

// conf_save writes into dbconfdir and dbstatedir: both point to a temporary folder of the test while it runs
class ConfSaveTests : public ::testing::Test {
protected:
    char _folder[PATH_MAX];
    char _savedConfDir[PATH_MAX];
    char _savedStateDir[PATH_MAX];
    char _config[PATH_MAX];

    void SetUp() override {
        snprintf (_folder, sizeof (_folder), "/tmp/ddb_conf_test_XXXXXX");
        ASSERT_NE (mkdtemp (_folder), nullptr);
        memcpy (_savedConfDir, dbconfdir, sizeof (_savedConfDir));
        memcpy (_savedStateDir, dbstatedir, sizeof (_savedStateDir));
        snprintf (dbconfdir, sizeof (dbconfdir), "%s", _folder);
        snprintf (dbstatedir, sizeof (dbstatedir), "%s", _folder);
        snprintf (_config, sizeof (_config), "%s/config", _folder);
        // conf_save logs a failure: an earlier test may have freed the logger
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (1);
    }

    void TearDown() override {
        conf_free ();
        conf_init ();
        conf_enable_saving (0);
        ddb_logger_free ();
        memcpy (dbconfdir, _savedConfDir, sizeof (dbconfdir));
        memcpy (dbstatedir, _savedStateDir, sizeof (dbstatedir));

        // only the files this test makes
        const char *names[] = { "config", "config.tmp", "secrets", "secrets.tmp" };
        for (size_t i = 0; i < sizeof (names) / sizeof (names[0]); i++) {
            char path[PATH_MAX];
            snprintf (path, sizeof (path), "%s/%s", _folder, names[i]);
            unlink (path);
        }
        rmdir (_config);
        rmdir (_folder);
    }

    bool configContains (const char *text) {
        FILE *fp = fopen (_config, "rb");
        if (!fp) {
            return false;
        }
        char buffer[1000];
        size_t n = fread (buffer, 1, sizeof (buffer) - 1, fp);
        fclose (fp);
        buffer[n] = 0;
        return strstr (buffer, text) != NULL;
    }
};

TEST_F(ConfSaveTests, save_writesChangedValues_configHasThem) {
    conf_set_str ("test.key", "value");
    EXPECT_EQ (conf_save (), 0);
    EXPECT_TRUE (configContains ("test.key value"));
}

// When the written temporary file cannot replace the config, the save fails, and the values stay changed: the next
// save writes them
TEST_F(ConfSaveTests, save_renameFails_returnsErrorAndRetriesNextTime) {
    ASSERT_EQ (mkdir (_config, 0700), 0); // a folder where the config goes: the rename onto it fails
    conf_set_str ("test.key", "value");
    EXPECT_EQ (conf_save (), -1);

    ASSERT_EQ (rmdir (_config), 0);
    EXPECT_EQ (conf_save (), 0);
    EXPECT_TRUE (configContains ("test.key value"));
}
