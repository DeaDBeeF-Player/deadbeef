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

    2. Altered source versions must be plainly marked as such, and must not
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

#include <deadbeef/deadbeef.h>
#include "conf.h"
#include "logger.h"
#include "messagepump.h"
#include "playlist.h"
#include "plmeta.h"
#include "plugins.h"
#include "relocate.h"
extern "C" {
#include "undo/undomanager.h"
}
#include <stdlib.h>
#include <string>
#include <vector>
#include <gtest/gtest.h>

static std::string
relocate_uri_str (const char *uri, const char *src, const char *dst) {
    char *res = ddb_relocate_uri (uri, src, dst);
    if (res == NULL) {
        return "";
    }
    std::string out (res);
    free (res);
    return out;
}

TEST (RelocateTests, uri_basicPrefixReplacement) {
    EXPECT_EQ (
        relocate_uri_str ("/Volumes/Old/Artist/Song.flac", "/Volumes/Old", "/Volumes/New"),
        "/Volumes/New/Artist/Song.flac");
}

TEST (RelocateTests, uri_trailingSlashesNormalized) {
    EXPECT_EQ (
        relocate_uri_str ("/Volumes/Old/Artist/Song.flac", "/Volumes/Old/", "/Volumes/New/"),
        "/Volumes/New/Artist/Song.flac");
    EXPECT_EQ (
        relocate_uri_str ("/Volumes/Old/Artist/Song.flac", "/Volumes/Old///", "/Volumes/New//"),
        "/Volumes/New/Artist/Song.flac");
}

TEST (RelocateTests, uri_directoryBoundaryEnforced) {
    EXPECT_EQ (ddb_relocate_uri ("/Volumes/OldBackup/Song.flac", "/Volumes/Old", "/Volumes/New"), nullptr);
    EXPECT_EQ (ddb_relocate_uri ("/Volumes/Old2/Song.flac", "/Volumes/Old", "/Volumes/New"), nullptr);
}

TEST (RelocateTests, uri_exactPathMatch) {
    EXPECT_EQ (
        relocate_uri_str ("/Volumes/Old", "/Volumes/Old", "/Volumes/New"),
        "/Volumes/New");
}

TEST (RelocateTests, uri_rootSourceAndDestination) {
    EXPECT_EQ (
        relocate_uri_str ("/Music/Song.flac", "/", "/Volumes/New"),
        "/Volumes/New/Music/Song.flac");
    EXPECT_EQ (
        relocate_uri_str ("/Volumes/Old/Song.flac", "/Volumes/Old", "/"),
        "/Song.flac");
}

TEST (RelocateTests, uri_preservesFileAndZipSchemes) {
    EXPECT_EQ (
        relocate_uri_str ("file:///Volumes/Old/Artist/Song.flac", "/Volumes/Old", "/Volumes/New"),
        "file:///Volumes/New/Artist/Song.flac");
    EXPECT_EQ (
        relocate_uri_str ("zip:///Volumes/Old/album.zip:01.flac", "/Volumes/Old", "/Volumes/New"),
        "zip:///Volumes/New/album.zip:01.flac");
    EXPECT_EQ (
        relocate_uri_str ("zip:///Volumes/Old/album.zip:01.flac", "/Volumes/Old/album.zip", "/Volumes/New/album.zip"),
        "zip:///Volumes/New/album.zip:01.flac");
}

TEST (RelocateTests, uri_explicitSchemeInSource) {
    EXPECT_EQ (
        relocate_uri_str ("file:///Volumes/Old/Song.flac", "file:///Volumes/Old", "file:///Volumes/New"),
        "file:///Volumes/New/Song.flac");
}

TEST (RelocateTests, uri_httpUrlNotMatchedByLocalPath) {
    EXPECT_EQ (ddb_relocate_uri ("http://example.com/Volumes/Old/a.mp3", "/Volumes/Old", "/Volumes/New"), nullptr);
}

TEST (RelocateTests, uri_noOpOrInvalidInputsReturnNull) {
    EXPECT_EQ (ddb_relocate_uri ("/Volumes/Old/Song.flac", "/Volumes/Old", "/Volumes/Old"), nullptr);
    EXPECT_EQ (ddb_relocate_uri ("/Volumes/Old/Song.flac", "/Volumes/Old/", "/Volumes/Old"), nullptr);
    EXPECT_EQ (ddb_relocate_uri ("/Volumes/Old/Song.flac", "", "/Volumes/New"), nullptr);
    EXPECT_EQ (ddb_relocate_uri (NULL, "/Volumes/Old", "/Volumes/New"), nullptr);
    EXPECT_EQ (ddb_relocate_uri ("/Volumes/Old/Song.flac", NULL, "/Volumes/New"), nullptr);
    EXPECT_EQ (ddb_relocate_uri ("/Volumes/Old/Song.flac", "/Volumes/Old", NULL), nullptr);
}

