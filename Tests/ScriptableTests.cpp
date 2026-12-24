//
//  ScriptableTests.cpp
//  Tests
//
//  Created by Oleksiy Yakovenko on 4/22/19.
//  Copyright © 2019 Oleksiy Yakovenko. All rights reserved.
//

#include <gtest/gtest.h> // before common.h, whose min and max macros break the C++ library
#include <algorithm>
#include <dirent.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include "conf.h"
#include <deadbeef/common.h>
#include "logger.h"
#include "../shared/scriptable/scriptable.h"
#include "../shared/scriptable/scriptable_dsp.h"
#include "../shared/scriptable/scriptable_encoder.h"

class ScriptableTests: public ::testing::Test {
protected:

    scriptableItem_t *root;

    void SetUp() override {
        scriptableDspInit(deadbeef);
        scriptableEncoderInit(deadbeef);
        snprintf(dbconfdir, sizeof (dbconfdir), "%s/PresetManagerData", dbplugindir);
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
        root = scriptableItemAlloc();
    }

    void TearDown() override {
        scriptableItemFree(root);
        conf_free();
        ddb_logger_free();
    }
};

TEST_F(ScriptableTests, test_LoadDSPPreset_ReturnsExpectedData) {
    scriptableDspLoadPresets (root);
    scriptableItem_t *dspRoot = scriptableDspRoot (root);
    EXPECT_EQ(2, scriptableItemNumChildren (dspRoot));
}

TEST_F(ScriptableTests, test_DSPPreset_Has3Plugins) {
    scriptableDspLoadPresets (root);
    scriptableItem_t *dspRoot = scriptableDspRoot (root);

    scriptableItem_t *preset = scriptableItemNext(scriptableItemChildren(dspRoot));
    EXPECT_EQ(3, scriptableItemNumChildren (preset));
}

TEST_F(ScriptableTests, test_DSPPreset_HasExpectedPluginIds) {
    scriptableDspLoadPresets (root);
    scriptableItem_t *dspRoot = scriptableDspRoot (root);

    scriptableItem_t *preset = scriptableItemNext(scriptableItemChildren(dspRoot));
    scriptableItem_t *plugin = scriptableItemChildren(preset);

    const char *pluginId = scriptableItemPropertyValueForKey(plugin, "pluginId");
    EXPECT_TRUE(pluginId);
    EXPECT_STREQ(pluginId, "supereq");

    plugin = scriptableItemNext(plugin);
    pluginId = scriptableItemPropertyValueForKey(plugin, "pluginId");
    EXPECT_TRUE(pluginId);
    EXPECT_STREQ(pluginId, "SRC");

    plugin = scriptableItemNext(plugin);
    pluginId = scriptableItemPropertyValueForKey(plugin, "pluginId");
    EXPECT_TRUE(pluginId);
    EXPECT_STREQ(pluginId, "m2s");
}

TEST_F(ScriptableTests, test_LoadEncoderPreset_ReturnsExpectedData) {
    scriptableEncoderLoadPresets (root);
    scriptableItem_t *encoderRoot = scriptableEncoderRoot (root);
    EXPECT_EQ(1, scriptableItemNumChildren (encoderRoot));
}

TEST_F(ScriptableTests, test_EncoderPreset_HasNoChildren) {
    scriptableEncoderLoadPresets (root);
    scriptableItem_t *encoderRoot = scriptableEncoderRoot (root);

    scriptableItem_t *preset = scriptableItemChildren(encoderRoot);
    EXPECT_EQ(scriptableItemChildren(preset), nullptr);
}

TEST_F(ScriptableTests, test_EncoderPreset_HasEncoderProperty) {
    scriptableEncoderLoadPresets (root);
    scriptableItem_t *encoderRoot = scriptableEncoderRoot (root);

    scriptableItem_t *preset = scriptableItemChildren(encoderRoot);

    const char *val = scriptableItemPropertyValueForKey(preset, "encoder");
    EXPECT_TRUE(val);
    EXPECT_STREQ(val, "cp %i %o");
}

