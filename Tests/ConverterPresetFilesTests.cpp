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
#include "../plugins/gtkui/converter/presetfiles.h"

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

// A preset which is edited in the dialog: it is saved with converter_save_preset_with_title, as a file with the text "new"
class ConverterSavePresetTests: public ConverterPresetFilesTests {
protected:
    char *_title = nullptr;
    int _save_result = 0;
    std::string _title_while_saving;

    void TearDown() override {
        free (_title);
        ConverterPresetFilesTests::TearDown ();
    }

    static int save_callback (void *preset) {
        ConverterSavePresetTests *test = static_cast<ConverterSavePresetTests *> (preset);
        test->_title_while_saving = test->_title;
        if (!test->_save_result) {
            test->save (test->_title, "new");
        }
        return test->_save_result;
    }

    int rename_preset (const char *new_title) {
        return converter_save_preset_with_title (_folder, &_title, new_title, save_callback, this);
    }
};

TEST_F(ConverterSavePresetTests, failed_save_keeps_old_file_and_old_title) {
    save ("Old", "old");
    _title = strdup ("Old");
    _save_result = -1;
    EXPECT_EQ (rename_preset ("New"), -1);
    EXPECT_EQ (_title_while_saving, "New");
    EXPECT_STREQ (_title, "Old");
    EXPECT_EQ (files (), strings ({ "Old.txt" }));
    EXPECT_EQ (read ("Old"), "old");
}

TEST_F(ConverterSavePresetTests, attempt_after_failed_save_leaves_only_new_file) {
    save ("Old", "old");
    _title = strdup ("Old");
    _save_result = -1;
    EXPECT_EQ (rename_preset ("Bad"), -1);
    _save_result = 0;
    EXPECT_EQ (rename_preset ("New"), 0);
    EXPECT_STREQ (_title, "New");
    EXPECT_EQ (files (), strings ({ "New.txt" }));
}

TEST_F(ConverterSavePresetTests, renamed_preset_leaves_only_new_file) {
    save ("Old", "old");
    _title = strdup ("Old");
    EXPECT_EQ (rename_preset ("New"), 0);
    EXPECT_EQ (_title_while_saving, "New");
    EXPECT_STREQ (_title, "New");
    EXPECT_EQ (files (), strings ({ "New.txt" }));
    EXPECT_EQ (read ("New"), "new");
}

TEST_F(ConverterSavePresetTests, same_title_overwrites_file) {
    save ("Old", "old");
    _title = strdup ("Old");
    EXPECT_EQ (rename_preset ("Old"), 0);
    EXPECT_STREQ (_title, "Old");
    EXPECT_EQ (files (), strings ({ "Old.txt" }));
    EXPECT_EQ (read ("Old"), "new");
}

TEST_F(ConverterSavePresetTests, failed_save_with_same_title_keeps_file) {
    save ("Old", "old");
    _title = strdup ("Old");
    _save_result = -1;
    EXPECT_EQ (rename_preset ("Old"), -1);
    EXPECT_STREQ (_title, "Old");
    EXPECT_EQ (read ("Old"), "old");
}

// Whether the file system tells upper and lower case apart or not
TEST_F(ConverterSavePresetTests, title_changing_only_case_leaves_only_new_file) {
    save ("Test", "old");
    _title = strdup ("Test");
    EXPECT_EQ (rename_preset ("tEST"), 0);
    EXPECT_STREQ (_title, "tEST");
    EXPECT_EQ (files (), strings ({ "tEST.txt" }));
    EXPECT_EQ (read ("tEST"), "new");
}

TEST_F(ConverterSavePresetTests, new_preset_keeps_other_files) {
    save ("Other", "other");
    EXPECT_EQ (rename_preset ("New"), 0);
    EXPECT_STREQ (_title, "New");
    EXPECT_EQ (files (), strings ({ "New.txt", "Other.txt" }));
}

TEST_F(ConverterSavePresetTests, failed_save_of_new_preset_leaves_it_without_title) {
    _save_result = -1;
    EXPECT_EQ (rename_preset ("New"), -1);
    EXPECT_EQ (_title, nullptr);
}
