/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2018 Oleksiy Yakovenko and other contributors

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

#include "conf.h"
#include "logger.h"
#include "plmeta.h"
#include "plugins.h"
#include <deadbeef/common.h>
#include <dirent.h>
#include <fstream>
#include <gtest/gtest.h>
#include <limits.h>
#include <stdlib.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include <zip.h>

extern "C" {
#include "cueutil.h"
}

class CuesheetTests: public ::testing::Test {
protected:

    void SetUp() override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
    }

    void TearDown() override {
        conf_free();
        ddb_logger_free();
    }

    // Loads a cue sheet embedded in a file with the name `uri`, with these lines before the first track, and returns
    // the first track
    playItem_t *firstTrack (playlist_t *plt, const std::string &uri, const std::string &lines) {
        const std::string cue = lines +
            "FILE \"file.wav\" WAVE\n"
            "TRACK 01 AUDIO\n"
            "INDEX 01 00:00:00\n"
            "TRACK 02 AUDIO\n"
            "INDEX 01 05:50:65\n";
        playItem_t *it = pl_item_alloc_init (uri.c_str (), "stdflac");
        pl_add_meta (it, "cuesheet", cue.c_str ());
        plt_process_cue (plt, NULL, it, 60*10*44100, 44100);
        pl_item_unref (it);
        EXPECT_EQ(plt_get_item_count (plt, PL_MAIN), 2);
        return plt_get_first (plt, PL_MAIN);
    }

    static std::string value (playItem_t *it, const char *key) {
        const char *v = pl_find_meta (it, key);
        return v ? v : "no value";
    }
};

/// A temporary folder with copies of a short audio file, and with cue sheets
class CueFolder {
public:
    CueFolder () {
        char base[] = "/tmp/ddb_cue_test_XXXXXX";
        char resolved[PATH_MAX];
        if (!mkdtemp (base) || !realpath (base, resolved)) {
            ADD_FAILURE () << "no temporary folder";
            return;
        }
        path = resolved;
    }

    ~CueFolder () {
        for (const std::string &name : _names) {
            unlink ((path + "/" + name).c_str ());
        }
        for (auto dir = _dirs.rbegin (); dir != _dirs.rend (); ++dir) {
            rmdir ((path + "/" + *dir).c_str ());
        }
        EXPECT_EQ(rmdir (path.c_str ()), 0) << path;
    }

    CueFolder (const CueFolder &) = delete;
    CueFolder &operator= (const CueFolder &) = delete;

    static std::string audioFile () {
        return std::string (dbplugindir) + "/TestData/chirp-1sec.mp3";
    }

    void addFolder (const std::string &name) {
        EXPECT_EQ(mkdir ((path + "/" + name).c_str (), 0700), 0) << name;
        _dirs.push_back (name);
    }

    void addAudio (const std::string &name) {
        std::ifstream from (audioFile (), std::ios::binary);
        std::ofstream to (path + "/" + name, std::ios::binary);
        to << from.rdbuf ();
        to.close ();
        EXPECT_TRUE(to.good ()) << name;
        _names.push_back (name);
    }

    /// Adds a cue sheet with two tracks in each of the files
    void addCue (const std::string &name, const std::vector<std::string> &files) {
        std::ofstream to (path + "/" + name, std::ios::binary);
        to << cue (files);
        to.close ();
        EXPECT_TRUE(to.good ()) << name;
        _names.push_back (name);
    }

    static std::string cue (const std::vector<std::string> &files) {
        std::string text;
        int track = 1;
        for (const std::string &file : files) {
            text += "FILE \"" + file + "\" WAVE\n";
            for (const char *index : { "00:00:00", "00:00:30" }) {
                char number[10];
                snprintf (number, sizeof (number), "%02d", track++);
                text += std::string ("TRACK ") + number + " AUDIO\nINDEX 01 " + index + "\n";
            }
        }
        return text;
    }

