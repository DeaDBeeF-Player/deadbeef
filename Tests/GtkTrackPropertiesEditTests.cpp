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
#include <stdlib.h>
#include <string>
#include <vector>
#include "conf.h"
#include "logger.h"
#include "playlist.h"
#include "plmeta.h"
#include "../plugins/gtkui/trkproperties_edit.h"

static const char kShownDifferingValues[] = "[Multiple Values] a; b";

// The table

TEST(GtkTrackPropertiesEditTests, table_differing_values_empty_text_keeps) {
    EXPECT_FALSE (trkproperties_is_edit_stored (1, kShownDifferingValues, ""));
}

TEST(GtkTrackPropertiesEditTests, table_differing_values_shown_text_keeps) {
    EXPECT_FALSE (trkproperties_is_edit_stored (1, kShownDifferingValues, kShownDifferingValues));
}

TEST(GtkTrackPropertiesEditTests, table_differing_values_typed_text_stores) {
    EXPECT_TRUE (trkproperties_is_edit_stored (1, kShownDifferingValues, "c"));
}

TEST(GtkTrackPropertiesEditTests, table_same_value_unchanged_keeps) {
    EXPECT_FALSE (trkproperties_is_edit_stored (0, "a", "a"));
    EXPECT_FALSE (trkproperties_is_edit_stored (0, "", ""));
}

TEST(GtkTrackPropertiesEditTests, table_same_value_cleared_stores) {
    EXPECT_TRUE (trkproperties_is_edit_stored (0, "a", ""));
}

TEST(GtkTrackPropertiesEditTests, table_same_value_changed_stores) {
    EXPECT_TRUE (trkproperties_is_edit_stored (0, "a", "b"));
}

// The dialog, which starts empty for differing values, and passes no shown value then

TEST(GtkTrackPropertiesEditTests, dialog_differing_values_empty_text_keeps) {
    EXPECT_FALSE (trkproperties_is_edit_stored (1, NULL, ""));
}

TEST(GtkTrackPropertiesEditTests, dialog_differing_values_typed_text_stores) {
    EXPECT_TRUE (trkproperties_is_edit_stored (1, NULL, "c"));
}

TEST(GtkTrackPropertiesEditTests, dialog_field_without_value_stores_any_text) {
    EXPECT_TRUE (trkproperties_is_edit_stored (0, NULL, "a"));
    EXPECT_TRUE (trkproperties_is_edit_stored (0, NULL, ""));
}

// The name of a new field

static std::string
new_field_name (const char *typed_name) {
    char *name = trkproperties_new_field_name (typed_name);
    std::string res = name ? name : "(refused)";
    free (name);
    return res;
}

TEST(GtkTrackPropertiesEditTests, new_field_ordinary_name_accepted) {
    EXPECT_EQ (new_field_name ("Mood"), "Mood");
    EXPECT_EQ (new_field_name ("MY FIELD (2)"), "MY FIELD (2)");
    EXPECT_EQ (new_field_name ("настроение"), "настроение");
}

TEST(GtkTrackPropertiesEditTests, new_field_spaces_around_name_removed) {
    EXPECT_EQ (new_field_name ("  My Mood \t"), "My Mood");
}

TEST(GtkTrackPropertiesEditTests, new_field_empty_name_refused) {
    EXPECT_EQ (new_field_name (""), "(refused)");
    EXPECT_EQ (new_field_name ("  "), "(refused)");
}

TEST(GtkTrackPropertiesEditTests, new_field_name_of_internal_field_refused) {
    EXPECT_EQ (new_field_name (":URI"), "(refused)");
    EXPECT_EQ (new_field_name (" :URI"), "(refused)");
    EXPECT_EQ (new_field_name ("_x"), "(refused)");
    EXPECT_EQ (new_field_name ("!x"), "(refused)");
}

