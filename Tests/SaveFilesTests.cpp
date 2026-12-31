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

// How the player saves its files (settings, playlists, presets, tags): a symbolic link stays a link, and its file gets the
// new content; and when the new file can't be written, the old one stays, the error is reported, and nothing is left behind.

// (the headers of the player define macros "min" and "max", so they come last)
#include <atomic>
#include <thread>
#include "SaveFiles.h"
#include "junklib.h"
#include "playlist.h"
#include "plmeta.h"
#include "pltmeta.h"
#include "../plugins/m3u/m3u.h"
#include "../shared/scriptable/scriptable.h"
#include "../shared/scriptable/scriptable_dsp.h"
#include "../shared/scriptable/scriptable_encoder.h"
extern "C" {
#include "../shared/eqpreset.h"
#include "../shared/platformfile.h"
}

extern "C" int
streamer_dsp_chain_save_internal (const char *fname, struct ddb_dsp_context_s *chain);

// MARK: - The file of a link

class ResolveLinkTests : public SaveFilesTests {
protected:
    std::string resolve (const std::string &name) {
        char out[PATH_MAX] = "unchanged";
        int res = platform_resolve_link (path (name).c_str (), out, sizeof (out));
        EXPECT_EQ (res, *out ? 0 : -1);
        const std::string start = path ("");
        return !strncmp (out, start.c_str (), start.size ()) ? out + start.size () : out;
    }
};

TEST_F (ResolveLinkTests, normal_and_new_file_stay) {
    write ("conf/file", "");
    EXPECT_EQ (resolve ("conf/file"), "conf/file");
    EXPECT_EQ (resolve ("conf/new"), "conf/new");
}

TEST_F (ResolveLinkTests, links_are_followed) {
    write ("other/file", "");
    link (path ("other/file"), "conf/absolute");
    link ("../other/file", "conf/relative");
    link ("absolute", "conf/link_to_link");
    link ("../conf/relative", "other/from_other_folder");
    EXPECT_EQ (resolve ("conf/absolute"), "other/file");
    EXPECT_EQ (resolve ("conf/relative"), "conf/../other/file");
    EXPECT_EQ (resolve ("conf/link_to_link"), "other/file");
    EXPECT_EQ (resolve ("other/from_other_folder"), "other/../conf/../other/file");
}

TEST_F (ResolveLinkTests, linked_folder_stays) {
    link ("other", "folder");
    write ("other/file", "");
    link ("file", "other/link");
    EXPECT_EQ (resolve ("folder/file"), "folder/file");
    EXPECT_EQ (resolve ("folder/link"), "folder/file");
}

TEST_F (ResolveLinkTests, file_of_the_link_does_not_exist_is_found) {
    link ("../other/new", "conf/link");
    EXPECT_EQ (resolve ("conf/link"), "conf/../other/new");
}

TEST_F (ResolveLinkTests, link_relative_to_the_current_folder) {
    char current[PATH_MAX];
    ASSERT_NE (getcwd (current, sizeof (current)), nullptr);
    ASSERT_EQ (chdir (path ("conf").c_str ()), 0);
    link ("file", "conf/link");
    char out[PATH_MAX];
    EXPECT_EQ (platform_resolve_link ("link", out, sizeof (out)), 0);
    EXPECT_STREQ (out, "file");
    EXPECT_EQ (chdir (current), 0);
}

TEST_F (ResolveLinkTests, loop_fails) {
    link ("b", "conf/a");
    link ("a", "conf/b");
    link ("self", "conf/self");
    EXPECT_EQ (resolve ("conf/a"), "");
    EXPECT_EQ (resolve ("conf/self"), "");
}

TEST_F (ResolveLinkTests, buffer_too_small_fails) {
    link ("file", "conf/link");
    const std::string expected = path ("conf/file");
    char out[PATH_MAX];
    EXPECT_EQ (platform_resolve_link (path ("conf/link").c_str (), out, expected.size () + 1), 0);
    EXPECT_EQ (out, expected);
    EXPECT_EQ (platform_resolve_link (path ("conf/link").c_str (), out, expected.size ()), -1);
    EXPECT_STREQ (out, "");
    EXPECT_EQ (platform_resolve_link (path ("conf/file").c_str (), out, expected.size ()), -1);
    EXPECT_STREQ (out, "");
}