    /// The names of the files of the tracks which are loaded from the folder, or from a file in it, relative to the folder
    std::vector<std::string> load (const std::string &name = "") const {
        playlist_t *plt = plt_alloc ("test");
        if (name.empty ()) {
            plt_insert_dir2 (0, plt, NULL, path.c_str (), NULL, NULL, NULL);
        }
        else {
            plt_insert_file2 (0, plt, NULL, (path + "/" + name).c_str (), NULL, NULL, NULL);
        }
        std::vector<std::string> result;
        for (playItem_t *it = plt->head[PL_MAIN]; it; it = it->next[PL_MAIN]) {
            const std::string uri = pl_find_meta (it, ":URI");
            result.push_back (uri.compare (0, path.size () + 1, path + "/") ? uri : uri.substr (path.size () + 1));
        }
        plt_free (plt);
        return result;
    }

    std::string path;

private:
    std::vector<std::string> _names;
    std::vector<std::string> _dirs;
};

typedef std::vector<std::string> Names;

// On Windows all paths have a colon before the first slash: "C:/folder/file". Here it's the one of "file://".
TEST_F(CuesheetTests, test_ColonBeforeFirstSlashOfPath_LoadedFileIsRemovedFromNames) {
    CueFolder folder;
    folder.addAudio ("a.mp3");
    folder.addAudio ("b.mp3");
    const std::string dir = "file://" + folder.path;
    const std::string cue = CueFolder::cue ({ "a.mp3" });

    struct dirent **namelist = NULL;
    int n = scandir (folder.path.c_str (), &namelist, NULL, alphasort);
    ASSERT_EQ(n, 4);

    playlist_t *plt = plt_alloc ("test");
    plt_load_cuesheet_from_buffer (plt, NULL, (dir + "/test.cue").c_str (), NULL, 0, 0, (const uint8_t *)cue.c_str (), (int)cue.size (), dir.c_str (), namelist, n);
    EXPECT_EQ(plt_get_item_count (plt, PL_MAIN), 2);
    plt_free (plt);

    Names names;
    for (int i = 0; i < n; i++) {
        names.push_back (namelist[i]->d_name);
        free (namelist[i]);
    }
    free (namelist);
    EXPECT_EQ(names, (Names { ".", "..", "", "b.mp3" }));
}

TEST_F(CuesheetTests, test_FolderWithCue_FilesOfCueAreLoadedOnce) {
    CueFolder folder;
    folder.addAudio ("a.mp3");
    folder.addAudio ("b.mp3");
    folder.addAudio ("other.mp3");
    folder.addCue ("test.cue", { "a.mp3", "b.mp3" });
    EXPECT_EQ(folder.load (), (Names { "a.mp3", "a.mp3", "b.mp3", "b.mp3", "other.mp3" }));
}

TEST_F(CuesheetTests, test_FolderWithCueWithAbsolutePath_FileIsLoadedOnce) {
    CueFolder folder;
    folder.addAudio ("a.mp3");
    folder.addCue ("test.cue", { folder.path + "/a.mp3" });
    EXPECT_EQ(folder.load (), (Names { "a.mp3", "a.mp3" }));
}

TEST_F(CuesheetTests, test_FolderWithTwoCues_FilesAreLoadedOnce) {
    CueFolder folder;
    folder.addAudio ("a.mp3");
    folder.addAudio ("Имя: 日本.mp3");
    folder.addCue ("1.cue", { "a.mp3" });
    folder.addCue ("2.cue", { "Имя: 日本.mp3" });
    EXPECT_EQ(folder.load (), (Names { "a.mp3", "a.mp3", "Имя: 日本.mp3", "Имя: 日本.mp3" }));
}

TEST_F(CuesheetTests, test_FolderWithCueWithTwoEntriesOfSameFile_AllTracksAreLoadedAndFileOnlyOnce) {
    CueFolder folder;
    folder.addAudio ("a.mp3");
    folder.addAudio ("b.mp3");
    folder.addAudio ("other.mp3");
    folder.addCue ("test.cue", { "a.mp3", "a.mp3", "b.mp3", "a.mp3" });
    EXPECT_EQ(folder.load (), (Names { "a.mp3", "a.mp3", "a.mp3", "a.mp3", "b.mp3", "b.mp3", "a.mp3", "a.mp3", "other.mp3" }));
    EXPECT_EQ(folder.load ("test.cue"), (Names { "a.mp3", "a.mp3", "a.mp3", "a.mp3", "b.mp3", "b.mp3", "a.mp3", "a.mp3" }));
}