TEST(GtkTrackPropertiesEditTests, new_field_name_which_tags_cannot_have_refused) {
    EXPECT_EQ (new_field_name ("A=B"), "(refused)");
    EXPECT_EQ (new_field_name ("a\tb"), "(refused)");
}

// The value to show and edit. An edit stores it again, so a value which all tracks have must be complete

class GtkTrackPropertiesValueTests : public ::testing::Test {
protected:
    void SetUp () override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
    }

    void TearDown () override {
        for (DB_playItem_t *it : _tracks) {
            pl_item_unref ((playItem_t *)it);
        }
        conf_free ();
        ddb_logger_free ();
    }

    void addTrack (const std::vector<std::string> &values) {
        playItem_t *it = pl_item_alloc_init ("/music/a.mp3", "stdmpg");
        for (const std::string &value : values) {
            pl_append_meta (it, "comment", value.c_str ());
        }
        _tracks.push_back ((DB_playItem_t *)it);
    }

    std::string value (bool *isMult) {
        int mult = -1;
        char *text = trkproperties_field_value ("comment", _tracks.data (), (int)_tracks.size (), &mult);
        std::string result = text;
        free (text);
        *isMult = mult != 0;
        return result;
    }

    std::vector<DB_playItem_t *> _tracks;
};

TEST_F (GtkTrackPropertiesValueTests, long_value_is_complete) {
    std::string text (20000, 'x');
    addTrack ({ text });
    bool isMult = true;
    EXPECT_TRUE (value (&isMult) == text);
    EXPECT_FALSE (isMult);
}

TEST_F (GtkTrackPropertiesValueTests, long_value_of_all_tracks_is_complete) {
    std::string text = std::string (6000, 'x') + "\n" + std::string (6000, 'y');
    addTrack ({ text });
    addTrack ({ text });
    bool isMult = true;
    EXPECT_TRUE (value (&isMult) == text);
    EXPECT_FALSE (isMult);
}

TEST_F (GtkTrackPropertiesValueTests, many_short_values_are_complete) {
    std::vector<std::string> values;
    std::string text;
    for (int i = 0; i < 4000; i++) {
        values.push_back (std::string (1, 'a' + i % 26) + std::to_string (i));
        text += (i > 0 ? "; " : "") + values.back ();
    }
    addTrack (values);
    bool isMult = true;
    EXPECT_TRUE (value (&isMult) == text);
    EXPECT_FALSE (isMult);
}

TEST_F (GtkTrackPropertiesValueTests, long_value_and_other_value_differ) {
    addTrack ({ std::string (6000, 'x') });
    addTrack ({ "short" });
    bool isMult = false;
    value (&isMult);
    EXPECT_TRUE (isMult);
}

TEST_F (GtkTrackPropertiesValueTests, short_differing_values_are_listed) {
    addTrack ({ "a", "b" });
    addTrack ({ "c" });
    bool isMult = false;
    EXPECT_EQ (value (&isMult), "a; b; c");
    EXPECT_TRUE (isMult);
}

// The dialog compares the text for each track with this, so an unchanged one isn't stored
TEST_F (GtkTrackPropertiesValueTests, value_of_one_track_is_what_all_tracks_show) {
    for (const std::vector<std::string> &values : std::vector<std::vector<std::string>> { {}, { "a" }, { "a", "b", "c" } }) {
        addTrack (values);
        bool isMult = true;
        std::string shown = value (&isMult);
        EXPECT_FALSE (isMult);
        char *text = trkproperties_track_value (_tracks[0], "comment");
        EXPECT_EQ (shown, text);
        free (text);
        pl_item_unref ((playItem_t *)_tracks[0]);
        _tracks.clear ();
    }
}

TEST_F (GtkTrackPropertiesValueTests, missing_field_is_empty) {
    addTrack ({});
    bool isMult = true;
    EXPECT_EQ (value (&isMult), "");
    EXPECT_FALSE (isMult);
}
