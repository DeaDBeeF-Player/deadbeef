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

#include <dlfcn.h>
#include <gtest/gtest.h>
#include <deadbeef/deadbeef.h>
#include <string>
#include <vector>
#include "conf.h"
#include "logger.h"
#include "plugins.h"

using Names = std::vector<std::string>;

/// The names of the plugins which were disconnected, so the order of the list of plugins
static Names disconnected;

template <int N>
static int
disconnectPlugin (void) {
    disconnected.push_back (std::to_string (N));
    return 0;
}

/// A fake plugin. The number N makes it different from the other ones; `version` is the minor version.
template <int N>
static DB_plugin_t *
fakePlugin () {
    static DB_plugin_t plugin;
    static std::string id = "replace_test_" + std::to_string (N);
    plugin.api_vmajor = DB_API_VERSION_MAJOR;
    plugin.api_vminor = DB_API_VERSION_MINOR;
    plugin.type = DB_PLUGIN_MISC;
    plugin.version_major = 1;
    plugin.id = id.c_str ();
    plugin.name = id.c_str ();
    plugin.disconnect = disconnectPlugin<N>;
    return &plugin;
}

template <int N, int version>
static DB_plugin_t *
loadPlugin (DB_functions_t *api) {
    // the same plugin in a different file, with a different version
    static DB_plugin_t plugin;
    plugin = *fakePlugin<N> ();
    plugin.version_minor = version;
    return &plugin;
}

/// Loads plugins into an empty list. The program's own plugins are loaded again after each test.
class PluginReplaceTests : public ::testing::Test {
protected:
    void SetUp () override {
        // other tests leave the program without a logger and settings
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
        plug_unload_all (NULL);
    }

    void TearDown () override {
        plug_unload_all (NULL);
        ASSERT_EQ (plug_load_all (), 0);
    }

    /// A plugin from a file has a handle, which is closed when the plugin is unloaded
    static int add (DB_plugin_t *(*load)(DB_functions_t *)) {
        void *handle = dlopen (NULL, RTLD_NOW);
        int res = plug_init_plugin (load, handle);
        if (res < 0) {
            dlclose (handle);
        }
        return res;
    }

    static Names list () {
        disconnected.clear ();
        plug_disconnect_all ();
        return disconnected;
    }

    static void addThree () {
        add (loadPlugin<1, 0>);
        add (loadPlugin<2, 0>);
        add (loadPlugin<3, 0>);
    }
};

// A new plugin is appended at the end of the list, which shows that the end is known after the replacement

TEST_F (PluginReplaceTests, test_newerCopyOfFirstPlugin_replacesItAtTheEnd) {
    addThree ();
    EXPECT_EQ (add (loadPlugin<1, 1>), 0);
    add (loadPlugin<4, 0>);
    EXPECT_EQ (list (), (Names { "2", "3", "1", "4" }));
}

TEST_F (PluginReplaceTests, test_newerCopyOfMiddlePlugin_replacesItAtTheEnd) {
    addThree ();
    EXPECT_EQ (add (loadPlugin<2, 1>), 0);
    add (loadPlugin<4, 0>);
    EXPECT_EQ (list (), (Names { "1", "3", "2", "4" }));
}

TEST_F (PluginReplaceTests, test_newerCopyOfLastPlugin_replacesItAndNextOneIsAppended) {
    addThree ();
    EXPECT_EQ (add (loadPlugin<3, 1>), 0);
    add (loadPlugin<4, 0>);
    EXPECT_EQ (list (), (Names { "1", "2", "3", "4" }));
}

TEST_F (PluginReplaceTests, test_newerCopyOfOnlyPlugin_replacesItAndNextOneIsAppended) {
    add (loadPlugin<1, 0>);
    EXPECT_EQ (add (loadPlugin<1, 1>), 0);
    add (loadPlugin<4, 0>);
    EXPECT_EQ (list (), (Names { "1", "4" }));
}

TEST_F (PluginReplaceTests, test_olderCopyAfterNewerOne_isIgnored) {
    add (loadPlugin<1, 1>);
    add (loadPlugin<2, 0>);
    EXPECT_EQ (add (loadPlugin<1, 0>), -1);
    add (loadPlugin<4, 0>);
    EXPECT_EQ (list (), (Names { "1", "2", "4" }));
}

TEST_F (PluginReplaceTests, test_newerCopyOfPluginWhichIsPartOfTheProgram_replacesIt) {
    ASSERT_EQ (plug_init_plugin (loadPlugin<1, 0>, NULL), 0);
    EXPECT_EQ (add (loadPlugin<1, 1>), 0);
    EXPECT_EQ (list (), (Names { "1" }));
}

#ifdef __linux__
TEST_F (PluginReplaceTests, test_newerCopy_closesTheOldFileOnce) {
    // a library which nothing else in this program uses
    const char *library = "libanl.so.1";
    ASSERT_EQ (dlopen (library, RTLD_NOW | RTLD_NOLOAD), nullptr);
    void *ours = dlopen (library, RTLD_NOW);
    ASSERT_NE (ours, nullptr);
    void *plugins = dlopen (library, RTLD_NOW);

    ASSERT_EQ (plug_init_plugin (loadPlugin<1, 0>, plugins), 0);
    EXPECT_EQ (add (loadPlugin<1, 1>), 0);

    // our own handle keeps it open
    void *open = dlopen (library, RTLD_NOW | RTLD_NOLOAD);
    EXPECT_NE (open, nullptr);
    if (open != nullptr) {
        dlclose (open);
        dlclose (ours);
    }
}
#endif