// The names in the cue sheet have the extension of the files before they were encoded
TEST_F(CuesheetTests, test_FolderWithCueWithTwoEntriesOfSameFileWithOtherExtension_AllTracksAreLoaded) {
    CueFolder folder;
    folder.addAudio ("a.mp3");
    folder.addCue ("test.cue", { "a.wav", "a.wav" });
    EXPECT_EQ(folder.load (), (Names { "a.mp3", "a.mp3", "a.mp3", "a.mp3" }));
}

TEST_F(CuesheetTests, test_FolderWithCueWhichFails_FileIsLoadedWithoutCue) {
    CueFolder folder;
    folder.addAudio ("a.mp3");
    // the second cue sheet inside of the first one is an error, after the first file was loaded
    folder.addCue ("test.cue", { "a.mp3", "b.cue" });
    EXPECT_EQ(folder.load (), (Names { "a.mp3" }));
}

TEST_F(CuesheetTests, test_CueWithoutFolder_OnlyItsTracksAreLoaded) {
    CueFolder folder;
    folder.addAudio ("a.mp3");
    folder.addAudio ("b.mp3");
    folder.addCue ("test.cue", { "a.mp3" });
    EXPECT_EQ(folder.load ("test.cue"), (Names { "a.mp3", "a.mp3" }));
}

TEST_F(CuesheetTests, test_CueWithMoreThan99Tracks_AllTracksAreLoaded) {
    CueFolder folder;
    folder.addAudio ("a.mp3");
    folder.addCue ("test.cue", std::vector<std::string> (150, "a.mp3"));
    EXPECT_EQ(folder.load (), Names (300, "a.mp3"));
}

TEST_F(CuesheetTests, test_ArchiveWithCueInFolder_FileIsLoadedOnce) {
    if (!plug_get_for_id ("vfs_zip")) {
        GTEST_SKIP () << "the plugin for archives isn't loaded in this test program";
    }
    char base[] = "/tmp/ddb_cue_test_XXXXXX";
    ASSERT_NE(mkdtemp (base), nullptr);
    const std::string archive = std::string (base) + "/test.zip";
    const std::string cue = CueFolder::cue ({ "a.mp3" });
    zip_t *z = zip_open (archive.c_str (), ZIP_CREATE, NULL);
    ASSERT_NE(z, nullptr);
    zip_file_add (z, "disc/a.mp3", zip_source_file (z, CueFolder::audioFile ().c_str (), 0, 0), 0);
    zip_file_add (z, "disc/test.cue", zip_source_buffer (z, cue.c_str (), cue.size (), 0), 0);
    ASSERT_EQ(zip_close (z), 0);

    conf_set_int ("ignore_archives", 0);
    playlist_t *plt = plt_alloc ("test");
    plt_insert_dir2 (0, plt, NULL, base, NULL, NULL, NULL);
    EXPECT_EQ(plt_get_item_count (plt, PL_MAIN), 2);
    plt_free (plt);
    unlink (archive.c_str ());
    rmdir (base);
}

TEST_F(CuesheetTests, test_LongValueWithoutQuotes_IsCutAndOtherFieldsStay) {
    playlist_t *plt = plt_alloc("test");
    playItem_t *it = firstTrack (plt, "testfile.flac", "TITLE Album\nPERFORMER " + std::string (1000, 'a') + "\n");
    ASSERT_NE(it, nullptr);
    EXPECT_EQ(value (it, "artist"), std::string (254, 'a'));
    EXPECT_EQ(value (it, "album"), "Album");
    EXPECT_EQ(value (it, "composer"), "no value");
    pl_item_unref (it);
    plt_free (plt);
}

TEST_F(CuesheetTests, test_ValueWhichGrowsInUTF8_IsCutBetweenCharactersAndOtherFieldsStay) {
    playlist_t *plt = plt_alloc("test");
    std::string expected = "a";
    for (int i = 0; i < 126; i++) {
        expected += "й";
    }
    // the text is in the encoding cp1251
    playItem_t *it = firstTrack (plt, "testfile.flac", "TITLE Album\nPERFORMER \"a" + std::string (250, '\xe9') + "\"\n");
    ASSERT_NE(it, nullptr);
    EXPECT_EQ(value (it, "artist"), expected);
    EXPECT_EQ(value (it, "album"), "Album");
    EXPECT_EQ(value (it, "composer"), "no value");
    pl_item_unref (it);
    plt_free (plt);
}