TEST_F(ScriptableTests, test_ScriptableToConverterEncPreset_EmptyData_CreatesDefault) {
    ddb_encoder_preset_t preset;
    scriptableItem_t *item = scriptableItemAlloc();
    scriptableEncoderPresetToConverterEncoderPreset (item, &preset);
    EXPECT_TRUE(preset.ext);
    EXPECT_TRUE(preset.encoder);
    EXPECT_TRUE(preset.method==0);
    EXPECT_TRUE(preset.tag_id3v2==0);
    EXPECT_TRUE(preset.tag_id3v1==0);
    EXPECT_TRUE(preset.tag_apev2==0);
    EXPECT_TRUE(preset.tag_flac==0);
    EXPECT_TRUE(preset.tag_oggvorbis==0);
    EXPECT_TRUE(preset.tag_mp3xing==0);
    EXPECT_TRUE(preset.tag_mp4==0);
    EXPECT_TRUE(preset.id3v2_version==0);
    free (preset.ext);
    free (preset.encoder);
}

TEST_F(ScriptableTests, test_DSPPreset_HasPassThrough) {
    scriptableDspLoadPresets (root);
    scriptableItem_t *dspRoot = scriptableDspRoot (root);
    int numPresets = scriptableItemNumChildren (dspRoot);
    EXPECT_EQ(numPresets, 2);

    scriptableItem_t *preset = scriptableItemChildren(dspRoot);
    EXPECT_EQ(0, scriptableItemNumChildren (preset));

    const char *name = scriptableItemPropertyValueForKey(preset, "name");
    EXPECT_TRUE(!strcmp (name, "Pass-through"));
}

// Presets which are changed, and their files. dbconfdir points to a temporary folder of the test while it runs.
class ScriptablePresetFilesTests: public ::testing::Test {
protected:
    typedef std::vector<std::string> strings;

    char _folder[PATH_MAX];
    char _savedConfDir[PATH_MAX];
    std::string _dspFolder;
    std::string _encoderFolder;
    scriptableItem_t *_scriptableRoot;
    scriptableItem_t *dspRoot;
    scriptableItem_t *encoderRoot;

    void SetUp() override {
        snprintf (_folder, sizeof (_folder), "/tmp/ddb_presets_test_XXXXXX");
        ASSERT_NE (mkdtemp (_folder), nullptr);
        memcpy (_savedConfDir, dbconfdir, sizeof (_savedConfDir));
        snprintf (dbconfdir, sizeof (dbconfdir), "%s", _folder);
        std::string presets = std::string (_folder) + "/presets";
        _dspFolder = presets + "/dsp";
        _encoderFolder = presets + "/encoders";
        mkdir (presets.c_str (), 0755);
        mkdir (_dspFolder.c_str (), 0755);
        mkdir (_encoderFolder.c_str (), 0755);
        write (_dspFolder + "/Test.txt", "test_missing_plugin {\n\t42\n}\n");
        write (_encoderFolder + "/Enc.txt", "title Enc\next foo\nencoder cp %i %o\n");

        scriptableDspInit (deadbeef);
        scriptableEncoderInit (deadbeef);
        _scriptableRoot = scriptableItemAlloc ();
        scriptableDspLoadPresets (_scriptableRoot);
        scriptableEncoderLoadPresets (_scriptableRoot);
        dspRoot = scriptableDspRoot (_scriptableRoot);
        encoderRoot = scriptableEncoderRoot (_scriptableRoot);
    }

    void TearDown() override {
        scriptableItemFree (_scriptableRoot);
        memcpy (dbconfdir, _savedConfDir, sizeof (dbconfdir));
        // only what is in the folder of the test
        const std::string folders[] = { _dspFolder, _encoderFolder };
        for (const std::string &folder : folders) {
            for (const std::string &name : files (folder)) {
                std::string path = folder + "/" + name;
                if (unlink (path.c_str ())) {
                    rmdir (path.c_str ());
                }
            }
            rmdir (folder.c_str ());
        }
        rmdir ((std::string (_folder) + "/presets").c_str ());
        rmdir (_folder);
    }

    static void write (const std::string &path, const char *text) {
        FILE *fp = fopen (path.c_str (), "wb");
        ASSERT_NE (fp, nullptr);
        fputs (text, fp);
        fclose (fp);
    }

