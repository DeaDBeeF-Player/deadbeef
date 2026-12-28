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
#include "plugins.h"
#include "../shared/scriptable/scriptable.h"
#include "../shared/scriptable/scriptable_dsp.h"
#include "../shared/scriptable/scriptable_encoder.h"

class ScriptableTests: public ::testing::Test {
protected:

    scriptableItem_t *root;
    char _savedConfDir[PATH_MAX];

    void SetUp() override {
        scriptableDspInit(deadbeef);
        scriptableEncoderInit(deadbeef);
        memcpy (_savedConfDir, dbconfdir, sizeof (_savedConfDir));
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
        memcpy (dbconfdir, _savedConfDir, sizeof (dbconfdir));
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

// The lists of the presets ask this before they take a new name
TEST_F(ScriptablePresetFilesTests, names_which_files_cant_have_are_not_allowed) {
    for (scriptableItem_t *list : { dspRoot, encoderRoot }) {
        for (const char *name : { "", "  ", ".", "..", ".name", "/", "a/b", "../a", "/a", "a/" }) {
            EXPECT_FALSE (scriptableItemIsSubItemNameAllowed (list, name)) << "\"" << name << "\"";
        }
        for (const char *name : { "a", "a.b", "a b", "New Preset", "\xe6\x97\xa5", "a..", "Test (Copy)" }) {
            EXPECT_TRUE (scriptableItemIsSubItemNameAllowed (list, name)) << "\"" << name << "\"";
        }
    }
}

// The lists of the presets ask this too. The renamed item isn't in the way of its own new name.
TEST_F(ScriptablePresetFilesTests, renamed_item_does_not_count_as_another_with_the_name) {
    duplicate (dspRoot, "Test");
    scriptableItem_t *test = scriptableItemSubItemForName (dspRoot, "Test");
    EXPECT_FALSE (scriptableItemHasSiblingWithName (test, "Test"));
    EXPECT_FALSE (scriptableItemHasSiblingWithName (test, "tEST"));
    EXPECT_FALSE (scriptableItemHasSiblingWithName (test, "Other"));
    EXPECT_TRUE (scriptableItemHasSiblingWithName (test, "Test (Copy)"));
    EXPECT_TRUE (scriptableItemHasSiblingWithName (test, "test (cOPY)"));
    EXPECT_FALSE (scriptableItemHasSiblingWithName (_scriptableRoot, "Test"));
}

TEST_F(ScriptablePresetFilesTests, rename_encoder_preset_changing_only_case_is_loaded_again) {
    rename (encoderRoot, "Enc", "eNC");
    EXPECT_EQ (files (_encoderFolder), strings ({ "eNC.txt" }));
    scriptableItem_t *fresh = scriptableItemAlloc ();
    scriptableEncoderLoadPresets (fresh);
    EXPECT_NE (scriptableItemSubItemForName (scriptableEncoderRoot (fresh), "eNC"), nullptr);
    EXPECT_EQ (scriptableItemSubItemForName (scriptableEncoderRoot (fresh), "Enc"), nullptr);
    scriptableItemFree (fresh);
}

// The title in the file of an encoder preset can be any text
TEST_F(ScriptablePresetFilesTests, encoder_preset_with_slash_in_title_is_loaded_and_creates_no_folder) {
    write (_encoderFolder + "/Flac.txt", "title FLAC 24/96\next foo\nencoder cp %i %o\n");
    scriptableItem_t *fresh = scriptableItemAlloc ();
    scriptableEncoderLoadPresets (fresh);
    scriptableItem_t *preset = scriptableItemSubItemForName (scriptableEncoderRoot (fresh), "FLAC 24/96");
    ASSERT_NE (preset, nullptr);
    scriptableItemSetPropertyValueForKey (preset, "bar", "ext");
    EXPECT_EQ (files (_encoderFolder), strings ({ "Enc.txt", "Flac.txt" }));
    // it can get another name, and can be removed
    rename (scriptableEncoderRoot (fresh), "FLAC 24/96", "FLAC 24-96");
    EXPECT_EQ (files (_encoderFolder), strings ({ "Enc.txt", "FLAC 24-96.txt", "Flac.txt" }));
    remove (scriptableEncoderRoot (fresh), "FLAC 24-96");
    EXPECT_EQ (files (_encoderFolder), strings ({ "Enc.txt", "Flac.txt" }));
    scriptableItemFree (fresh);
}

TEST_F(ScriptablePresetFilesTests, encoder_preset_without_title_has_a_name) {
    write (_encoderFolder + "/Flac.txt", "ext foo\nencoder cp %i %o\n");
    scriptableItem_t *fresh = scriptableItemAlloc ();
    scriptableEncoderLoadPresets (fresh);
    EXPECT_NE (scriptableItemSubItemForName (scriptableEncoderRoot (fresh), "Untitled"), nullptr);
    scriptableItemFree (fresh);
}

// What the "Add" buttons do
TEST_F(ScriptablePresetFilesTests, new_encoder_preset_can_be_edited_and_is_saved_with_default_values) {
    scriptableItem_t *preset = scriptableItemCreateItemOfType (encoderRoot, "EncoderPreset");
    scriptableItemAddSubItem (encoderRoot, preset);
    ASSERT_NE (scriptableItemConfigDialog (preset), nullptr);
    EXPECT_STREQ (
        scriptableItemConfigDialog (preset),
        scriptableItemConfigDialog (scriptableItemSubItemForName (encoderRoot, "Enc")));
    EXPECT_EQ (
        read (_encoderFolder + "/New Encoder Preset.txt"),
        "title New Encoder Preset\next \nencoder \nmethod 0\nid3v2_version 0\ntag_id3v2 0\ntag_id3v1 0\ntag_apev2 0\n"
        "tag_flac 0\ntag_oggvorbis 0\ntag_mp4 0\n");
}

// The lists of the presets can be opened in an editor. GTKUI asks for the flag.
TEST_F(ScriptablePresetFilesTests, preset_lists_are_lists) {
    EXPECT_TRUE (scriptableItemFlags (dspRoot) & SCRIPTABLE_FLAG_IS_LIST);
    EXPECT_TRUE (scriptableItemFlags (encoderRoot) & SCRIPTABLE_FLAG_IS_LIST);
}

TEST_F(ScriptablePresetFilesTests, only_items_with_default_values_can_be_reset) {
    EXPECT_FALSE (scriptableItemCanReset (scriptableItemSubItemForName (encoderRoot, "Enc")));
    scriptableItem_t *preset = scriptableItemSubItemForName (dspRoot, "Test");
    scriptableItem_t *node = scriptableItemChildAtIndex (preset, 0);
    EXPECT_TRUE (scriptableItemCanReset (node));
    scriptableItemFlagsAdd (node, SCRIPTABLE_FLAG_IS_READONLY);
    EXPECT_FALSE (scriptableItemCanReset (node));
}

// A new profile has no folder for the presets
class ScriptablePresetNewProfileTests: public ScriptablePresetFilesTests {
protected:
    void SetUp() override {
        ScriptablePresetFilesTests::SetUp ();
        remove (dspRoot, "Test");
        remove (encoderRoot, "Enc");
        rmdir (_dspFolder.c_str ());
        rmdir (_encoderFolder.c_str ());
        ASSERT_EQ (rmdir ((std::string (_folder) + "/presets").c_str ()), 0);
    }
};

TEST_F(ScriptablePresetNewProfileTests, new_dsp_preset_is_saved) {
    scriptableItemAddSubItem (dspRoot, scriptableItemCreateItemOfType (dspRoot, "DSPPreset"));
    expectDspPresets ({ "New DSP Preset" });
}

TEST_F(ScriptablePresetNewProfileTests, duplicate_of_readonly_dsp_preset_is_saved) {
    duplicate (dspRoot, "Pass-through");
    expectDspPresets ({ "Pass-through (Copy)" });
}

TEST_F(ScriptablePresetNewProfileTests, dsp_chain_saved_as_preset_is_saved) {
    scriptableItem_t *preset = scriptableDspPresetFromDspChain (NULL);
    scriptableItemAddSubItem (preset, scriptableItemCreateItemOfType (preset, "test_missing_plugin"));
    scriptableItemSetUniqueNameUsingPrefixAndRoot (preset, "Saved", dspRoot);
    scriptableItemAddSubItem (dspRoot, preset);
    expectDspPresets ({ "Saved" });
    EXPECT_EQ (read (_dspFolder + "/Saved.txt"), "test_missing_plugin {\n}\n");
}

TEST_F(ScriptablePresetNewProfileTests, slash_in_dsp_preset_name_creates_no_folder) {
    duplicate (dspRoot, "Pass-through");
    rename (dspRoot, "Pass-through (Copy)", "folder/name");
    EXPECT_EQ (files (_dspFolder), strings ({ "Pass-through (Copy).txt" }));
}

TEST_F(ScriptablePresetNewProfileTests, new_encoder_preset_is_saved) {
    scriptableItem_t *preset = scriptableItemCreateItemOfType (encoderRoot, "");
    scriptableItemSetPropertyValueForKey (preset, "Encoder", "name");
    scriptableItemAddSubItem (encoderRoot, preset);
    scriptableItemSave (preset);
    EXPECT_EQ (files (_encoderFolder), strings ({ "Encoder.txt" }));
}

// A DSP plugin with two parameters, and one without parameters
typedef struct {
    ddb_dsp_context_t ctx;
    float params[2];
} test_dsp_t;

static int test_dsp_invalid_params;
static DB_dsp_t test_dsp;
static DB_dsp_t test_dsp_no_params;

static ddb_dsp_context_t *
test_dsp_open_plugin (DB_dsp_t *plugin) {
    test_dsp_t *dsp = (test_dsp_t *)malloc (sizeof (test_dsp_t));
    DDB_INIT_DSP_CONTEXT (dsp, test_dsp_t, plugin);
    return &dsp->ctx;
}

static ddb_dsp_context_t *
test_dsp_open (void) {
    return test_dsp_open_plugin (&test_dsp);
}

static ddb_dsp_context_t *
test_dsp_no_params_open (void) {
    return test_dsp_open_plugin (&test_dsp_no_params);
}

static void
test_dsp_close (ddb_dsp_context_t *ctx) {
    free (ctx);
}

static int
test_dsp_num_params (void) {
    return 2;
}

static void
test_dsp_set_param (ddb_dsp_context_t *ctx, int p, const char *val) {
    if (p < 0 || p >= 2) {
        test_dsp_invalid_params++;
        return;
    }
    ((test_dsp_t *)ctx)->params[p] = atof (val);
}

static void
test_dsp_get_param (ddb_dsp_context_t *ctx, int p, char *val, int sz) {
    snprintf (val, sz, "%f", ((test_dsp_t *)ctx)->params[p]);
}

// The files of DSP presets keep which plugins are switched off
class DspPresetStateTests: public ScriptablePresetFilesTests {
protected:
    void SetUp() override {
        ScriptablePresetFilesTests::SetUp ();

        test_dsp_invalid_params = 0;
        test_dsp.plugin.type = DB_PLUGIN_DSP;
        test_dsp.plugin.id = "test_dsp";
        test_dsp.plugin.name = "Test DSP";
        test_dsp.open = test_dsp_open;
        test_dsp.close = test_dsp_close;
        test_dsp.num_params = test_dsp_num_params;
        test_dsp.set_param = test_dsp_set_param;
        test_dsp.get_param = test_dsp_get_param;
        test_dsp.configdialog = "property \"A\" spinbtn[0,9,1] 0 3;\nproperty \"B\" spinbtn[0,9,1] 1 4;\n";
        add (&test_dsp);

        test_dsp_no_params.plugin.type = DB_PLUGIN_DSP;
        test_dsp_no_params.plugin.id = "test_dsp_no_params";
        test_dsp_no_params.plugin.name = "Test DSP without parameters";
        test_dsp_no_params.open = test_dsp_no_params_open;
        test_dsp_no_params.close = test_dsp_close;
        add (&test_dsp_no_params);
    }

    void TearDown() override {
        plug_remove_plugin (&test_dsp);
        plug_remove_plugin (&test_dsp_no_params);
        ScriptablePresetFilesTests::TearDown ();
    }

    static void add (DB_dsp_t *plugin) {
        DB_dsp_t **dsps = deadbeef->plug_get_dsp_list ();
        while (*dsps) {
            dsps++;
        }
        dsps[0] = plugin;
        dsps[1] = NULL;
        DB_plugin_t **plugins = deadbeef->plug_get_list ();
        while (*plugins) {
            plugins++;
        }
        plugins[0] = &plugin->plugin;
        plugins[1] = NULL;
    }

    std::string path (const char *name) {
        return _dspFolder + "/" + name + ".txt";
    }

    // The plugins, their states and their parameters
    static std::string describe (ddb_dsp_context_t *chain) {
        std::string text;
        for (; chain; chain = chain->next) {
            text += std::string (chain->plugin->plugin.id) + (chain->enabled ? " on" : " off");
            if (chain->plugin == &test_dsp) {
                char params[100];
                test_dsp_t *dsp = (test_dsp_t *)chain;
                snprintf (params, sizeof (params), " %g %g", dsp->params[0], dsp->params[1]);
                text += params;
            }
            text += ";";
        }
        return text;
    }

    // What the core reads from the file
    std::string coreReads (const char *name) {
        ddb_dsp_context_t *chain = NULL;
        if (deadbeef->dsp_preset_load (path (name).c_str (), &chain)) {
            return "(error)";
        }
        std::string text = describe (chain);
        deadbeef->dsp_preset_free (chain);
        return text;
    }

    // What the list of the presets reads from the file after a restart
    std::string scriptableReads (const char *name) {
        scriptableItem_t *fresh = scriptableItemAlloc ();
        scriptableDspLoadPresets (fresh);
        scriptableItem_t *preset = scriptableItemSubItemForName (scriptableDspRoot (fresh), name);
        std::string text = "(no preset)";
        if (preset) {
            ddb_dsp_context_t *chain = scriptableDspConfigToDspChain (preset);
            text = describe (chain);
            deadbeef->dsp_preset_free (chain);
        }
        scriptableItemFree (fresh);
        return text;
    }

    // Reads the file and writes it again, as after a change of the preset
    void scriptableSavesAgain (const char *name) {
        scriptableItem_t *fresh = scriptableItemAlloc ();
        scriptableDspLoadPresets (fresh);
        scriptableItem_t *preset = scriptableItemSubItemForName (scriptableDspRoot (fresh), name);
        ASSERT_NE (preset, nullptr);
        ASSERT_EQ (unlink (path (name).c_str ()), 0);
        EXPECT_EQ (scriptableItemSave (preset), 0);
        scriptableItemFree (fresh);
    }

    void coreSavesAgain (const char *name) {
        ddb_dsp_context_t *chain = NULL;
        ASSERT_EQ (deadbeef->dsp_preset_load (path (name).c_str (), &chain), 0);
        ASSERT_EQ (unlink (path (name).c_str ()), 0);
        EXPECT_EQ (deadbeef->dsp_preset_save (path (name).c_str (), chain), 0);
        deadbeef->dsp_preset_free (chain);
    }

    static ddb_dsp_context_t *chain (bool enabled) {
        ddb_dsp_context_t *first = test_dsp.open ();
        first->plugin->set_param (first, 0, "1");
        first->plugin->set_param (first, 1, "2");
        first->enabled = enabled;
        ddb_dsp_context_t *second = test_dsp_no_params.open ();
        second->enabled = enabled;
        first->next = second;
        ddb_dsp_context_t *third = test_dsp.open ();
        second->next = third;
        return first;
    }

    // What "Save as Preset" does
    void saveAsPreset (const char *name, ddb_dsp_context_t *chain) {
        scriptableItem_t *current = scriptableDspPresetFromDspChain (chain);
        scriptableItem_t *preset = scriptableItemClone (current);
        scriptableItemSetUniqueNameUsingPrefixAndRoot (preset, name, dspRoot);
        scriptableItemAddSubItem (dspRoot, preset);
        scriptableItemFree (current);
    }
};

static const char filePluginsOn[] =
    "test_dsp {\n\t1.000000\n\t2.000000\n}\n"
    "test_dsp_no_params {\n}\n"
    "test_dsp {\n\t0.000000\n\t0.000000\n}\n";

static const char filePluginsOff[] =
    "test_dsp {\n\t1.000000\n\t2.000000\n\tenabled=0\n}\n"
    "test_dsp_no_params {\n\tenabled=0\n}\n"
    "test_dsp {\n\t0.000000\n\t0.000000\n}\n";

static const char statePluginsOn[] = "test_dsp on 1 2;test_dsp_no_params on;test_dsp on 0 0;";
static const char statePluginsOff[] = "test_dsp off 1 2;test_dsp_no_params off;test_dsp on 0 0;";

TEST_F(DspPresetStateTests, saved_as_preset_keeps_switched_off_plugins) {
    ddb_dsp_context_t *off = chain (false);
    saveAsPreset ("Off", off);
    deadbeef->dsp_preset_free (off);
    EXPECT_EQ (read (path ("Off")), filePluginsOff);
    EXPECT_EQ (scriptableReads ("Off"), statePluginsOff);
    EXPECT_EQ (coreReads ("Off"), statePluginsOff);
    EXPECT_EQ (test_dsp_invalid_params, 0);
}

TEST_F(DspPresetStateTests, saved_by_core_keeps_switched_off_plugins) {
    ddb_dsp_context_t *off = chain (false);
    EXPECT_EQ (deadbeef->dsp_preset_save (path ("Off").c_str (), off), 0);
    deadbeef->dsp_preset_free (off);
    EXPECT_EQ (read (path ("Off")), filePluginsOff);
    EXPECT_EQ (scriptableReads ("Off"), statePluginsOff);
    EXPECT_EQ (coreReads ("Off"), statePluginsOff);
    EXPECT_EQ (test_dsp_invalid_params, 0);
}

TEST_F(DspPresetStateTests, switched_on_plugins_are_saved_without_state) {
    ddb_dsp_context_t *on = chain (true);
    saveAsPreset ("On", on);
    EXPECT_EQ (deadbeef->dsp_preset_save (path ("On core").c_str (), on), 0);
    deadbeef->dsp_preset_free (on);
    EXPECT_EQ (read (path ("On")), filePluginsOn);
    EXPECT_EQ (read (path ("On core")), filePluginsOn);
}

TEST_F(DspPresetStateTests, file_without_state_loads_switched_on) {
    write (path ("Old"), filePluginsOn);
    EXPECT_EQ (scriptableReads ("Old"), statePluginsOn);
    EXPECT_EQ (coreReads ("Old"), statePluginsOn);
    scriptableSavesAgain ("Old");
    EXPECT_EQ (read (path ("Old")), filePluginsOn);
    coreSavesAgain ("Old");
    EXPECT_EQ (read (path ("Old")), filePluginsOn);
}

TEST_F(DspPresetStateTests, state_is_kept_when_saved_again) {
    write (path ("Off"), filePluginsOff);
    scriptableSavesAgain ("Off");
    EXPECT_EQ (read (path ("Off")), filePluginsOff);
    EXPECT_EQ (coreReads ("Off"), statePluginsOff);
    coreSavesAgain ("Off");
    EXPECT_EQ (read (path ("Off")), filePluginsOff);
}

TEST_F(DspPresetStateTests, missing_plugin_keeps_state_when_saved_again) {
    const char *file = "test_missing_plugin {\n\t42\n\tenabled=0\n}\ntest_missing_plugin {\n\t43\n}\n";
    write (path ("Missing"), file);
    scriptableSavesAgain ("Missing");
    EXPECT_EQ (read (path ("Missing")), file);
}

// A file of a version of the plugin which had only one parameter, and a file with the lines in another order
TEST_F(DspPresetStateTests, state_is_not_a_parameter) {
    write (path ("Short"), "test_dsp {\n\t1\n\tenabled=0\n}\n");
    EXPECT_EQ (coreReads ("Short"), "test_dsp off 1 0;");
    EXPECT_EQ (scriptableReads ("Short"), "test_dsp off 1 4;"); // the default value of the dialog
    write (path ("First"), "test_dsp {\n\tenabled=0\n\t1\n\t2\n}\n");
    EXPECT_EQ (coreReads ("First"), "test_dsp off 1 2;");
    EXPECT_EQ (scriptableReads ("First"), "test_dsp off 1 2;");
}

TEST_F(DspPresetStateTests, missing_parameter_without_default_keeps_value_of_plugin) {
    test_dsp.configdialog = "property \"A\" spinbtn[0,9,1] 0 3;\n";
    write (path ("Short"), "test_dsp {\n\t1\n}\n");
    EXPECT_EQ (scriptableReads ("Short"), "test_dsp on 1 0;");
}

static ddb_dsp_context_t *playing_chain;
static int playing_chain_refreshed;
static int playing_chain_saved;
static DB_dsp_t test_equalizer;

// The list of the current DSP chain, and the chain which is playing (not the one of the streamer)
class PlayingDspChainTests: public DspPresetStateTests {
protected:
    DB_functions_t _api;
    scriptableItem_t *_list = NULL;

    void SetUp() override {
        DspPresetStateTests::SetUp ();

        test_equalizer = test_dsp;
        test_equalizer.plugin.id = "supereq";
        test_equalizer.plugin.name = "Test equalizer";

        playing_chain = NULL;
        playing_chain_refreshed = 0;
        playing_chain_saved = 0;
        _api = *deadbeef;
        _api.streamer_get_dsp_chain = [] () { return playing_chain; };
        _api.streamer_dsp_refresh = [] () { playing_chain_refreshed++; };
        _api.streamer_dsp_chain_save = [] () { playing_chain_saved++; return 0; };
        scriptableDspInit (&_api);
    }

    void TearDown() override {
        if (_list) {
            scriptableItemFree (_list);
        }
        while (playing_chain) {
            ddb_dsp_context_t *next = playing_chain->next;
            test_dsp_close (playing_chain);
            playing_chain = next;
        }
        scriptableDspInit (deadbeef);
        DspPresetStateTests::TearDown ();
    }

    static ddb_dsp_context_t *play (DB_dsp_t *plugin, float a, float b) {
        ddb_dsp_context_t *ctx = test_dsp_open_plugin (plugin);
        ((test_dsp_t *)ctx)->params[0] = a;
        ((test_dsp_t *)ctx)->params[1] = b;
        ddb_dsp_context_t **tail = &playing_chain;
        while (*tail) {
            tail = &(*tail)->next;
        }
        *tail = ctx;
        return ctx;
    }

    static float param (ddb_dsp_context_t *ctx, int index) {
        return ((test_dsp_t *)ctx)->params[index];
    }
};

TEST_F(PlayingDspChainTests, switching_off_reaches_the_plugin_and_no_parameter) {
    play (&test_dsp, 1, 2);
    ddb_dsp_context_t *second = play (&test_dsp, 3, 4);
    _list = scriptableDspPresetFromDspChain (playing_chain);

    scriptableItemSetEnabled (scriptableItemChildAtIndex (_list, 1), 0);

    EXPECT_TRUE (playing_chain->enabled);
    EXPECT_FALSE (second->enabled);
    EXPECT_EQ (param (second, 0), 3);
    EXPECT_EQ (param (second, 1), 4);
    EXPECT_EQ (playing_chain_refreshed, 1);
    EXPECT_EQ (playing_chain_saved, 1);

    scriptableItemSetEnabled (scriptableItemChildAtIndex (_list, 1), 1);
    EXPECT_TRUE (second->enabled);
}

TEST_F(PlayingDspChainTests, other_properties_are_not_parameters) {
    play (&test_dsp, 1, 2);
    _list = scriptableDspPresetFromDspChain (playing_chain);
    scriptableItemSetPropertyValueForKey (scriptableItemChildren (_list), "7", "name");
    EXPECT_EQ (param (playing_chain, 0), 1);
}

// The streamer adds an equalizer to the chain when the user has removed it from the list
TEST_F(PlayingDspChainTests, equalizer_which_is_not_in_the_list_is_skipped) {
    ddb_dsp_context_t *dsp = play (&test_dsp, 1, 2);
    _list = scriptableDspPresetFromDspChain (playing_chain);
    playing_chain = NULL;
    ddb_dsp_context_t *equalizer = play (&test_equalizer, 5, 6);
    equalizer->next = dsp;

    scriptableItem_t *node = scriptableItemChildren (_list);
    scriptableItemSetPropertyValueForKey (node, "8", "1");
    scriptableItemSetEnabled (node, 0);

    EXPECT_EQ (param (equalizer, 1), 6);
    EXPECT_TRUE (equalizer->enabled);
    EXPECT_EQ (param (dsp, 1), 8);
    EXPECT_FALSE (dsp->enabled);
}

// The new chain is set later, on the thread of the streamer
TEST_F(PlayingDspChainTests, another_playing_chain_is_not_changed) {
    play (&test_dsp, 1, 2);
    _list = scriptableDspPresetFromDspChain (playing_chain);
    ddb_dsp_context_t *previous = playing_chain;
    playing_chain = NULL;

    scriptableItemSetPropertyValueForKey (scriptableItemChildren (_list), "8", "1"); // nothing is playing

    play (&test_dsp_no_params, 5, 6);
    scriptableItemSetPropertyValueForKey (scriptableItemChildren (_list), "9", "1");
    scriptableItemSetEnabled (scriptableItemChildren (_list), 0);
    EXPECT_TRUE (playing_chain->enabled);
    EXPECT_EQ (playing_chain_saved, 0);
    test_dsp_close (previous);
}

TEST_F(PlayingDspChainTests, reset_keeps_the_plugin_switched_off) {
    play (&test_dsp, 1, 2);
    _list = scriptableDspPresetFromDspChain (playing_chain);
    scriptableItem_t *node = scriptableItemChildren (_list);
    scriptableItemSetEnabled (node, 0);
    scriptableItemReset (node);
    EXPECT_FALSE (scriptableItemIsEnabled (node));
    EXPECT_FALSE (playing_chain->enabled);
}

TEST_F(PlayingDspChainTests, list_takes_over_the_values_of_the_same_plugins) {
    play (&test_dsp, 1, 2);
    _list = scriptableDspPresetFromDspChain (playing_chain);
    scriptableItem_t *node = scriptableItemChildren (_list);

    ((test_dsp_t *)playing_chain)->params[1] = 7;
    playing_chain->enabled = 0;
    EXPECT_EQ (scriptableDspPresetUpdateFromDspChain (_list, playing_chain), 0);
    EXPECT_EQ (scriptableItemChildren (_list), node);
    EXPECT_EQ (atof (scriptableItemPropertyValueForKey (node, "1")), 7);
    EXPECT_FALSE (scriptableItemIsEnabled (node));
    EXPECT_EQ (playing_chain_saved, 0); // the list only follows
    EXPECT_FALSE (scriptableItemFlags (node) & SCRIPTABLE_FLAG_IS_LOADING);

    ((test_dsp_t *)playing_chain)->params[1] = 9;
    play (&test_dsp_no_params, 0, 0);
    EXPECT_EQ (scriptableDspPresetUpdateFromDspChain (_list, playing_chain), -1);
    EXPECT_EQ (atof (scriptableItemPropertyValueForKey (node, "1")), 7);
}

TEST_F(PlayingDspChainTests, only_items_of_dsp_chains_can_be_switched_off) {
    scriptableItem_t *preset = scriptableItemCreateItemOfType (dspRoot, "");
    EXPECT_TRUE (scriptableItemFlags (preset) & SCRIPTABLE_FLAG_CAN_DISABLE_ITEMS);
    scriptableItemFree (preset);
    EXPECT_FALSE (scriptableItemFlags (dspRoot) & SCRIPTABLE_FLAG_CAN_DISABLE_ITEMS);
    EXPECT_FALSE (scriptableItemFlags (encoderRoot) & SCRIPTABLE_FLAG_CAN_DISABLE_ITEMS);
}