TEST_F(CuesheetTests, test_EmbeddedCueInFileWithLongPath_TracksHaveWholePath) {
    playlist_t *plt = plt_alloc("test");
    const std::string uri = "/" + std::string (PATH_MAX + 500, 'd') + "/testfile.flac";
    playItem_t *it = firstTrack (plt, uri, "TITLE Album\n");
    ASSERT_NE(it, nullptr);
    EXPECT_TRUE(value (it, ":URI") == uri);
    EXPECT_EQ(value (it, "album"), "Album");
    EXPECT_EQ(value (it, "artist"), "no value");
    pl_item_unref (it);
    plt_free (plt);
}

// A PREGAP is silence which isn't in the audio file, so none of the file is skipped for it
TEST_F(CuesheetTests, test_Pregap_TracksStartAtIndex01AndPreviousTrackEndsThere) {
    const char cue[] =
        "FILE \"file.wav\" WAVE\n"
        "TRACK 01 AUDIO\n"
        "PREGAP 00:02:00\n"
        "INDEX 01 00:00:00\n"
        "TRACK 02 AUDIO\n"
        "PREGAP 00:03:00\n"
        "INDEX 01 05:00:00\n"
        "TRACK 03 AUDIO\n"
        "PREGAP 00:02:00\n"
        "INDEX 00 06:58:00\n"
        "INDEX 01 07:00:00\n";

    playlist_t *plt = plt_alloc ("test");
    playItem_t *it = pl_item_alloc_init ("testfile.flac", "stdflac");
    pl_add_meta (it, "cuesheet", cue);
    plt_process_cue (plt, NULL, it, 60*10*44100, 44100);
    pl_item_unref (it);
    ASSERT_EQ(plt_get_item_count (plt, PL_MAIN), 3);

    playItem_t *first = plt_get_first (plt, PL_MAIN);
    playItem_t *second = first->next[PL_MAIN];
    playItem_t *third = second->next[PL_MAIN];

    EXPECT_EQ(pl_item_get_startsample (first), 0);
    EXPECT_EQ(pl_item_get_endsample (first), 300*44100 - 1);
    EXPECT_FLOAT_EQ(pl_get_item_duration (first), 300);

    EXPECT_EQ(pl_item_get_startsample (second), 300*44100);
    // the gap of INDEX 00 is in the file, it stays at the end of the previous track
    EXPECT_EQ(pl_item_get_endsample (second), 420*44100 - 1);
    EXPECT_FLOAT_EQ(pl_get_item_duration (second), 120);

    EXPECT_EQ(pl_item_get_startsample (third), 420*44100);
    EXPECT_EQ(pl_item_get_endsample (third), 600*44100 - 1);
    EXPECT_FLOAT_EQ(pl_get_item_duration (third), 180);

    pl_item_unref (first);
    plt_free (plt);
}

TEST_F(CuesheetTests, testCueWithoutTitles) {
    const char cue[] =
        "FILE \"file.wav\" WAVE\n"
        "TRACK 01 AUDIO\n"
        "INDEX 01 00:00:00\n"
        "TRACK 02 AUDIO\n"
        "INDEX 01 05:50:65\n"
        "TRACK 03 AUDIO\n"
        "INDEX 01 09:47:50\n";

    playlist_t *plt = plt_alloc("test");

    playItem_t *it = pl_item_alloc_init ("testfile.flac", "stdflac");
    pl_add_meta (it, "cuesheet", cue);
    plt_process_cue(plt, NULL, it, 60*10*44100, 44100);

    int cnt = plt_get_item_count(plt, PL_MAIN);

    EXPECT_TRUE(cnt == 3);

    plt_free (plt);
}