// MARK: - Tags

class SaveTagsTests : public SaveFilesTests {
protected:
    int writeTitle (const std::string &name, const char *title) {
        playItem_t *it = pl_item_alloc_init (path (name).c_str (), "stdmpg");
        pl_add_meta (it, "title", title);
        int res = junk_rewrite_tags (it, JUNK_WRITE_ID3V2, 4, NULL);
        pl_item_unref (it);
        return res;
    }
};

TEST_F (SaveTagsTests, links_stay_and_their_file_gets_the_tags) {
    const std::string audio (2000, 'a');
    link (path ("other/song.mp3"), "conf/absolute.mp3");
    link ("../other/song.mp3", "conf/relative.mp3");
    link ("relative.mp3", "conf/link_to_link.mp3");
    for (const std::string name : { "absolute", "relative", "link_to_link" }) {
        SCOPED_TRACE (name);
        write ("other/song.mp3", audio);
        const std::string target = linkTarget ("conf/" + name + ".mp3");
        EXPECT_EQ (writeTitle ("conf/" + name + ".mp3", ("title_" + name).c_str ()), 0);
        EXPECT_EQ (linkTarget ("conf/" + name + ".mp3"), target);
        const std::string data = read ("other/song.mp3");
        EXPECT_EQ (data.compare (0, 3, "ID3"), 0);
        EXPECT_NE (data.find ("title_" + name), std::string::npos);
        EXPECT_EQ (files ("other"), Strings ({ "song.mp3" }));
    }
}

// MARK: - Settings

class SaveSettingsTests : public SaveFilesTests {
protected:
    void SetUp () override {
        SaveFilesTests::SetUp ();
        conf_enable_saving (1);
        conf_set_str ("test.key", "value");
        conf_set_str ("test.secret.key", "password");
    }

    void TearDown () override {
        conf_enable_saving (0);
        SaveFilesTests::TearDown ();
    }
};

TEST_F (SaveSettingsTests, links_stay_and_their_files_are_written) {
    write ("other/config", "old");
    write ("other/secrets", "old");
    link (path ("other/config"), "conf/config");
    link ("../other/secrets", "conf/secrets");
    EXPECT_EQ (conf_save (), 0);
    EXPECT_EQ (linkTarget ("conf/config"), path ("other/config"));
    EXPECT_EQ (linkTarget ("conf/secrets"), "../other/secrets");
    EXPECT_EQ (read ("other/config"), "test.key value\n");
    EXPECT_EQ (read ("other/secrets"), "test.secret.key password\n");
    EXPECT_EQ (mode ("other/config"), 0600);
    EXPECT_EQ (mode ("other/secrets"), 0600);
}

TEST_F (SaveSettingsTests, file_of_the_link_does_not_exist_is_created) {
    link ("../other/config", "conf/config");
    EXPECT_EQ (conf_save (), 0);
    EXPECT_EQ (linkTarget ("conf/config"), "../other/config");
    EXPECT_EQ (read ("other/config"), "test.key value\n");
}

// The folder may be on a disk which isn't connected now: the link must not be lost
TEST_F (SaveSettingsTests, folder_of_the_linked_file_does_not_exist_fails_and_keeps_the_link) {
    link ("../missing/config", "conf/config");
    EXPECT_EQ (conf_save (), -1);
    EXPECT_EQ (linkTarget ("conf/config"), "../missing/config");

    // and the settings are written as soon as it's there
    ASSERT_EQ (mkdir (path ("missing").c_str (), 0755), 0);
    EXPECT_EQ (conf_save (), 0);
    EXPECT_EQ (read ("missing/config"), "test.key value\n");
}

TEST_F (SaveSettingsTests, loop_of_links_fails) {
    link ("config", "conf/config");
    EXPECT_EQ (conf_save (), -1);
    EXPECT_EQ (linkTarget ("conf/config"), "config");
}

