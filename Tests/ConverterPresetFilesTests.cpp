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
#include <algorithm>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <string.h>
#include <unistd.h>
#include <vector>
#include "../plugins/converter/presetfiles.h"

// The files of the presets of the converter in the GTK UI, in a temporary folder
class ConverterPresetFilesTests: public ::testing::Test {
protected:
    typedef std::vector<std::string> strings;

    char _folder[100];

    void SetUp() override {
        snprintf (_folder, sizeof (_folder), "/tmp/ddb_converter_test_XXXXXX");
        ASSERT_NE (mkdtemp (_folder), nullptr);
    }

    void TearDown() override {
        for (const std::string &name : files ()) {
            unlink (path (name).c_str ());
        }
        rmdir (_folder);
    }

    std::string path (const std::string &name) {
        return std::string (_folder) + "/" + name;
    }

    // Saves the preset
    void save (const std::string &title, const char *text) {
        FILE *fp = fopen (path (title + ".txt").c_str (), "wb");
        ASSERT_NE (fp, nullptr);
        fputs (text, fp);
        fclose (fp);
    }

    std::string read (const std::string &title) {
        char text[100] = "";
        FILE *fp = fopen (path (title + ".txt").c_str (), "rb");
        if (!fp) {
            return "(no file)";
        }
        text[fread (text, 1, sizeof (text) - 1, fp)] = 0;
        fclose (fp);
        return text;
    }

    strings files () {
        strings names;
        DIR *dir = opendir (_folder);
        while (struct dirent *entry = dir ? readdir (dir) : nullptr) {
            if (strcmp (entry->d_name, ".") && strcmp (entry->d_name, "..")) {
                names.push_back (entry->d_name);
            }
        }
        if (dir) {
            closedir (dir);
        }
        std::sort (names.begin (), names.end ());
        return names;
    }
};

TEST_F(ConverterPresetFilesTests, renamed_preset_leaves_no_old_file) {
    save ("Old", "old");
    save ("New", "new");
    converter_remove_file_of_renamed_preset (_folder, "Old", "New");
    EXPECT_EQ (files (), strings ({ "New.txt" }));
    EXPECT_EQ (read ("New"), "new");
}

TEST_F(ConverterPresetFilesTests, preset_with_same_title_keeps_file) {
    save ("Old", "new");
    converter_remove_file_of_renamed_preset (_folder, "Old", "Old");
    EXPECT_EQ (read ("Old"), "new");
}

TEST_F(ConverterPresetFilesTests, new_preset_keeps_all_files) {
    save ("Other", "other");
    save ("New", "new");
    converter_remove_file_of_renamed_preset (_folder, NULL, "New");
    EXPECT_EQ (files (), strings ({ "New.txt", "Other.txt" }));
}

// Whether the file system tells upper and lower case apart or not
TEST_F(ConverterPresetFilesTests, renamed_preset_changing_only_case_keeps_the_saved_file) {
    save ("Test", "old");
    save ("tEST", "new");
    converter_remove_file_of_renamed_preset (_folder, "Test", "tEST");
    EXPECT_EQ (files (), strings ({ "tEST.txt" }));
    EXPECT_EQ (read ("tEST"), "new");
}

TEST_F(ConverterPresetFilesTests, both_names_of_the_same_file_keep_it) {
    save ("New", "new");
    ASSERT_EQ (symlink ("New.txt", path ("Old.txt").c_str ()), 0);
    converter_remove_file_of_renamed_preset (_folder, "Old", "New");
    EXPECT_EQ (read ("New"), "new");
}
