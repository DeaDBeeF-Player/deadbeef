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

#include <stdlib.h>
#include <string.h>
#include <string>
#include <gtest/gtest.h>
#include "actiontitle.h"

// Has the same texts as the translations: the names of the title one by one, with their "\/"
static const char *
_localize (const char *text) {
    if (!strcmp (text, "")) {
        return "Header of the translations";
    }
    if (!strcmp (text, "View")) {
        return "Ansicht";
    }
    if (!strcmp (text, "Show\\/Hide Menu")) {
        return "Menü anzeigen\\/verstecken";
    }
    return text;
}

static std::string
display_name (const char *name, size_t len) {
    char *text = action_title_copy_display_name (name, len, _localize);
    std::string result (text);
    free (text);
    return result;
}

TEST (ActionTitleTests, displayName_escapedSlash_translated) {
    const char *name = "Show\\/Hide Menu";
    EXPECT_EQ (display_name (name, strlen (name)), "Menü anzeigen/verstecken");
}

TEST (ActionTitleTests, displayName_firstNameOfTitle_translated) {
    EXPECT_EQ (display_name ("View/Show\\/Hide Menu", 4), "Ansicht");
}

TEST (ActionTitleTests, displayName_noTranslation_unescapedOriginal) {
    const char *name = "Start\\/Stop My Plugin";
    EXPECT_EQ (display_name (name, strlen (name)), "Start/Stop My Plugin");
}

TEST (ActionTitleTests, displayName_otherBackslash_kept) {
    const char *name = "C:\\Music\\";
    EXPECT_EQ (display_name (name, strlen (name)), name);
}

TEST (ActionTitleTests, displayName_empty_notLookedUp) {
    EXPECT_EQ (display_name ("", 0), "");
}

TEST (ActionTitleTests, findSeparator_plainSlash_found) {
    const char *title = "File/Add File(s)";
    EXPECT_EQ (action_title_find_separator (title), title + 4);
}

TEST (ActionTitleTests, findSeparator_escapedSlashBeforeSeparator_skipsEscaped) {
    const char *title = "Show\\/Hide/Menu";
    EXPECT_EQ (action_title_find_separator (title), title + 10);
}

TEST (ActionTitleTests, findSeparator_onlyEscapedSlash_null) {
    EXPECT_EQ (action_title_find_separator ("Play\\/Pause"), nullptr);
}

TEST (ActionTitleTests, findSeparator_leadingSlash_found) {
    const char *title = "/Name";
    EXPECT_EQ (action_title_find_separator (title), title);
}