TEST_F (SaveSettingsTests, full_disk_keeps_old_files_and_leaves_no_others) {
    write ("conf/config", "old");
    write ("conf/secrets", "old");
    EXPECT_EQ (onFullDisk (conf_save), -1);
    EXPECT_EQ (read ("conf/config"), "old");
    EXPECT_EQ (read ("conf/secrets"), "old");
    EXPECT_EQ (files ("conf"), Strings ({ "config", "playlists", "presets", "secrets" }));
    EXPECT_EQ (conf_save (), 0);
    EXPECT_EQ (read ("conf/config"), "test.key value\n");
}

TEST_F (SaveSettingsTests, failed_rename_leaves_no_file_with_passwords) {
    ASSERT_EQ (mkdir (path ("conf/secrets").c_str (), 0755), 0); // a file can't replace it
    EXPECT_EQ (conf_save (), -1);
    EXPECT_EQ (read ("conf/secrets.tmp"), "(no file)");
}

// Another name of the old temporary file shows what is written into it
TEST_F (SaveSettingsTests, old_temporary_files_which_others_can_read_are_not_used) {
    for (const std::string name : { "config", "secrets" }) {
        write ("conf/" + name + ".tmp", "");
        ASSERT_EQ (chmod (path ("conf/" + name + ".tmp").c_str (), 0666), 0);
        ASSERT_EQ (::link (path ("conf/" + name + ".tmp").c_str (), path ("other/" + name).c_str ()), 0);
    }
    EXPECT_EQ (conf_save (), 0);
    EXPECT_EQ (read ("other/config"), "");
    EXPECT_EQ (read ("other/secrets"), "");
    EXPECT_EQ (read ("conf/secrets"), "test.secret.key password\n");
    EXPECT_EQ (mode ("conf/config"), 0600);
    EXPECT_EQ (mode ("conf/secrets"), 0600);
}

TEST_F (SaveSettingsTests, files_are_private_while_they_are_written) {
    const std::string value (20000000, 'v');
    conf_set_str ("test.key", value.c_str ());
    conf_set_str ("test.secret.key", value.c_str ());

    std::atomic<bool> stop (false);
    int seen[2] = { 0, 0 };
    int seenPublic[2] = { 0, 0 };
    std::thread observer ([&] {
        const std::string names[2] = { path ("conf/config.tmp"), path ("conf/secrets.tmp") };
        while (!stop) {
            for (int i = 0; i < 2; i++) {
                struct stat st;
                if (stat (names[i].c_str (), &st) == 0) {
                    seen[i]++;
                    seenPublic[i] += (st.st_mode & 077) != 0;
                }
            }
        }
    });
    mode_t oldMask = umask (0);
    for (int i = 0; i < 5; i++) {
        conf_set_int ("test.number", i); // something to save
        EXPECT_EQ (conf_save (), 0);
    }
    umask (oldMask);
    stop = true;
    observer.join ();
    EXPECT_GT (seen[0], 0);
    EXPECT_GT (seen[1], 0);
    EXPECT_EQ (seenPublic[0], 0);
    EXPECT_EQ (seenPublic[1], 0);
}

// MARK: - DSP chain and presets

static ddb_dsp_context_t *
fakeDspOpen (void);

static void
fakeDspClose (ddb_dsp_context_t *ctx) {
    free (ctx);
}

static int
fakeDspNumParams (void) {
    return 19;
}

static void
fakeDspGetParam (ddb_dsp_context_t *ctx, int p, char *str, int len) {
    snprintf (str, len, "%d", p);
}

static DB_dsp_t fakeDsp;

static ddb_dsp_context_t *
fakeDspOpen (void) {
    ddb_dsp_context_t *ctx = (ddb_dsp_context_t *)calloc (1, sizeof (ddb_dsp_context_t));
    ctx->plugin = &fakeDsp;
    ctx->enabled = 1;
    return ctx;
}

class SavePresetsTests : public SaveFilesTests {
protected:
    void SetUp () override {
        SaveFilesTests::SetUp ();
        fakeDsp.plugin.id = "supereq"; // which is the one with presets of its own
        fakeDsp.open = fakeDspOpen;
        fakeDsp.close = fakeDspClose;
        fakeDsp.num_params = fakeDspNumParams;
        fakeDsp.get_param = fakeDspGetParam;
        _chain = fakeDspOpen ();
        for (int i = 0; i < 19; i++) {
            _params += "\t" + std::to_string (i) + "\n";
        }
    }