    static std::string read (const std::string &path) {
        char text[1000] = "";
        FILE *fp = fopen (path.c_str (), "rb");
        if (!fp) {
            return "(no file)";
        }
        size_t size = fread (text, 1, sizeof (text) - 1, fp);
        text[size] = 0;
        fclose (fp);
        return text;
    }

    static strings files (const std::string &folder) {
        strings names;
        DIR *dir = opendir (folder.c_str ());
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

    static strings names (scriptableItem_t *list) {
        strings names;
        for (scriptableItem_t *c = scriptableItemChildren (list); c; c = scriptableItemNext (c)) {
            names.push_back (scriptableItemPropertyValueForKey (c, "name"));
        }
        std::sort (names.begin (), names.end ());
        return names;
    }

    // The files are the expected ones, and the list shows the same presets now and after a restart
    void expectDspPresets (const strings &expected) {
        strings expectedFiles;
        for (const std::string &name : expected) {
            expectedFiles.push_back (name + ".txt");
        }
        std::sort (expectedFiles.begin (), expectedFiles.end ());
        EXPECT_EQ (files (_dspFolder), expectedFiles);

        strings expectedNames = expected;
        expectedNames.push_back ("Pass-through");
        std::sort (expectedNames.begin (), expectedNames.end ());
        EXPECT_EQ (names (dspRoot), expectedNames);

        scriptableItem_t *fresh = scriptableItemAlloc ();
        scriptableDspLoadPresets (fresh);
        EXPECT_EQ (names (scriptableDspRoot (fresh)), expectedNames);
        scriptableItemFree (fresh);
    }

    // What the "Duplicate" buttons do
    static scriptableItem_t *duplicate (scriptableItem_t *list, const char *name) {
        scriptableItem_t *copy = scriptableItemClone (scriptableItemSubItemForName (list, name));
        scriptableItemFlagsRemove (copy, SCRIPTABLE_FLAG_IS_READONLY);
        scriptableItemSetUniqueNameUsingPrefixAndRoot (copy, (std::string (name) + " (Copy)").c_str (), list);
        scriptableItemAddSubItem (list, copy);
        return copy;
    }

    static void rename (scriptableItem_t *list, const char *name, const char *newName) {
        scriptableItemSetPropertyValueForKey (scriptableItemSubItemForName (list, name), newName, "name");
    }

    static void remove (scriptableItem_t *list, const char *name) {
        scriptableItem_t *item = scriptableItemSubItemForName (list, name);
        scriptableItemRemoveSubItem (list, item);
        scriptableItemFree (item);
    }
};

TEST_F(ScriptablePresetFilesTests, duplicate_dsp_preset_keeps_file_of_original) {
    duplicate (dspRoot, "Test");
    expectDspPresets ({ "Test", "Test (Copy)" });
    EXPECT_EQ (read (_dspFolder + "/Test.txt"), "test_missing_plugin {\n\t42\n}\n");
    EXPECT_EQ (read (_dspFolder + "/Test (Copy).txt"), "test_missing_plugin {\n\t42\n}\n");
}

TEST_F(ScriptablePresetFilesTests, duplicate_of_duplicated_dsp_preset_keeps_all_files) {
    duplicate (dspRoot, "Test");
    duplicate (dspRoot, "Test (Copy)");
    duplicate (dspRoot, "Test");
    expectDspPresets ({ "Test", "Test (Copy)", "Test (Copy) (Copy)", "Test (Copy) 01" });
}

TEST_F(ScriptablePresetFilesTests, duplicate_readonly_dsp_preset_saves_only_the_copy) {
    duplicate (dspRoot, "Pass-through");
    expectDspPresets ({ "Pass-through (Copy)", "Test" });
}

TEST_F(ScriptablePresetFilesTests, rename_dsp_preset_leaves_no_old_file) {
    rename (dspRoot, "Test", "Renamed");
    expectDspPresets ({ "Renamed" });
    rename (dspRoot, "Renamed", "Again");
    expectDspPresets ({ "Again" });
    EXPECT_EQ (read (_dspFolder + "/Again.txt"), "test_missing_plugin {\n\t42\n}\n");
}

TEST_F(ScriptablePresetFilesTests, rename_new_dsp_preset_leaves_no_old_file) {
    scriptableItemAddSubItem (dspRoot, scriptableItemCreateItemOfType (dspRoot, "DSPPreset"));
    expectDspPresets ({ "New DSP Preset", "Test" });
    rename (dspRoot, "New DSP Preset", "Renamed");
    expectDspPresets ({ "Renamed", "Test" });
}

TEST_F(ScriptablePresetFilesTests, rename_duplicated_dsp_preset_keeps_file_of_original) {
    duplicate (dspRoot, "Test");
    rename (dspRoot, "Test (Copy)", "Renamed");
    expectDspPresets ({ "Renamed", "Test" });
    rename (dspRoot, "Test", "Original");
    expectDspPresets ({ "Original", "Renamed" });
}

TEST_F(ScriptablePresetFilesTests, rename_dsp_preset_to_same_name_keeps_file) {
    rename (dspRoot, "Test", "Test");
    expectDspPresets ({ "Test" });
}

TEST_F(ScriptablePresetFilesTests, rename_dsp_preset_changing_only_case_keeps_file) {
    rename (dspRoot, "Test", "tEST");
    expectDspPresets ({ "tEST" });
    EXPECT_EQ (read (_dspFolder + "/tEST.txt"), "test_missing_plugin {\n\t42\n}\n");
}

TEST_F(ScriptablePresetFilesTests, rename_dsp_preset_failed_save_keeps_contents) {
    // the new contents can't be written: there's a folder in the place of the temporary file
    mkdir ((_dspFolder + "/Renamed.txt.tmp").c_str (), 0755);
    rename (dspRoot, "Test", "Renamed");
    EXPECT_EQ (files (_dspFolder), strings ({ "Renamed.txt", "Renamed.txt.tmp" }));
    EXPECT_EQ (read (_dspFolder + "/Renamed.txt"), "test_missing_plugin {\n\t42\n}\n");
}

TEST_F(ScriptablePresetFilesTests, rename_dsp_preset_to_impossible_file_name_keeps_old_file) {
    rename (dspRoot, "Test", "no such folder/Test");
    EXPECT_EQ (files (_dspFolder), strings ({ "Test.txt" }));
    // the next name can be saved
    rename (dspRoot, "no such folder/Test", "Renamed");
    expectDspPresets ({ "Renamed" });
}

TEST_F(ScriptablePresetFilesTests, rename_encoder_preset_failed_save_keeps_contents) {
    mkdir ((_encoderFolder + "/Renamed.txt.tmp").c_str (), 0755);
    rename (encoderRoot, "Enc", "Renamed");
    EXPECT_EQ (files (_encoderFolder), strings ({ "Renamed.txt", "Renamed.txt.tmp" }));
    EXPECT_EQ (read (_encoderFolder + "/Renamed.txt"), "title Enc\next foo\nencoder cp %i %o\n");
}

TEST_F(ScriptablePresetFilesTests, remove_duplicated_dsp_preset_keeps_file_of_original) {
    duplicate (dspRoot, "Test");
    remove (dspRoot, "Test (Copy)");
    expectDspPresets ({ "Test" });
}

TEST_F(ScriptablePresetFilesTests, remove_original_dsp_preset_keeps_file_of_duplicate) {
    duplicate (dspRoot, "Test");
    remove (dspRoot, "Test");
    expectDspPresets ({ "Test (Copy)" });
}

TEST_F(ScriptablePresetFilesTests, duplicate_encoder_preset_keeps_file_of_original) {
    duplicate (encoderRoot, "Enc");
    EXPECT_EQ (files (_encoderFolder), strings ({ "Enc (Copy).txt", "Enc.txt" }));
    rename (encoderRoot, "Enc (Copy)", "Renamed");
    EXPECT_EQ (files (_encoderFolder), strings ({ "Enc.txt", "Renamed.txt" }));
    rename (encoderRoot, "Enc", "eNC");
    EXPECT_EQ (files (_encoderFolder), strings ({ "Renamed.txt", "eNC.txt" }));
    remove (encoderRoot, "Renamed");
    EXPECT_EQ (files (_encoderFolder), strings ({ "eNC.txt" }));
    remove (encoderRoot, "eNC");
    EXPECT_EQ (files (_encoderFolder), strings ());
}
