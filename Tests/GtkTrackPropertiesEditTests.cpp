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

// The dialog, which passes no shown value: OK stores a value which all tracks have, also when it is unchanged

TEST(GtkTrackPropertiesEditTests, dialog_differing_values_empty_text_keeps) {
    EXPECT_FALSE (trkproperties_is_edit_stored (1, NULL, ""));
}

TEST(GtkTrackPropertiesEditTests, dialog_differing_values_typed_text_stores) {
    EXPECT_TRUE (trkproperties_is_edit_stored (1, NULL, "c"));
}

TEST(GtkTrackPropertiesEditTests, dialog_same_value_stores_any_text) {
    EXPECT_TRUE (trkproperties_is_edit_stored (0, NULL, "a"));
    EXPECT_TRUE (trkproperties_is_edit_stored (0, NULL, ""));
}