    void TearDown () override {
        free (_chain);
        _chain = nullptr;
        SaveFilesTests::TearDown ();
    }

    static ddb_dsp_context_t *chain (void) {
        return _chain;
    }

    static ddb_dsp_context_t *noChain (void) {
        return nullptr;
    }

    std::string _params;
    static ddb_dsp_context_t *_chain;
};

ddb_dsp_context_t *SavePresetsTests::_chain;

TEST_F (SavePresetsTests, dsp_chain) {
    ASSERT_EQ (rmdir (path ("conf/playlists").c_str ()), 0);
    removeFolder (path ("conf/presets"));
    expectSafeSaving ("conf/dspconfig", "supereq 1 {\n" + _params + "}\n", [&] {
        return streamer_dsp_chain_save_internal (path ("conf/dspconfig").c_str (), _chain);
    });
}

TEST_F (SavePresetsTests, dsp_preset_of_the_core) {
    expectSafeSaving ("conf/presets/dsp/Test.txt", "supereq {\n" + _params + "}\n", [&] {
        return deadbeef->dsp_preset_save (path ("conf/presets/dsp/Test.txt").c_str (), _chain);
    });
}

TEST_F (SavePresetsTests, dsp_preset_of_the_list) {
    scriptableDspInit (deadbeef);
    write ("conf/presets/dsp/Test.txt", "missing_plugin {\n\t42\n}\n");
    scriptableItem_t *root = scriptableItemAlloc ();
    scriptableDspLoadPresets (root);
    scriptableItem_t *preset = scriptableItemSubItemForName (scriptableDspRoot (root), "Test");
    ASSERT_NE (preset, nullptr);
    expectSafeSaving ("conf/presets/dsp/Test.txt", "missing_plugin {\n\t42\n}\n", [&] {
        return scriptableItemSave (preset);
    });
    scriptableItemFree (root);
}

TEST_F (SavePresetsTests, encoder_preset_of_the_list) {
    const std::string text = "title Test\next foo\nencoder cp %i %o\nmethod 0\nid3v2_version 0\ntag_id3v2 0\ntag_id3v1 0\n"
        "tag_apev2 0\ntag_flac 0\ntag_oggvorbis 0\ntag_mp4 0\n";
    scriptableEncoderInit (deadbeef);
    write ("conf/presets/encoders/Test.txt", text);
    scriptableItem_t *root = scriptableItemAlloc ();
    scriptableEncoderLoadPresets (root);
    scriptableItem_t *preset = scriptableItemSubItemForName (scriptableEncoderRoot (root), "Test");
    ASSERT_NE (preset, nullptr);
    expectSafeSaving ("conf/presets/encoders/Test.txt", text, [&] {
        return scriptableItemSave (preset);
    });
    scriptableItemFree (root);
}

TEST_F (SavePresetsTests, equalizer_preset) {
    std::string expected;
    for (int i = 0; i < 19; i++) {
        // the preamp, which is the first parameter, is the last line
        expected += std::to_string ((i + 1) % 19) + ".000000\n";
    }
    DB_functions_t api = *deadbeef;
    api.streamer_get_dsp_chain = chain;
    deadbeef = &api;
    expectSafeSaving ("conf/presets/dsp/Test.ddbeq", expected, [&] {
        return eq_preset_save (path ("conf/presets/dsp/Test.ddbeq").c_str ());
    });
    deadbeef = _savedApi;
}

TEST_F (SavePresetsTests, equalizer_params_are_counted_from_the_first_one) {
    DB_functions_t api = *deadbeef;
    api.streamer_get_dsp_chain = chain;
    deadbeef = &api;
    float values[4] = { -1, -1, -1, -1 };
    EXPECT_EQ (eq_get_params (16, 3, values), 0);
    EXPECT_EQ (values[0], 16);
    EXPECT_EQ (values[2], 18);
    EXPECT_EQ (values[3], -1);
    deadbeef = _savedApi;
}