TEST_F(CuesheetTests, test_BogusEmbeddedImageCueInSingleTrack_ReturnsSingleTrackWithCorrectMeta) {
    playlist_t *plt = plt_alloc("test");

    char path[PATH_MAX];
    snprintf (path, sizeof (path), "%s/TestData/bogus_emb_cue.mp3", dbplugindir);

    playItem_t *it = plt_insert_file2(0, plt, NULL, path, NULL, NULL, NULL);

    EXPECT_NE(it, nullptr);
    EXPECT_EQ(plt_get_item_count(plt, PL_MAIN), 1);
    EXPECT_EQ(strcmp (pl_find_meta (it, "title"), "TrackTitle2"), 0);
    EXPECT_EQ(strcmp (pl_find_meta (it, "track"), "2"), 0);

    plt_free (plt);
}

TEST_F(CuesheetTests, test_ImageAndCue_Adds2TracksWithCorrectTitles) {
    playlist_t *plt = plt_alloc("test");

    char path[PATH_MAX];
    snprintf (path, sizeof (path), "%s/TestData/image+cue", dbplugindir);

    plt_insert_dir2(0, plt, NULL, path, NULL, NULL, NULL);

    EXPECT_EQ(plt_get_item_count(plt, PL_MAIN), 2);
    EXPECT_EQ(strcmp (pl_find_meta (plt->head[PL_MAIN], "title"), "Test Track 01"), 0);
    EXPECT_EQ(strcmp (pl_find_meta (plt->head[PL_MAIN]->next[PL_MAIN], "title"), "Test Track 02"), 0);

    plt_free (plt);
}

TEST_F(CuesheetTests, test_CueWithTrackComposer_SetsCueComposerForOneTrack) {
    const char cue[] =
    "FILE \"file.wav\" WAVE\n"
    "TRACK 01 AUDIO\n"
    "REM COMPOSER \"TEST_COMPOSER\"\n"
    "INDEX 01 00:00:00\n"
    "TRACK 02 AUDIO\n"
    "INDEX 01 00:01:00\n";

    playlist_t *plt = plt_alloc("test");

    playItem_t *it = pl_item_alloc_init ("testfile.flac", "stdflac");
    pl_add_meta (it, "cuesheet", cue);
    plt_process_cue(plt, NULL, it, 60*10*44100, 44100);

    int cnt = plt_get_item_count(plt, PL_MAIN);

    EXPECT_EQ(cnt, 2);

    playItem_t *cueItem = plt_get_first(plt, PL_MAIN);

    const char *composer = pl_find_meta(cueItem, "composer");
    EXPECT_TRUE(composer);
    EXPECT_TRUE(!strcmp(composer, "TEST_COMPOSER"));

    const char *composer2 = pl_find_meta(cueItem->next[PL_MAIN], "composer");
    EXPECT_TRUE(composer2 == NULL);

    pl_item_unref(cueItem);
    plt_free (plt);
}

TEST_F(CuesheetTests, test_CueWithTrackGain_SetsCueTrackGainForOneTrack) {
    const char cue[] =
    "FILE \"file.wav\" WAVE\n"
    "TRACK 01 AUDIO\n"
    "REM COMPOSER \"TEST_COMPOSER\"\n"
    "REM REPLAYGAIN_TRACK_GAIN +1.00 dB\n"
    "INDEX 01 00:00:00\n"
    "TRACK 02 AUDIO\n"
    "INDEX 01 00:01:00\n";

    playlist_t *plt = plt_alloc("test");

    playItem_t *it = pl_item_alloc_init ("testfile.flac", "stdflac");
    pl_add_meta (it, "cuesheet", cue);
    plt_process_cue(plt, NULL, it, 60*10*44100, 44100);

    int cnt = plt_get_item_count(plt, PL_MAIN);

    EXPECT_EQ(cnt, 2);

    playItem_t *cueItem = plt_get_first(plt, PL_MAIN);

    const char *trackgain = pl_find_meta (cueItem, ":REPLAYGAIN_TRACKGAIN");
    EXPECT_TRUE(trackgain!=NULL);
    EXPECT_TRUE(!strcmp(trackgain, "1.00 dB"));

    pl_item_unref(cueItem);
    plt_free (plt);
}

// Cue sheets which name their files in another way than the disk does. Each is loaded alone and with its folder.

static const Names kTwoTracks = { "b.mp3", "b.mp3" };