namespace {

struct TestUndoState {
    ddb_undo_interface_t *iface = nullptr;
    struct ddb_undobuffer_s *last_buffer = nullptr;
    std::string last_action_name;
    int action_count = 0;

    void clear () {
        if (last_buffer != nullptr && iface != nullptr) {
            iface->free_buffer (last_buffer);
        }
        last_buffer = nullptr;
        last_action_name.clear ();
        action_count = 0;
    }
};

TestUndoState g_undo_state;

void
_test_undo_init (ddb_undo_interface_t *iface) {
    g_undo_state.iface = iface;
}

int
_test_undo_process_action (struct ddb_undobuffer_s *undobuffer, const char *action_name) {
    if (g_undo_state.last_buffer != nullptr && g_undo_state.iface != nullptr) {
        g_undo_state.iface->free_buffer (g_undo_state.last_buffer);
    }
    g_undo_state.last_buffer = undobuffer;
    g_undo_state.last_action_name = action_name != nullptr ? action_name : "";
    g_undo_state.action_count++;
    return 0;
}

ddb_undo_hooks_t g_test_undo_hooks = {
    ._size = sizeof (ddb_undo_hooks_t),
    .initialize = _test_undo_init,
    .process_action = _test_undo_process_action,
};

} // namespace

class RelocatePlaylistTests : public ::testing::Test {
protected:
    DB_functions_t *api = nullptr;
    int initial_count = 0;

    void SetUp () override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
        messagepump_init ();
        ddb_undomanager_shared_init (NULL);
        api = plug_get_api ();
        g_undo_state.clear ();
        api->register_for_undo (&g_test_undo_hooks);
        // plt_remove never removes the last remaining playlist; keep a baseline playlist
        if (api->plt_get_count () == 0) {
            api->plt_add (0, "Baseline");
        }
        initial_count = api->plt_get_count ();
    }

    void TearDown () override {
        g_undo_state.clear ();
        while (api->plt_get_count () > initial_count) {
            int count = api->plt_get_count ();
            api->plt_remove (count - 1);
            if (api->plt_get_count () == count) {
                break;
            }
        }
        if (ddb_undomanager_shared () != NULL) {
            ddb_undomanager_free (ddb_undomanager_shared ());
        }
        messagepump_free ();
    }

    ddb_playlist_t *addPlaylistWithURIs (const char *title, const std::vector<const char *> &uris, int *out_idx = nullptr) {
        int idx = api->plt_add (api->plt_get_count (), title);
        if (out_idx != nullptr) {
            *out_idx = idx;
        }
        ddb_playlist_t *plt = api->plt_get_for_idx (idx);
        ddb_playItem_t *after = nullptr;
        for (const char *uri : uris) {
            ddb_playItem_t *it = api->pl_item_alloc_init (uri, "fakein");
            api->plt_insert_item (plt, after, it);
            if (after != nullptr) {
                api->pl_item_unref (after);
            }
            after = it;
        }
        if (after != nullptr) {
            api->pl_item_unref (after);
        }
        return plt;
    }

    std::string getItemURI (ddb_playlist_t *plt, int index) {
        ddb_playItem_t *it = api->plt_get_item_for_idx (plt, index, PL_MAIN);
        if (it == nullptr) {
            return "";
        }
        const char *uri = api->pl_find_meta_raw (it, ":URI");
        std::string res = uri != nullptr ? uri : "";
        api->pl_item_unref (it);
        return res;
    }
};

TEST_F (RelocatePlaylistTests, activePlaylistOnly_updatesOnlyCurrentPlaylist) {
    int idx1 = 0;
    ddb_playlist_t *plt1 = addPlaylistWithURIs ("P1", {
        "/Volumes/Old/a.flac",
        "/Volumes/Other/b.flac",
        "zip:///Volumes/Old/c.zip:01.flac",
    }, &idx1);
    ddb_playlist_t *plt2 = addPlaylistWithURIs ("P2", {
        "/Volumes/Old/d.flac",
    });
    api->plt_set_curr_idx (idx1);
    // Drain any undo operations from playlist setup
    api->undo_process ();
    g_undo_state.clear ();

    ddb_relocate_result_t res = ddb_relocate_playlists (
        api,
        g_undo_state.iface,
        "/Volumes/Old",
        "/Volumes/New",
        DDB_RELOCATE_SCOPE_ACTIVE_PLAYLIST);

    EXPECT_EQ (res.modified_tracks, 2u);
    EXPECT_EQ (res.modified_playlists, 1u);
    EXPECT_EQ (getItemURI (plt1, 0), "/Volumes/New/a.flac");
    EXPECT_EQ (getItemURI (plt1, 1), "/Volumes/Other/b.flac");
    EXPECT_EQ (getItemURI (plt1, 2), "zip:///Volumes/New/c.zip:01.flac");
    EXPECT_EQ (getItemURI (plt2, 0), "/Volumes/Old/d.flac");

    api->plt_unref (plt1);
    api->plt_unref (plt2);
}