// It would be an empty file, which can't be loaded
TEST_F (SavePresetsTests, equalizer_preset_without_equalizer_fails_and_keeps_file) {
    write ("other/Test.ddbeq", "old");
    DB_functions_t api = *deadbeef;
    api.streamer_get_dsp_chain = noChain;
    deadbeef = &api;
    EXPECT_EQ (eq_preset_save (path ("other/Test.ddbeq").c_str ()), -1);
    deadbeef = _savedApi;
    EXPECT_EQ (read ("other/Test.ddbeq"), "old");
}

// MARK: - Playlists

// Adds tracks to the playlist, "/music/0.mp3" and so on
static void addTracks (playlist_t *plt, int count) {
    plt->undo_enabled = 0; // there's no undo manager here
    playItem_t *after = NULL;
    for (int i = 0; i < count; i++) {
        playItem_t *it = pl_item_alloc_init (("/music/" + std::to_string (i) + ".mp3").c_str (), "stdmpg");
        pl_add_meta (it, "title", "title");
        after = plt_insert_item (plt, after, it);
        pl_item_unref (it);
    }
}

class SavePlaylistTests : public SaveFilesTests {
protected:
    void SetUp () override {
        SaveFilesTests::SetUp ();
        m3u_load (deadbeef);
        _plt = plt_alloc ("test");
    }

    void TearDown () override {
        plt_unref (_plt);
        SaveFilesTests::TearDown ();
    }

    int save (const std::string &name) {
        return plt_save (_plt, NULL, NULL, path (name).c_str (), NULL, NULL, NULL);
    }

    playlist_t *_plt;
};

TEST_F (SavePlaylistTests, dbpl) {
    addTracks (_plt, 2);
    uint8_t *buffer;
    ssize_t size = plt_save_to_buffer (_plt, &buffer);
    ASSERT_GT (size, 0);
    expectSafeSaving ("conf/playlists/test.dbpl", std::string ((char *)buffer, size), [&] {
        return save ("conf/playlists/test.dbpl");
    });
    free (buffer);
}

// The short file is written when it's closed, a part of the long one earlier
TEST_F (SavePlaylistTests, m3u_and_pls) {
    DB_playlist_t *plugin = (DB_playlist_t *)m3u_load (deadbeef);
    for (int count : { 2, 1000 }) {
        plt_clear (_plt);
        addTracks (_plt, count);
        ddb_playItem_t *first = deadbeef->plt_get_first ((ddb_playlist_t *)_plt, PL_MAIN);
        ddb_playItem_t *last = deadbeef->plt_get_last ((ddb_playlist_t *)_plt, PL_MAIN);
        std::string m3u = "#EXTM3U\n";
        std::string pls = "[playlist]\nNumberOfEntries=" + std::to_string (count) + "\n";
        for (int i = 0; i < count; i++) {
            const std::string file = "/music/" + std::to_string (i) + ".mp3\n";
            m3u += "#EXTINF:-1,title\n" + file; // the duration isn't known
            pls += "File" + std::to_string (i + 1) + "=" + file;
        }
        for (const char *ext : { "m3u", "m3u8", "pls" }) {
            SCOPED_TRACE (std::string (ext) + " " + std::to_string (count));
            const std::string name = std::string ("conf/playlists/test.") + ext;
            expectSafeSaving (name, strcmp (ext, "pls") ? m3u : pls, [&] {
                return plugin->save ((ddb_playlist_t *)_plt, path (name).c_str (), first, last);
            });
            unlink (path (name).c_str ());
        }
        deadbeef->pl_item_unref (first);
        deadbeef->pl_item_unref (last);
    }
}

TEST_F (SavePlaylistTests, m3u_and_pls_keep_the_permissions) {
    addTracks (_plt, 1);
    DB_playlist_t *plugin = (DB_playlist_t *)m3u_load (deadbeef);
    ddb_playItem_t *it = deadbeef->plt_get_first ((ddb_playlist_t *)_plt, PL_MAIN);
    for (const std::string name : { "other/test.m3u", "other/test.pls" }) {
        const std::string file = path (name);
        write (name, "old");
        ASSERT_EQ (chmod (file.c_str (), 0660), 0);
        EXPECT_EQ (plugin->save ((ddb_playlist_t *)_plt, file.c_str (), it, it), 0);
        EXPECT_EQ (mode (name), 0660);
        EXPECT_NE (read (name), "old");

        write (name, "old");
        ASSERT_EQ (chmod (file.c_str (), 0444), 0);
        if (access (file.c_str (), W_OK) != 0) { // root can write to all files
            EXPECT_EQ (plugin->save ((ddb_playlist_t *)_plt, file.c_str (), it, it), -1);
            EXPECT_EQ (read (name), "old");
        }
    }
    deadbeef->pl_item_unref (it);
}