// The names of the tracks for the cue sheet with the FILE value `value`, loaded in both ways
static void
expectTracks (const CueFolder &folder, const Names &expected) {
    EXPECT_EQ(folder.load ("test.cue"), expected) << "the cue sheet alone";
    EXPECT_EQ(folder.load (), expected) << "the folder";
}

static void
expectFileFound (const std::string &onDisk, const std::string &value) {
    SCOPED_TRACE (value);
    CueFolder folder;
    for (size_t slash = onDisk.find ('/'); slash != std::string::npos; slash = onDisk.find ('/', slash + 1)) {
        folder.addFolder (onDisk.substr (0, slash));
    }
    folder.addAudio (onDisk);
    folder.addCue ("test.cue", { value });
    expectTracks (folder, { onDisk, onDisk });
}

TEST_F(CuesheetTests, test_CueWithAbsolutePathOfAnotherComputer_FileNextToCueIsLoaded) {
    expectFileFound ("b.mp3", "C:\\music\\b.mp3");
    expectFileFound ("b.mp3", "D:/music/b.mp3");
    expectFileFound ("b.mp3", "\\\\server\\share\\b.mp3");
    expectFileFound ("b.mp3", "/nonexistent/music/b.mp3");
    expectFileFound ("b.mp3", "C:\\music\\B.wav");
}

TEST_F(CuesheetTests, test_CueWithNameInOtherCase_FileIsLoadedWithItsName) {
    expectFileFound ("b.mp3", "B.MP3");
    expectFileFound ("Б.mp3", "б.MP3");
    expectFileFound ("CD1/b.mp3", "cd1/B.mp3");
}

#ifdef __linux__
TEST_F(CuesheetTests, test_CueWithNameWhichMatchesTwoFilesInOtherCase_NoFileIsChosen) {
    CueFolder folder;
    folder.addAudio ("Bb.mp3");
    folder.addAudio ("bB.mp3");
    folder.addCue ("test.cue", { "BB.mp3" });
    EXPECT_EQ(folder.load ("test.cue"), Names {});
    EXPECT_EQ(folder.load (), (Names { "Bb.mp3", "bB.mp3" }));
}

// A name in another encoding, which isn't valid UTF-8
TEST_F(CuesheetTests, test_CueInFolderWithNameWhichIsNotUTF8_OtherNameIsFound) {
    CueFolder folder;
    folder.addAudio (std::string (100, '\x80') + ".mp3");
    folder.addAudio ("b.mp3");
    folder.addCue ("test.cue", { "B.MP3" });
    EXPECT_EQ(folder.load ("test.cue"), (Names { "b.mp3", "b.mp3" }));
}

TEST_F(CuesheetTests, test_CueWithBackslashInNameOfFile_FileWithThisNameIsLoaded) {
    CueFolder folder;
    folder.addFolder ("a");
    folder.addAudio ("a/b.mp3");
    folder.addAudio ("a\\b.mp3");
    folder.addCue ("test.cue", { "a\\b.mp3" });
    EXPECT_EQ(folder.load ("test.cue"), (Names { "a\\b.mp3", "a\\b.mp3" }));
    EXPECT_EQ(folder.load (), (Names { "a\\b.mp3", "a\\b.mp3", "a/b.mp3" }));
}
#endif

TEST_F(CuesheetTests, test_CueWithDotInPath_FileIsLoaded) {
    expectFileFound ("b.mp3", "./b.mp3");
    expectFileFound ("b.mp3", ".\\b.mp3");
}

TEST_F(CuesheetTests, test_CueWithFilesInSubfolders_FilesAreLoadedOnce) {
    expectFileFound ("CD1/b.mp3", "CD1/b.mp3");
    expectFileFound ("CD1/b.mp3", "CD1\\b.mp3");
    expectFileFound ("CD1/x/b.mp3", ".\\CD1\\x\\b.mp3");
}

TEST_F(CuesheetTests, test_CueWithOtherExtension_FileIsLoaded) {
    expectFileFound ("b.mp3", "b.wav");
    expectFileFound ("b.mp3", "b");
    expectFileFound ("CD1/b.mp3", "CD1/b.wav");
    expectFileFound ("CD1/b.mp3", "CD1\\B.flac");
}

