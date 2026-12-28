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
#include <string>
#include <vector>
#include "../shared/failedfiles.h"

class FailedFilesTests : public ::testing::Test {
protected:
    void TearDown () override {
        ddb_failed_files_clear (&_files);
    }

    static std::vector<std::string> names (const ddb_failed_files_t &files) {
        return std::vector<std::string> (files.names, files.names + files.name_count);
    }

    ddb_failed_files_t _files = {};
};

TEST_F (FailedFilesTests, test_addConversion_someFail_countsAndNamesOnlyThese) {
    ddb_failed_files_add_conversion (&_files, "/music/1.flac", 0, 0);
    ddb_failed_files_add_conversion (&_files, "/music/a b/2.flac", -1, 0);
    ddb_failed_files_add_conversion (&_files, "/music/3.flac", 0, 0);
    ddb_failed_files_add_conversion (&_files, "4.flac", -1, 0);

    EXPECT_EQ (_files.count, 2u);
    EXPECT_EQ (names (_files), (std::vector<std::string>{ "2.flac", "4.flac" }));
}

TEST_F (FailedFilesTests, test_addConversion_cancelled_reportsOnlyEarlierFailures) {
    ddb_failed_files_add_conversion (&_files, "/music/1.flac", -1, 0);
    ddb_failed_files_add_conversion (&_files, "/music/2.flac", -1, 1);

    EXPECT_EQ (_files.count, 1u);
    EXPECT_EQ (names (_files), (std::vector<std::string>{ "1.flac" }));
}

TEST_F (FailedFilesTests, test_addConversion_veryManyFail_countsAllAndNamesTheFirst) {
    for (int i = 0; i < 100000; i++) {
        ddb_failed_files_add_conversion (&_files, ("/music/" + std::to_string (i)).c_str (), -1, 0);
    }

    EXPECT_EQ (_files.count, 100000u);
    EXPECT_EQ (names (_files), (std::vector<std::string>{ "0", "1", "2", "3", "4" }));
}

TEST_F (FailedFilesTests, test_addConversion_twoRuns_doNotMix) {
    ddb_failed_files_t other = {};
    ddb_failed_files_add_conversion (&_files, "/music/1.flac", -1, 0);
    ddb_failed_files_add_conversion (&other, "/music/2.flac", -1, 0);

    EXPECT_EQ (names (_files), (std::vector<std::string>{ "1.flac" }));
    EXPECT_EQ (names (other), (std::vector<std::string>{ "2.flac" }));
    ddb_failed_files_clear (&other);
}

TEST_F (FailedFilesTests, test_clear_isEmptyAndCanBeUsedAgain) {
    ddb_failed_files_add (&_files, "/music/1.flac");
    ddb_failed_files_clear (&_files);
    EXPECT_EQ (_files.count, 0u);
    EXPECT_EQ (_files.name_count, 0u);

    ddb_failed_files_add (&_files, "/music/2.flac");
    EXPECT_EQ (names (_files), (std::vector<std::string>{ "2.flac" }));
}