TEST_F (SavePlaylistTests, m3u_and_pls_release_the_tracks) {
    addTracks (_plt, 3);
    playItem_t *it = _plt->head[PL_MAIN];
    playItem_t *last = _plt->tail[PL_MAIN];
    DB_playlist_t *plugin = (DB_playlist_t *)m3u_load (deadbeef);
    const int refc = it->_refc;
    const int lastRefc = last->_refc;
    for (const char *name : { "other/test.m3u", "other/test.pls" }) {
        const std::string file = path (name);
        EXPECT_EQ (plugin->save ((ddb_playlist_t *)_plt, file.c_str (), (DB_playItem_t *)it, (DB_playItem_t *)last), 0);
        EXPECT_EQ (it->_refc, refc) << name;
        EXPECT_EQ (last->_refc, lastRefc) << name;
    }
}

// The playlists of the player, which are saved as conf/playlists/NUMBER.dbpl
class SaveAllPlaylistsTests : public SaveFilesTests {
protected:
    void SetUp () override {
        SaveFilesTests::SetUp ();
        if (plt_get_count () == 0) {
            plt_add2 (0, "Baseline"); // the last one can't be removed
        }
        _first = plt_get_count ();
        for (int i = 0; i < 3; i++) {
            plt_add2 (_first + i, ("Test " + std::to_string (i)).c_str ());
            playlist_t *plt = plt_get_for_idx (_first + i);
            addTracks (plt, i + 1);
            plt_modified (plt);
            plt_unref (plt);
        }
    }

    void TearDown () override {
        while (plt_get_count () > _first) {
            plt_remove (plt_get_count () - 1);
        }
        SaveFilesTests::TearDown ();
    }

    std::string file (int idx) {
        return "conf/playlists/" + std::to_string (_first + idx) + ".dbpl";
    }

    // The number of tracks in the file
    int tracksIn (const std::string &name) {
        const std::string data = read (name);
        uint32_t count = 0;
        if (data.size () < 10 || data.compare (0, 4, "DBPL")) {
            return -1;
        }
        memcpy (&count, data.data () + 6, 4);
        return (int)count;
    }

    // Moves the file of the playlist to the other folder, and puts a link there
    void moveToOtherFolder (int idx) {
        ASSERT_EQ (rename (path (file (idx)).c_str (), path ("other/real.dbpl").c_str ()), 0);
        link ("../../other/real.dbpl", file (idx));
    }

    void changePlaylist (int idx) {
        playlist_t *plt = plt_get_for_idx (_first + idx);
        addTracks (plt, 1);
        plt_modified (plt);
        plt_unref (plt);
    }

    int _first;
};

// The link belongs to the playlist, and not to its position
TEST_F (SaveAllPlaylistsTests, moved_playlist_takes_its_link_along) {
    ASSERT_EQ (pl_save_all (), 0);
    moveToOtherFolder (0);
    plt_move (_first, _first + 2);
    EXPECT_EQ (linkTarget (file (0)), "(no link)");
    EXPECT_EQ (linkTarget (file (1)), "(no link)");
    EXPECT_EQ (linkTarget (file (2)), "../../other/real.dbpl");
    changePlaylist (2);
    ASSERT_EQ (pl_save_all (), 0);
    EXPECT_EQ (linkTarget (file (2)), "../../other/real.dbpl");
    EXPECT_EQ (tracksIn ("other/real.dbpl"), 2);
    EXPECT_EQ (tracksIn (file (0)), 2);
    EXPECT_EQ (tracksIn (file (1)), 3);
}

