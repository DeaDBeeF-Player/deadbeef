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

#include "SaveFiles.h"
#include "../plugins/gtkui/converter/presetselection.h"
#include "../shared/scriptable/scriptable_dsp.h"
#include "../shared/scriptable/scriptable_encoder.h"
#include "../shared/scriptable/scriptable_model.h"

extern "C" DB_plugin_t *
converter_load (DB_functions_t *api);

static scriptableItem_t *_root;

static ddb_scriptable_item_t *
_getRoot (void) {
    return (ddb_scriptable_item_t *)_root;
}

// The converter window of the GTK UI used to save the selected presets as indexes in the lists of the converter plugin.
// The lists of the scriptable presets differ from them, and have the selected one by its name.
class ConverterPresetSelectionTests : public SaveFilesTests {
protected:
    DB_functions_t _api;
    ddb_converter_t *_converter;
    char _savedResourceDir[PATH_MAX];

    void SetUp () override {
        SaveFilesTests::SetUp ();
        memcpy (_savedResourceDir, dbresourcedir, sizeof (_savedResourceDir));
        snprintf (dbresourcedir, sizeof (dbresourcedir), "%s", path ("other").c_str ());
        ASSERT_EQ (mkdir (path ("other/convpresets").c_str (), 0755), 0);

        write ("other/convpresets/a.txt", "title Built-in A\next a\nencoder a\n");
        write ("other/convpresets/b.txt", "title Built-in B\next b\nencoder b\n");
        // the converter plugin leaves out presets with the title of a built-in one
        write ("conf/presets/encoders/1.txt", "title Built-in B\next x\nencoder x\n");
        write ("conf/presets/encoders/2.txt", "title Mine\next m\nencoder m\n");
        write ("conf/presets/encoders/3.txt", "ext n\nencoder n\n");
        // and the DSP presets which need a missing plugin
        write ("conf/presets/dsp/1 Broken.txt", "test_missing_plugin {\n}\n");
        write ("conf/presets/dsp/2 Empty.txt", "");
        write ("conf/presets/dsp/3 Last.txt", "");

        _converter = (ddb_converter_t *)converter_load (deadbeef);
        loadConverterPresets ();

        scriptableDspInit (deadbeef);
        scriptableEncoderInit (deadbeef);
        _root = scriptableItemAlloc ();
        scriptableDspLoadPresets (_root);
        scriptableEncoderLoadPresets (_root);

        _api = *deadbeef;
        _api.get_shared_scriptable_root = _getRoot;
    }

    void TearDown () override {
        _converter->free_encoder_presets ();
        _converter->free_dsp_presets ();
        scriptableItemFree (_root);
        _root = nullptr;
        memcpy (dbresourcedir, _savedResourceDir, sizeof (dbresourcedir));
        SaveFilesTests::TearDown ();
    }

    void loadConverterPresets () {
        _converter->free_encoder_presets ();
        _converter->free_dsp_presets ();
        _converter->load_encoder_presets ();
        _converter->load_dsp_presets ();
    }

    std::string conf (const char *key) {
        char value[1000];
        deadbeef->conf_get_str (key, "(not set)", value, sizeof (value));
        return value;
    }

    void importSelection () {
        converter_import_selected_presets (&_api, _converter);
    }

    // The name which is saved for the index in the list of the converter plugin
    std::string encoderForIndex (int index) {
        deadbeef->conf_set_int ("converter.encoder_preset", index);
        importSelection ();
        EXPECT_EQ (conf ("converter.encoder_preset"), "(not set)");
        return conf ("converter.encoder_preset_name");
    }

    std::string dspForIndex (int index) {
        deadbeef->conf_set_int ("converter.dsp_preset", index);
        importSelection ();
        EXPECT_EQ (conf ("converter.dsp_preset"), "(not set)");
        return conf ("converter.dsp_preset_name");
    }
};

TEST_F (ConverterPresetSelectionTests, encoder_index_becomes_the_name_of_the_same_preset) {
    EXPECT_EQ (encoderForIndex (0), "Built-in A");
    EXPECT_EQ (encoderForIndex (1), "Built-in B");
    EXPECT_EQ (encoderForIndex (2), "Mine");
    EXPECT_EQ (encoderForIndex (3), "Untitled");
    // the item is the one which the converter plugin had, not the user's one with the same title
    scriptableItem_t *item = scriptableItemSubItemForName (scriptableEncoderRoot (_root), "Built-in B");
    ASSERT_NE (item, nullptr);
    EXPECT_STREQ (scriptableItemPropertyValueForKey (item, "ext"), "b");
}

TEST_F (ConverterPresetSelectionTests, dsp_index_becomes_the_name_of_the_same_preset) {
    // The converter plugin doesn't load the broken one, so the indexes in both lists differ
    ASSERT_NE (_converter->dsp_preset_get_for_idx (0), nullptr);
    std::string first = _converter->dsp_preset_get_for_idx (0)->title;
    EXPECT_EQ (dspForIndex (0), first);
    EXPECT_EQ (dspForIndex (-1), "Pass-through");
    EXPECT_NE (scriptableItemSubItemForName (scriptableDspRoot (_root), first.c_str ()), nullptr);
    EXPECT_NE (scriptableItemSubItemForName (scriptableDspRoot (_root), "Pass-through"), nullptr);
}

TEST_F (ConverterPresetSelectionTests, index_without_preset_is_removed) {
    EXPECT_EQ (encoderForIndex (100), "(not set)");
    EXPECT_EQ (encoderForIndex (-1), "(not set)");
    EXPECT_EQ (dspForIndex (100), "(not set)");
    // a valid name is kept
    deadbeef->conf_set_str ("converter.encoder_preset_name", "Mine");
    EXPECT_EQ (encoderForIndex (100), "Mine");
}

TEST_F (ConverterPresetSelectionTests, only_the_first_import_changes_the_selection) {
    EXPECT_EQ (encoderForIndex (2), "Mine");
    EXPECT_EQ (dspForIndex (-1), "Pass-through");
    deadbeef->conf_set_str ("converter.encoder_preset_name", "Built-in A");
    deadbeef->conf_set_str ("converter.dsp_preset_name", "3 Last");
    importSelection ();
    EXPECT_EQ (conf ("converter.encoder_preset_name"), "Built-in A");
    EXPECT_EQ (conf ("converter.dsp_preset_name"), "3 Last");
}

TEST_F (ConverterPresetSelectionTests, nothing_is_saved_without_old_selection) {
    importSelection ();
    EXPECT_EQ (conf ("converter.encoder_preset_name"), "(not set)");
    EXPECT_EQ (conf ("converter.dsp_preset_name"), "(not set)");
}

// The selection is read with the model of the drop-down lists
TEST_F (ConverterPresetSelectionTests, long_names_are_read_completely) {
    std::string name;
    for (int i = 0; i < 60; i++) {
        name += "\xe6\x97\xa5";
    }
    deadbeef->conf_set_str (CONVERTER_ENCODER_PRESET_NAME_KEY, name.c_str ());
    scriptableModel_t *model = scriptableModelInit (scriptableModelAlloc (), deadbeef, CONVERTER_ENCODER_PRESET_NAME_KEY);
    char *active = scriptableModelGetAPI (model)->get_active_name (model);
    EXPECT_EQ (active, name);
    free (active);
    scriptableModelFree (model);
}
