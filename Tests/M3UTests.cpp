//
//  M3UTests.m
//  Tests
//
//  Created by Oleksiy Yakovenko on 07/02/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#include "conf.h"
#include "logger.h"
#import "../plugins/m3u/m3u.h"
#include <deadbeef/common.h>
#include <gtest/gtest.h>
#include <unistd.h>

extern DB_functions_t *deadbeef;

class M3UTests: public ::testing::Test {
protected:
    void SetUp() override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);

        m3u_load(deadbeef);
    }
    void TearDown() override {
        conf_free();
        ddb_logger_free();
    }
};

TEST_F(M3UTests, test_loadM3UFromBuffer_SimplePlaylist_Loads2Items) {
    char m3u[1000];
    snprintf (m3u, sizeof (m3u),
              "#EXTM3U\n"
              "%s/TestData/chirp-1sec.mp3\n"
              "%s/TestData/comm_id3v2.3.mp3\n",
              dbplugindir, dbplugindir
              );

    ddb_playlist_t *plt = deadbeef->plt_alloc("plt");

    ddb_playItem_t *after = load_m3u_from_buffer(NULL, m3u, strlen(m3u), NULL, "", NULL, plt, NULL);

    EXPECT_TRUE(after);
    EXPECT_EQ(deadbeef->plt_get_item_count(plt, PL_MAIN), 2);

    deadbeef->plt_unref (plt);
}

TEST_F(M3UTests, test_loadM3UFromBuffer_UnicodeCharactersNoDash_LoadsItemWithCorrectArtistTitle) {
    char m3u[1000];
    snprintf (m3u, sizeof (m3u),
              "#EXTM3U\n"
              "#EXTINF:123, АБВГД\n"
              "%s/TestData/chirp-1sec.mp3\n",
              dbplugindir
              );

    ddb_playlist_t *plt = deadbeef->plt_alloc("plt");

    ddb_playItem_t *after = load_m3u_from_buffer(NULL, m3u, strlen(m3u), NULL, "", NULL, plt, NULL);

    EXPECT_TRUE(after);
    EXPECT_EQ(deadbeef->plt_get_item_count(plt, PL_MAIN), 1);

    const char *title = deadbeef->pl_find_meta(after, "title");
    const char *artist = deadbeef->pl_find_meta(after, "artist");

    EXPECT_TRUE(!strcmp (title, "АБВГД"));
    EXPECT_TRUE(artist == NULL);

    deadbeef->plt_unref (plt);
}

TEST_F(M3UTests, test_loadM3UFromBuffer_TrailingExtinf_LoadsItemWithCorrectArtistTitle) {
    char m3u[1000];
    snprintf (m3u, sizeof (m3u),
              "#EXTM3U\n"
              "#EXTINF:123, АБВГД\n"
              "%s/TestData/chirp-1sec.mp3\n"
              "#EXTINF:123, test",
              dbplugindir
              );

    ddb_playlist_t *plt = deadbeef->plt_alloc("plt");

    ddb_playItem_t *after = load_m3u_from_buffer(NULL, m3u, strlen(m3u), NULL, "", NULL, plt, NULL);

    EXPECT_TRUE(after);
    EXPECT_EQ(deadbeef->plt_get_item_count(plt, PL_MAIN), 1);

    const char *title = deadbeef->pl_find_meta(after, "title");
    const char *artist = deadbeef->pl_find_meta(after, "artist");

    EXPECT_TRUE(!strcmp (title, "АБВГД"));
    EXPECT_TRUE(artist == NULL);

    deadbeef->plt_unref (plt);
}


