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
#include <deadbeef/common.h>
#include <deadbeef/deadbeef.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <unistd.h>
#include <vector>
#include "conf.h"
#include "logger.h"
#include "plugins.h"

#ifdef __APPLE__
static const std::string kExt = ".dylib";
#else
static const std::string kExt = ".so";
#endif

/// Loads the plugins from a temporary plugin folder. The files in it are no real plugins: whether the player tries to
/// load one is seen in the log.
class MergedPluginsTests : public ::testing::Test {
protected:
    void SetUp () override {
        char folder[] = "/tmp/ddb_plugins_test_XXXXXX";
        ASSERT_NE (mkdtemp (folder), nullptr);
        _folder = folder;
        memcpy (_savedPluginDir, dbplugindir, sizeof (_savedPluginDir));
        snprintf (dbplugindir, PATH_MAX, "%s", folder);

        // other tests leave the program without a logger and settings
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
        // the first listener gets what was logged before
        ddb_log_viewer_register (logCallback, this);
        _errors.clear ();
        _info.clear ();
    }

    void TearDown () override {
        ddb_log_viewer_unregister (logCallback, this);
        if (_folder.empty ()) {
            return;
        }
        conf_remove_items ("blacklist_plugins");
        memcpy (dbplugindir, _savedPluginDir, sizeof (_savedPluginDir));
        for (const std::string &path : _files) {
            unlink (path.c_str ());
        }
        EXPECT_EQ (rmdir (_folder.c_str ()), 0);
    }

    /// Returns the full path
    std::string addFile (const std::string &name) {
        std::string path = _folder + "/" + name + kExt;
        FILE *fp = fopen (path.c_str (), "wb");
        EXPECT_NE (fp, nullptr);
        if (fp != nullptr) {
            fputs ("not a plugin", fp);
            fclose (fp);
        }
        _files.push_back (path);
        return path;
    }

    bool triedToLoad (const std::string &path) const {
        return _info.find ("loading plugin " + path + "\n") != std::string::npos;
    }

    static size_t count (const std::string &text, const std::string &part) {
        size_t n = 0;
        for (size_t pos = text.find (part); pos != std::string::npos; pos = text.find (part, pos + part.size ())) {
            n++;
        }
        return n;
    }

    std::string _errors;
    std::string _info;

private:
    static void logCallback (DB_plugin_t *plugin, uint32_t layers, const char *text, void *ctx) {
        auto self = static_cast<MergedPluginsTests *> (ctx);
        (layers == DDB_LOG_LAYER_INFO ? self->_info : self->_errors) += text;
    }

    std::string _folder;
    std::vector<std::string> _files;
    char _savedPluginDir[PATH_MAX];
};

static const std::string kMessage = "part of the program now";

TEST_F (MergedPluginsTests, test_loadAll_mergedPlugins_notLoadedAndReportedInOneMessage) {
    std::vector<std::string> merged;
    for (const char *name : { "ddb_ao", "lyrics_gtk2", "lyrics_gtk3", "mpgmad", "pltbrowser_gtk2", "pltbrowser_gtk3",
                              "shellexecui_gtk2", "shellexecui_gtk3", "converter_gtk2", "converter_gtk3",
                              "converter_gtkui", "converter_gtkui.fallback" }) {
        merged.push_back (addFile (name));
    }

    plug_load_all ();

    EXPECT_EQ (count (_errors, kMessage), 1u) << _errors;
    for (const std::string &path : merged) {
        EXPECT_FALSE (triedToLoad (path)) << path;
        EXPECT_EQ (count (_errors, path + "\n"), 1u) << path;
        EXPECT_EQ (access (path.c_str (), F_OK), 0) << path;
    }
}

TEST_F (MergedPluginsTests, test_loadAll_otherPlugins_loadedAndNotReported) {
    // similar names are not enough
    std::vector<std::string> others = { addFile ("mpgmad2"), addFile ("mpgma"), addFile ("another") };

    plug_load_all ();

    EXPECT_EQ (count (_errors, kMessage), 0u) << _errors;
    for (const std::string &path : others) {
        EXPECT_TRUE (triedToLoad (path)) << path;
    }
}

TEST_F (MergedPluginsTests, test_loadAll_pluginInHiddenSetting_notLoadedAndNotReported) {
    std::string merged = addFile ("mpgmad");
    std::string other = addFile ("another");
    conf_set_str ("blacklist_plugins", "another mpgmad");

    plug_load_all ();

    EXPECT_EQ (count (_errors, kMessage), 0u) << _errors;
    EXPECT_FALSE (triedToLoad (merged));
    EXPECT_FALSE (triedToLoad (other));
}