TEST_F (SaveAllPlaylistsTests, moved_playlists_keep_links_to_missing_files) {
    ASSERT_EQ (pl_save_all (), 0);
    for (int from : { 0, 2 }) {
        SCOPED_TRACE (from);
        moveToOtherFolder (1);
        ASSERT_EQ (unlink (path ("other/real.dbpl").c_str ()), 0);
        plt_move (_first + from, _first + 1);
        EXPECT_EQ (linkTarget (file (from)), "../../other/real.dbpl");
        plt_move (_first + from, _first + 1);
        EXPECT_EQ (linkTarget (file (1)), "../../other/real.dbpl");
        ASSERT_EQ (unlink (path (file (1)).c_str ()), 0);
        changePlaylist (1);
        ASSERT_EQ (pl_save_all (), 0);
    }
}

// Whichever playlist is saved at this position later must not get into the file of the removed one
TEST_F (SaveAllPlaylistsTests, removed_playlist_leaves_file_of_its_link_as_it_is) {
    ASSERT_EQ (pl_save_all (), 0);
    for (int idx : { 0, 2 }) { // the files of the next ones are moved; the last one has none
        SCOPED_TRACE (idx);
        moveToOtherFolder (idx);
        const std::string data = read ("other/real.dbpl");
        plt_remove (_first + idx);
        plt_add2 (plt_get_count (), "New");
        changePlaylist (0);
        changePlaylist (1);
        ASSERT_EQ (pl_save_all (), 0);
        EXPECT_EQ (read ("other/real.dbpl"), data);
        EXPECT_EQ (linkTarget (file (0)), "(no link)");
        EXPECT_EQ (linkTarget (file (1)), "(no link)");
        EXPECT_EQ (linkTarget (file (2)), "(no link)");
    }
}

TEST_F (SaveAllPlaylistsTests, failed_save_is_repeated_next_time) {
    ASSERT_EQ (pl_save_all (), 0);
    changePlaylist (2);
    EXPECT_EQ (onFullDisk (pl_save_all), -1);
    EXPECT_EQ (tracksIn (file (2)), 3);
    EXPECT_EQ (pl_save_all (), 0);
    EXPECT_EQ (tracksIn (file (2)), 4);
}

TEST_F (SaveAllPlaylistsTests, saved_copy_does_not_count_as_saved) {
    ASSERT_EQ (pl_save_all (), 0);
    changePlaylist (2);
    playlist_t *plt = plt_get_for_idx (_first + 2);
    EXPECT_EQ (plt_save (plt, NULL, NULL, path ("other/copy.dbpl").c_str (), NULL, NULL, NULL), 0);
    plt_unref (plt);
    EXPECT_EQ (tracksIn ("other/copy.dbpl"), 4);
    EXPECT_EQ (pl_save_all (), 0);
    EXPECT_EQ (tracksIn (file (2)), 4);
}

// MARK: - The playlist file of a playlist

// Starts with a single empty playlist, and can start again like the player does
class PlaylistFilePathTests : public SaveFilesTests {
protected:
    void SetUp () override {
        SaveFilesTests::SetUp ();
        conf_enable_saving (1);
        pl_free ();
        pl_init ();
        plt_add2 (0, "one");
        plt_set_curr_idx (0);
    }

    void TearDown () override {
        pl_free ();
        pl_init ();
        conf_enable_saving (0);
        SaveFilesTests::TearDown ();
    }

    void restart () {
        ASSERT_EQ (pl_save_all (), 0);
        ASSERT_EQ (conf_save (), 0);
        pl_free ();
        pl_init ();
        conf_free ();
        conf_init ();
        ASSERT_EQ (conf_load (), 0);
        ASSERT_EQ (pl_load_all (), 0);
    }

    static void setPath (int idx, const char *value) {
        playlist_t *plt = plt_get_for_idx (idx);
        plt_set_file_path (plt, value);
        plt_unref (plt);
    }

    static std::string pathOf (int idx) {
        playlist_t *plt = plt_get_for_idx (idx);
        char value[PATH_MAX] = "unchanged";
        const int res = plt_get_file_path (plt, value, sizeof (value));
        plt_unref (plt);
        EXPECT_EQ (res, *value ? 1 : 0);
        return value;
    }
};