TEST_F(CuesheetTests, test_CueWithFilesInSubfolder_OtherFilesOfSubfolderAreLoadedAndSubfolderCueDoesNotRepeatThem) {
    CueFolder folder;
    folder.addFolder ("CD1");
    folder.addAudio ("CD1/a.mp3");
    folder.addAudio ("CD1/b.mp3");
    folder.addAudio ("CD1/other.mp3");
    folder.addCue ("CD1/sub.cue", { "b.mp3" });
    folder.addCue ("test.cue", { "CD1/a.mp3", "CD1/b.mp3" });
    EXPECT_EQ(folder.load (), (Names { "CD1/a.mp3", "CD1/a.mp3", "CD1/b.mp3", "CD1/b.mp3", "CD1/other.mp3" }));
    // the next time nothing is remembered
    EXPECT_EQ(folder.load ("CD1/sub.cue"), (Names { "CD1/b.mp3", "CD1/b.mp3" }));
}

TEST_F(CuesheetTests, test_TwoCuesWithSameFileInSubfolder_FileIsLoadedByOneOfThem) {
    CueFolder folder;
    folder.addFolder ("CD1");
    folder.addAudio ("CD1/b.mp3");
    folder.addCue ("1.cue", { "CD1/b.mp3" });
    folder.addCue ("2.cue", { "CD1\\b.wav" });
    EXPECT_EQ(folder.load (), (Names { "CD1/b.mp3", "CD1/b.mp3" }));
}

// As before: the folder which is added has only its own files, and those below it
TEST_F(CuesheetTests, test_CueWithPathOutOfItsFolder_LoadedAloneButNotWithFolder) {
    CueFolder folder;
    folder.addFolder ("CD1");
    folder.addAudio ("b.mp3");
    folder.addCue ("CD1/test.cue", { "../b.mp3" });
    EXPECT_EQ(folder.load ("CD1/test.cue"), (Names { "CD1/../b.mp3", "CD1/../b.mp3" }));
    EXPECT_EQ(folder.load (), (Names { "b.mp3" }));
}

TEST_F(CuesheetTests, test_PathIsAbsolute) {
    EXPECT_TRUE(cue_path_is_absolute ("/a.flac"));
    EXPECT_TRUE(cue_path_is_absolute ("C:/a.flac"));
    EXPECT_TRUE(cue_path_is_absolute ("//server/share/a.flac"));
    EXPECT_FALSE(cue_path_is_absolute ("a.flac"));
    EXPECT_FALSE(cue_path_is_absolute ("CD1/a.flac"));
    EXPECT_FALSE(cue_path_is_absolute ("C:a.flac"));
}

TEST_F(CuesheetTests, test_NormalizePath) {
    char out[100];
    const auto normalize = [&out](const char *path, int backslashes) {
        EXPECT_EQ(cue_path_normalize (path, backslashes, out, sizeof (out)), 0) << path;
        return std::string (out);
    };
    EXPECT_EQ(normalize (".\\CD1\\.\\a.flac", 1), "CD1/a.flac");
    EXPECT_EQ(normalize (".\\a.flac", 0), ".\\a.flac");
    EXPECT_EQ(normalize ("./a./.b.flac", 0), "a./.b.flac");
    EXPECT_EQ(normalize ("..\\a.flac", 1), "../a.flac");
    EXPECT_EQ(normalize ("\\\\server\\a.flac", 1), "//server/a.flac");
    EXPECT_EQ(cue_path_normalize ("abc", 0, out, 3), -1);
}

TEST_F(CuesheetTests, test_PathRelativeToFolder_CaseIsIgnoredOnlyForWindowsPaths) {
    EXPECT_STREQ(cue_path_relative_to ("C:/Music/CD1/a.flac", "c:/music"), "CD1/a.flac");
    EXPECT_STREQ(cue_path_relative_to ("//Server/Music/a.flac", "//server/music"), "a.flac");
    EXPECT_STREQ(cue_path_relative_to ("/music/a.flac", "/music"), "a.flac");
    EXPECT_EQ(cue_path_relative_to ("/Music/a.flac", "/music"), nullptr);
    EXPECT_EQ(cue_path_relative_to ("C:/musical/a.flac", "C:/music"), nullptr);
    EXPECT_EQ(cue_path_relative_to ("C:/a.flac", "C:/music"), nullptr);
}
