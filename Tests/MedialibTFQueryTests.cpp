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

// The presets of the media library, stored in the setting "medialib.tfqueries"

#include <gtest/gtest.h> // before common.h, whose min and max macros break the C++ library
#include <jansson.h>
#include <string>
#include "conf.h"
#include <deadbeef/common.h>
#include "logger.h"
#include "plugins.h"
#include "../shared/scriptable/scriptable.h"
extern "C" {
#include "../plugins/medialib/scriptable_tfquery.h"
}

static const char *kProperty = "collapse_search_results";

static const char *kConfig =
    "{\"queries\":["
    "{\"name\":\"Genres\",\"items\":[\"%genre%\",\"%title%\"],\"collapse_search_results\":true},"
    "{\"name\":\"Mine\",\"items\":[\"%artist%\",\"%title%\"]},"
    "{\"name\":\"Off\",\"items\":[\"%title%\"],\"collapse_search_results\":false}"
    "]}";

class MedialibTFQueryTests : public ::testing::Test {
protected:
    DB_mediasource_t plugin = {};
    scriptableItem_t *root = nullptr;

    void SetUp() override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
        deadbeef->conf_set_str ("medialib.tfqueries", kConfig);
        root = scriptableTFQueryRootCreate ();
        ml_scriptable_init (deadbeef, &plugin, root);
    }

    void TearDown() override {
        ml_scriptable_deinit ();
        scriptableItemFree (root);
        conf_free ();
        ddb_logger_free ();
    }

    scriptableItem_t *preset (const char *name) {
        return scriptableItemSubItemForName (root, name);
    }

    bool isOn (const char *name) {
        scriptableItem_t *item = preset (name);
        EXPECT_NE (item, nullptr) << name;
        return item != nullptr && scriptableItemPropertyValueForKey (item, kProperty) != nullptr;
    }

    void setOn (const char *name, bool on) {
        scriptableItemSetPropertyValueForKey (preset (name), on ? "1" : nullptr, kProperty);
        scriptableItemSave (root);
    }

    // The value of the property in the saved preset: "true", "false", or "" without the property
    std::string saved (const char *name) {
        char buffer[20000];
        deadbeef->conf_get_str ("medialib.tfqueries", "", buffer, sizeof (buffer));
        json_t *json = json_loads (buffer, 0, NULL);
        std::string result = "no preset";
        json_t *queries = json_object_get (json, "queries");
        for (size_t i = 0; i < json_array_size (queries); i++) {
            json_t *query = json_array_get (queries, i);
            if (strcmp (json_string_value (json_object_get (query, "name")), name)) {
                continue;
            }
            json_t *value = json_object_get (query, kProperty);
            result = value == NULL ? "" : json_is_true (value) ? "true" : json_is_false (value) ? "false" : "other";
        }
        json_delete (json);
        return result;
    }

    void loadAgain () {
        EXPECT_EQ (scriptableTFQueryLoadPresets (root), 0);
    }
};

TEST_F (MedialibTFQueryTests, test_load_collapseSearchResults_onlyWhenTrue) {
    EXPECT_TRUE (isOn ("Genres"));
    EXPECT_FALSE (isOn ("Mine"));
    EXPECT_FALSE (isOn ("Off"));
}

TEST_F (MedialibTFQueryTests, test_save_collapseSearchResults_writtenOnlyWhenOn) {
    setOn ("Mine", true);

    EXPECT_EQ (saved ("Genres"), "true");
    EXPECT_EQ (saved ("Mine"), "true");
    EXPECT_EQ (saved ("Off"), "");

    setOn ("Mine", false);

    EXPECT_EQ (saved ("Mine"), "");
}

TEST_F (MedialibTFQueryTests, test_saveAndLoad_collapseSearchResults_isKept) {
    setOn ("Mine", true);
    setOn ("Genres", false);

    loadAgain ();

    EXPECT_TRUE (isOn ("Mine"));
    EXPECT_FALSE (isOn ("Genres"));
}

TEST_F (MedialibTFQueryTests, test_rename_keepsCollapseSearchResults) {
    scriptableItemSetPropertyValueForKey (preset ("Genres"), "Styles", "name");
    scriptableItemSave (root);

    EXPECT_EQ (saved ("Styles"), "true");
    loadAgain ();
    EXPECT_TRUE (isOn ("Styles"));
}

TEST_F (MedialibTFQueryTests, test_duplicate_keepsCollapseSearchResults) {
    scriptableItem_t *copy = scriptableItemClone (preset ("Genres"));
    scriptableItemSetPropertyValueForKey (copy, "Copy", "name");
    scriptableItemAddSubItem (root, copy);
    scriptableItemSave (root);

    EXPECT_EQ (saved ("Genres"), "true");
    EXPECT_EQ (saved ("Copy"), "true");
    loadAgain ();
    EXPECT_TRUE (isOn ("Copy"));
}

TEST_F (MedialibTFQueryTests, test_editedItems_keepCollapseSearchResults) {
    scriptableItem_t *item = scriptableItemChildren (preset ("Genres"));
    scriptableItemRemoveSubItem (preset ("Genres"), item);
    scriptableItemFree (item);
    scriptableItemSave (root);

    EXPECT_EQ (saved ("Genres"), "true");
}

TEST_F (MedialibTFQueryTests, test_reset_removesCollapseSearchResults) {
    EXPECT_EQ (scriptableItemReset (preset ("Genres")), 0);
    scriptableItemSave (root);

    EXPECT_FALSE (isOn ("Genres"));
    EXPECT_EQ (saved ("Genres"), "");
}