TEST_F(M3UTests, test_loadM3UFromBuffer_UnicodeCharactersWithDash_LoadsItemWithCorrectArtistTitle) {
    char m3u[1000];
    snprintf (m3u, sizeof (m3u),
              "#EXTM3U\n"
              "#EXTINF:123, АБВГД - Sample title\n"
              "%s/TestData/chirp-1sec.mp3\n",
              dbplugindir
              );

    ddb_playlist_t *plt = deadbeef->plt_alloc("plt");

    ddb_playItem_t *after = load_m3u_from_buffer(NULL, m3u, strlen(m3u), NULL, "", NULL, plt, NULL);

    EXPECT_TRUE(after);
    EXPECT_EQ(deadbeef->plt_get_item_count(plt, PL_MAIN), 1);

    const char *title = deadbeef->pl_find_meta(after, "title");
    const char *artist = deadbeef->pl_find_meta(after, "artist");

    EXPECT_TRUE(!strcmp (title, "Sample title"));
    EXPECT_TRUE(!strcmp (artist, "АБВГД"));

    deadbeef->plt_unref (plt);
}

TEST_F(M3UTests, test_loadM3UFromBuffer_UnicodeBom_LoadsCorrectly) {
    char m3u[1000];
    snprintf (m3u, sizeof (m3u),
              "\xef\xbb\xbf#EXTM3U\n"
              "#EXTINF:123, АБВГД - Sample title\n"
              "%s/TestData/chirp-1sec.mp3\n",
              dbplugindir
              );

    ddb_playlist_t *plt = deadbeef->plt_alloc("plt");

    ddb_playItem_t *after = load_m3u_from_buffer(NULL, m3u, strlen(m3u), NULL, "", NULL, plt, NULL);

    EXPECT_TRUE(after);
    EXPECT_EQ(deadbeef->plt_get_item_count(plt, PL_MAIN), 1);

    const char *title = deadbeef->pl_find_meta(after, "title");
    const char *artist = deadbeef->pl_find_meta(after, "artist");

    EXPECT_TRUE(!strcmp (title, "Sample title"));
    EXPECT_TRUE(!strcmp (artist, "АБВГД"));

    deadbeef->plt_unref (plt);
}

TEST_F(M3UTests, test_save_EmptyPlaylist_WritesOnlyTheHeader) {
    char dir[] = "/tmp/ddb-m3u-XXXXXX";
    ASSERT_TRUE(mkdtemp (dir));

    DB_playlist_t *plugin = (DB_playlist_t *)m3u_load(deadbeef);
    ddb_playlist_t *plt = deadbeef->plt_alloc("plt");
    const char *names[] = { "list.m3u", "list.pls" };
    const char *expected[] = { "#EXTM3U\n", "[playlist]\nNumberOfEntries=0\n" };

    for (int i = 0; i < 2; i++) {
        char path[PATH_MAX];
        snprintf (path, sizeof (path), "%s/%s", dir, names[i]);
        EXPECT_EQ(plugin->save(plt, path, NULL, NULL), 0);

        char text[100] = "";
        FILE *fp = fopen (path, "rb");
        EXPECT_TRUE(fp);
        if (fp) {
            text[fread (text, 1, sizeof (text) - 1, fp)] = 0;
            fclose (fp);
        }
        EXPECT_STREQ(text, expected[i]);
        unlink (path);
    }

    deadbeef->plt_unref (plt);
    rmdir (dir);
}

TEST_F(M3UTests, test_loadPLS_ShorterLengthAfterLonger_LoadsCorrectDuration) {
    char path[PATH_MAX];
    snprintf (path, sizeof (path), "%s/TestData/Lengths.pls", dbplugindir);

    DB_playlist_t *plugin = (DB_playlist_t *)m3u_load(deadbeef);
    ddb_playlist_t *plt = deadbeef->plt_alloc("plt");

    ddb_playItem_t *after = plugin->load(plt, NULL, path, NULL, NULL, NULL);

    ASSERT_TRUE(after);
    EXPECT_EQ(deadbeef->plt_get_item_count(plt, PL_MAIN), 2);
    EXPECT_EQ(deadbeef->pl_get_item_duration(after), 87);

    deadbeef->plt_unref (plt);
}