TEST_F (PlaylistFilePathTests, is_kept_after_a_restart) {
    plt_add2 (1, "two");
    plt_add2 (2, "three");
    setPath (0, "/music/My Lists/first list.m3u8");
    setPath (2, "/music/third.dbpl");
    restart ();
    EXPECT_EQ (pathOf (0), "/music/My Lists/first list.m3u8");
    EXPECT_EQ (pathOf (1), "");
    EXPECT_EQ (pathOf (2), "/music/third.dbpl");
}

TEST_F (PlaylistFilePathTests, stays_with_its_playlist_when_tabs_move) {
    plt_add2 (1, "two");
    plt_add2 (2, "three");
    setPath (0, "/music/first.dbpl");
    plt_move (0, 2);
    restart ();
    EXPECT_EQ (pathOf (0), "");
    EXPECT_EQ (pathOf (2), "/music/first.dbpl");
    plt_remove (0);
    restart ();
    EXPECT_EQ (pathOf (1), "/music/first.dbpl");
}

TEST_F (PlaylistFilePathTests, is_forgotten_when_the_last_playlist_is_emptied) {
    setPath (0, "/music/first.dbpl");
    plt_remove (0);
    ASSERT_EQ (plt_get_count (), 1);
    EXPECT_EQ (pathOf (0), "");
    restart ();
    EXPECT_EQ (pathOf (0), "");
}

TEST_F (PlaylistFilePathTests, is_forgotten_with_NULL) {
    setPath (0, "/music/first.dbpl");
    setPath (0, NULL);
    EXPECT_EQ (pathOf (0), "");
    restart ();
    EXPECT_EQ (pathOf (0), "");
}

// The settings can't hold a line break; a part of the name would be a different file
TEST_F (PlaylistFilePathTests, with_a_line_break_is_not_stored) {
    setPath (0, "/music/first\nsecond.dbpl");
    EXPECT_EQ (pathOf (0), "/music/first\nsecond.dbpl");
    restart ();
    EXPECT_EQ (pathOf (0), "");
}

TEST_F (PlaylistFilePathTests, is_not_in_a_saved_playlist) {
    setPath (0, "/music/secret folder/first.dbpl");
    EXPECT_EQ (pathOf (0), "/music/secret folder/first.dbpl");
    playlist_t *plt = plt_get_for_idx (0);
    ASSERT_EQ (plt_save (plt, NULL, NULL, path ("other/copy.dbpl").c_str (), NULL, NULL, NULL), 0);
    plt_unref (plt);
    ASSERT_EQ (pl_save_all (), 0);
    EXPECT_EQ (read ("other/copy.dbpl").find ("secret folder"), std::string::npos);
    EXPECT_EQ (read ("conf/playlists/0.dbpl").find ("secret folder"), std::string::npos);
}

// MARK: - Old temporary files and empty playlists

TEST_F (SavePlaylistTests, empty_playlist_as_m3u_and_pls) {
    EXPECT_EQ (save ("other/test.dbpl"), 0);
    DB_playlist_t *plugin = (DB_playlist_t *)m3u_load (deadbeef);
    EXPECT_EQ (plugin->save ((ddb_playlist_t *)_plt, path ("other/test.m3u").c_str (), NULL, NULL), 0);
    EXPECT_EQ (plugin->save ((ddb_playlist_t *)_plt, path ("other/test.pls").c_str (), NULL, NULL), 0);
    EXPECT_EQ (read ("other/test.m3u"), "#EXTM3U\n");
    EXPECT_EQ (read ("other/test.pls"), "[playlist]\nNumberOfEntries=0\n");
}

// Left behind when the player was stopped while it wrote tags
TEST_F (SaveTagsTests, longer_old_temporary_file_is_not_a_part_of_the_new_one) {
    write ("other/song.mp3", std::string (2000, 'a'));
    write ("other/song.mp3.temp", std::string (100000, 'x'));
    EXPECT_EQ (writeTitle ("other/song.mp3", "title"), 0);
    const std::string data = read ("other/song.mp3");
    EXPECT_LT (data.size (), 100000u);
    EXPECT_EQ (data.back (), 'a');
}