TEST_F (RelocatePlaylistTests, allPlaylists_updatesAcrossAllPlaylists) {
    int idx1 = 0;
    ddb_playlist_t *plt1 = addPlaylistWithURIs ("P1", {
        "/Volumes/Old/a.flac",
    }, &idx1);
    ddb_playlist_t *plt2 = addPlaylistWithURIs ("P2", {
        "/Volumes/Other/b.flac",
    });
    ddb_playlist_t *plt3 = addPlaylistWithURIs ("P3", {
        "/Volumes/Old/c.flac",
        "file:///Volumes/Old/d.flac",
    });
    api->plt_set_curr_idx (idx1);
    api->undo_process ();
    g_undo_state.clear ();

    ddb_relocate_result_t res = ddb_relocate_playlists (
        api,
        g_undo_state.iface,
        "/Volumes/Old/",
        "/Volumes/New/",
        DDB_RELOCATE_SCOPE_ALL_PLAYLISTS);

    EXPECT_EQ (res.modified_tracks, 3u);
    EXPECT_EQ (res.modified_playlists, 2u);
    EXPECT_EQ (getItemURI (plt1, 0), "/Volumes/New/a.flac");
    EXPECT_EQ (getItemURI (plt2, 0), "/Volumes/Other/b.flac");
    EXPECT_EQ (getItemURI (plt3, 0), "/Volumes/New/c.flac");
    EXPECT_EQ (getItemURI (plt3, 1), "file:///Volumes/New/d.flac");

    api->plt_unref (plt1);
    api->plt_unref (plt2);
    api->plt_unref (plt3);
}

TEST_F (RelocatePlaylistTests, noMatches_registersNoUndoAction) {
    int idx = 0;
    ddb_playlist_t *plt = addPlaylistWithURIs ("P1", {
        "/Volumes/Other/a.flac",
    }, &idx);
    api->plt_set_curr_idx (idx);
    api->undo_process ();
    g_undo_state.clear ();

    ddb_relocate_result_t res = ddb_relocate_playlists (
        api,
        g_undo_state.iface,
        "/Volumes/Old",
        "/Volumes/New",
        DDB_RELOCATE_SCOPE_ALL_PLAYLISTS);

    EXPECT_EQ (res.modified_tracks, 0u);
    EXPECT_EQ (res.modified_playlists, 0u);
    EXPECT_EQ (g_undo_state.action_count, 0);
    EXPECT_EQ (g_undo_state.last_buffer, nullptr);

    api->plt_unref (plt);
}

TEST_F (RelocatePlaylistTests, undoAndRedo_restoresAndReappliesURIs) {
    int idx1 = 0;
    ddb_playlist_t *plt1 = addPlaylistWithURIs ("P1", {
        "/Volumes/Old/a.flac",
    }, &idx1);
    ddb_playlist_t *plt2 = addPlaylistWithURIs ("P2", {
        "/Volumes/Old/b.flac",
    });
    api->plt_set_curr_idx (idx1);
    api->undo_process ();
    g_undo_state.clear ();

    ddb_relocate_result_t res = ddb_relocate_playlists (
        api,
        g_undo_state.iface,
        "/Volumes/Old",
        "/Volumes/New",
        DDB_RELOCATE_SCOPE_ALL_PLAYLISTS);

    ASSERT_EQ (res.modified_tracks, 2u);
    ASSERT_EQ (g_undo_state.action_count, 1);
    ASSERT_NE (g_undo_state.last_buffer, nullptr);
    EXPECT_EQ (g_undo_state.last_action_name, "Relocate");

    // Undo
    struct ddb_undobuffer_s *undo_buf = g_undo_state.last_buffer;
    g_undo_state.last_buffer = nullptr;
    g_undo_state.iface->execute_buffer (undo_buf);
    g_undo_state.iface->free_buffer (undo_buf);
    api->undo_process ();

    EXPECT_EQ (getItemURI (plt1, 0), "/Volumes/Old/a.flac");
    EXPECT_EQ (getItemURI (plt2, 0), "/Volumes/Old/b.flac");
    ASSERT_NE (g_undo_state.last_buffer, nullptr);
    EXPECT_EQ (g_undo_state.last_action_name, "Relocate");

    // Redo
    struct ddb_undobuffer_s *redo_buf = g_undo_state.last_buffer;
    g_undo_state.last_buffer = nullptr;
    g_undo_state.iface->execute_buffer (redo_buf);
    g_undo_state.iface->free_buffer (redo_buf);
    api->undo_process ();

    EXPECT_EQ (getItemURI (plt1, 0), "/Volumes/New/a.flac");
    EXPECT_EQ (getItemURI (plt2, 0), "/Volumes/New/b.flac");
    ASSERT_NE (g_undo_state.last_buffer, nullptr);

    api->plt_unref (plt1);
    api->plt_unref (plt2);
}
