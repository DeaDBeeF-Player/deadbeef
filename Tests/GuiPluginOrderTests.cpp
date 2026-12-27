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
#include <deadbeef/deadbeef.h>
#include "plugins.h"
#include <string>
#include <vector>

// The names are in the order of the files in the plugin folder, which is alphabetical.
static std::vector<std::string>
loadOrder (std::vector<const char *> names, const char *selected) {
    std::vector<const char *> order (names.size () + 1);
    names.push_back (nullptr);
    int count = plug_get_gui_load_order (names.data (), selected, order.data ());
    return std::vector<std::string> (order.begin (), order.begin () + count);
}

using Names = std::vector<std::string>;

TEST (GuiPluginOrderTests, testSelectedPluginIsFirst) {
    EXPECT_EQ (loadOrder ({ "GTK2", "GTK3", "cocoaui_GTK3" }, "cocoaui_GTK3"), (Names { "cocoaui_GTK3", "GTK3", "GTK2" }));
    EXPECT_EQ (loadOrder ({ "GTK2", "GTK3", "cocoaui_GTK3" }, "GTK2"), (Names { "GTK2", "GTK3", "cocoaui_GTK3" }));
}

TEST (GuiPluginOrderTests, testMissingPluginFallsBackToGtk3ThenGtk2) {
    EXPECT_EQ (loadOrder ({ "GTK2", "GTK3" }, "cocoaui_GTK3"), (Names { "GTK3", "GTK2" }));
}

TEST (GuiPluginOrderTests, testMissingPluginAndGtk3FallsBackToGtk2) {
    EXPECT_EQ (loadOrder ({ "GTK2" }, "cocoaui_GTK3"), (Names { "GTK2" }));
}

TEST (GuiPluginOrderTests, testOtherPluginsAreLast) {
    EXPECT_EQ (loadOrder ({ "Another", "GTK2", "GTK3", "cocoaui_GTK3" }, "missing"), (Names { "GTK3", "GTK2", "Another", "cocoaui_GTK3" }));
    EXPECT_EQ (loadOrder ({ "cocoaui_windows" }, "GTK3"), (Names { "cocoaui_windows" }));
}

TEST (GuiPluginOrderTests, testNoPlugins) {
    EXPECT_EQ (loadOrder ({}, "cocoaui_GTK3"), Names {});
}
