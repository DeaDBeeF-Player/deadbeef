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

#include "conf.h"
#include "junklib.h"
#include "logger.h"
#include "playlist.h"
#include "plmeta.h"
#include <deadbeef/common.h>
#include <algorithm> // after common.h, whose macro min breaks the standard library otherwise
#include <fstream>
#include <gtest/gtest.h>
#include <iterator>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
extern "C" {
#include "mp4tagutil.h"
#include "trkproperties_shared.h"

DB_plugin_t *
aac_load (DB_functions_t *api);

DB_plugin_t *
alac_load (DB_functions_t *api);
}

extern DB_functions_t *deadbeef;

class Mp4TagTests : public ::testing::Test {
protected:
    void SetUp () override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
    }

    void TearDown () override {
        pl_item_unref (it);
        conf_free ();
        ddb_logger_free ();
    }

    int readTags (const char *name) {
        std::string path = std::string (dbplugindir) + "/TestData/" + name;
        it = pl_item_alloc_init (path.c_str (), "aac");
        pl_add_meta (it, "title", "Title");
        return mp4_read_metadata ((DB_playItem_t *)it);
    }

    playItem_t *it = nullptr;
};

TEST_F (Mp4TagTests, readTags_notAnMp4File_failsAndKeepsTags) {
    EXPECT_EQ (readTags ("chirp-1sec.mp3"), -1);
    EXPECT_STREQ (pl_find_meta (it, "title"), "Title");
}

TEST_F (Mp4TagTests, readTags_mp4File_replacesTags) {
    EXPECT_EQ (readTags ("opus.mp4"), 0);
    EXPECT_EQ (pl_find_meta (it, "title"), nullptr);
}

// Fields with several values, in small files which are made here
class Mp4MultiValueTagTests : public ::testing::Test {
protected:
    void SetUp () override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);

        snprintf (_path, sizeof (_path), "/tmp/ddb_mp4tag_test_XXXXXX.m4a");
        int fd = mkstemps (_path, 4);
        ASSERT_NE (fd, -1);
        close (fd);
        writeFile ("");
        _it = pl_item_alloc_init (_path, "aac");
    }

    void TearDown () override {
        pl_item_unref (_it);
        unlink (_path);
        conf_free ();
        ddb_logger_free ();
    }

    static std::string int32 (uint32_t value) {
        return { (char)(value >> 24), (char)(value >> 16), (char)(value >> 8), (char)value };
    }

    static std::string atom (const std::string &type, const std::string &data) {
        return int32 ((uint32_t)data.size () + 8) + type + data;
    }

    // A "data" atom with a text
    static std::string text (const std::string &value) {
        return atom ("data", int32 (1) + int32 (0) + value);
    }

    enum Layout {
        tagsFirst,
        tagsFirstWithPadding,
        tagsLastWithPadding, // the padding is before the audio data
        tagsLast,
        tagsLastButOne, // another atom at the end
        tagsBetweenPadding, // before and after the tags, behind the audio data, and another atom at the end
        tagsAfterOtherAtom, // both before the audio data
    };

    // The atoms at the top of the file, without the audio data
    static std::vector<std::string> otherAtoms () {
        return { atom ("ftyp", "M4A " + int32 (0)), atom ("uuid", "0123456789") };
    }

    // The atom with these fields
    static std::string tags (const std::string &fields) {
        std::string hdlr = atom ("hdlr", int32 (0) + int32 (0) + "mdirappl" + int32 (0) + int32 (0) + std::string (1, '\0'));
        return atom ("udta", atom ("meta", int32 (0) + hdlr + atom ("ilst", fields)));
    }

    // Replaces the test file with one which has the given fields
    void writeFile (const std::string &fields, Layout layout = tagsFirst) {
        std::string udta = tags (fields);
        std::string begin = otherAtoms ()[0] + (layout == tagsAfterOtherAtom ? otherAtoms ()[1] : "");
        bool is_last = layout >= tagsLastWithPadding && layout != tagsAfterOtherAtom;
        std::string padding = layout == tagsFirstWithPadding ? atom ("free", std::string (1000, '\0'))
            : layout == tagsLastWithPadding ? atom ("free", "") : "";
        std::string space = layout == tagsBetweenPadding ? atom ("free", std::string (30, '\0')) : "";
        std::string end = layout == tagsLastButOne || layout == tagsBetweenPadding ? otherAtoms ()[1] : "";
        std::string moov;
        uint32_t audio_offset = 0;
        for (int i = 0; i < 2; i++) { // the size is known after the first time
            std::string stco = atom ("stco", int32 (0) + int32 (1) + int32 (audio_offset));
            moov = atom ("moov", atom ("trak", atom ("mdia", atom ("minf", atom ("stbl", stco)))) + udta);
            audio_offset = (uint32_t)(begin.size () + (is_last ? 0 : moov.size ()) + padding.size () + 8);
        }
        std::ofstream file (_path, std::ios::binary | std::ios::trunc);
        std::string mdat = atom ("mdat", audio ());
        file << begin << (is_last ? padding + mdat + space + moov + space : moov + padding + mdat) << end;
    }

    static std::string audio () {
        return "0123456789abcdef";
    }

    // The audio data at the place which the file names
    std::string audioInFile () {
        std::string content = fileContent ();
        const uint8_t *p = (const uint8_t *)content.data () + content.rfind ("stco") + 12;
        size_t offset = ((size_t)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
        return offset < content.size () ? content.substr (offset, audio ().size ()) : "";
    }

    // All atoms of this type in the file, one after the other
    std::string atomsInFile (const std::string &type) {
        std::string content = fileContent ();
        std::string res;
        for (size_t pos = content.find (type); pos != std::string::npos; pos = content.find (type, pos + 4)) {
            const uint8_t *p = (const uint8_t *)content.data () + pos - 4;
            res += content.substr (pos - 4, ((size_t)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]);
        }
        return res;
    }

    // Changes the title and checks that the given atoms are still the same in the file, for each layout of the file
    void expectKeptAfterWriting (const std::string &type, const std::string &atoms,
                                 const std::vector<Layout> &layouts = { tagsFirst, tagsFirstWithPadding, tagsLastWithPadding }) {
        for (Layout layout : layouts) {
            writeFile (atom ("\xa9nam", text ("Title")) + atoms + atom ("\xa9" "ART", text ("Artist")), layout);
            EXPECT_EQ (atomsInFile (type), atoms);
            EXPECT_EQ (audioInFile (), audio ());

            EXPECT_EQ (mp4_read_metadata ((DB_playItem_t *)_it), 0);
            std::string first;
            for (int i = 0; i < 2; i++) {
                pl_replace_meta (_it, "title", "A longer title");
                EXPECT_EQ (mp4_write_metadata ((DB_playItem_t *)_it), 0);
                EXPECT_EQ (atomsInFile (type), atoms) << "layout " << layout;
                EXPECT_EQ (audioInFile (), audio ()) << "layout " << layout;
                EXPECT_EQ (readValues ("title"), List ({ "A longer title" }));
                EXPECT_EQ (readValues ("artist"), List ({ "Artist" }));
                if (i == 0) {
                    first = fileContent ();
                }
            }
            EXPECT_EQ (fileContent (), first) << "layout " << layout;
        }
    }

    // The atoms at the top of the file. They must follow each other without gaps up to the end.
    std::vector<std::string> topAtoms () {
        std::string content = fileContent ();
        std::vector<std::string> res;
        for (size_t pos = 0; pos < content.size (); pos += res.back ().size ()) {
            const uint8_t *p = (const uint8_t *)content.data () + pos;
            size_t size = pos + 8 <= content.size () ? ((size_t)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3] : 0;
            if (size < 8 || pos + size > content.size ()) {
                ADD_FAILURE () << "no atom at " << pos;
                break;
            }
            res.push_back (content.substr (pos, size));
        }
        return res;
    }

    // Writes a title of this length twice, and checks the whole file
    void expectWritten (Layout layout, size_t title_size) {
        SCOPED_TRACE ("layout " + std::to_string (layout) + ", title " + std::to_string (title_size));
        writeFile (atom ("\xa9nam", text (std::string (100, 'o'))), layout);
        bool has_other = fileContent ().find ("uuid") != std::string::npos;

        for (size_t size : { title_size, title_size, title_size + 1 }) {
            pl_replace_meta (_it, "title", std::string (size, 'n').c_str ());
            ASSERT_EQ (mp4_write_metadata ((DB_playItem_t *)_it), 0);

            std::vector<std::string> atoms = topAtoms ();
            auto count = [&] (const std::string &atom) { return std::count (atoms.begin (), atoms.end (), atom); };
            EXPECT_EQ (count (otherAtoms ()[0]), 1);
            EXPECT_EQ (count (otherAtoms ()[1]), has_other ? 1 : 0);
            EXPECT_EQ (count (atom ("mdat", audio ())), 1);
            EXPECT_EQ (std::count_if (atoms.begin (), atoms.end (), [] (const std::string &a) { return a.compare (4, 4, "moov") == 0; }), 1);
            EXPECT_EQ (audioInFile (), audio ());
            EXPECT_EQ (readValues ("title"), List ({ std::string (size, 'n') }));
        }
    }

    // Changes a part of the file, or appends the new data if the old one is empty
    void replaceInFile (const std::string &from, const std::string &to) {
        std::string content = fileContent ();
        size_t pos = from.empty () ? content.size () : content.find (from);
        ASSERT_NE (pos, std::string::npos);
        content.replace (pos, from.size (), to);
        std::ofstream file (_path, std::ios::binary | std::ios::trunc);
        file << content;
    }

    // The titles must have the same length. Returns the atom with the sizes of the chapters, which says that there are `count`.
    // The other arguments are added to the track of the audio and to the index.
    std::string writeFileWithChapters (const std::vector<std::string> &titles, uint32_t count, const std::string &audio_mdia = "", const std::string &udta = "") {
        std::string ftyp = atom ("ftyp", "M4A " + int32 (0));
        std::string samples;
        for (const std::string &title : titles) {
            samples += std::string (1, '\0') + (char)title.size () + title;
        }
        std::string tkhd = int32 (0) + int32 (0) + int32 (0) + int32 (2) + std::string (68, '\0');
        std::string mdhd = int32 (0) + int32 (0) + int32 (0) + int32 (1000) + int32 (3000) + int32 (0);
        std::string stsd = int32 (0) + int32 (1) + atom ("text", std::string (51, '\0'));
        std::string stts = int32 (0) + int32 (1) + int32 ((uint32_t)titles.size ()) + int32 (1000);
        std::string stsc = int32 (0) + int32 (1) + int32 (1) + int32 ((uint32_t)titles.size ()) + int32 (1);
        std::string stsz = atom ("stsz", int32 (0) + int32 ((uint32_t)titles[0].size () + 2) + int32 (count));
        std::string stco = int32 (0) + int32 (1) + int32 ((uint32_t)ftyp.size () + 8);
        std::string stbl = atom ("stbl", atom ("stsd", stsd) + atom ("stts", stts) + atom ("stsc", stsc) + stsz + atom ("stco", stco));
        std::string audio_trak = atom ("trak", atom ("tref", atom ("chap", int32 (2))) + audio_mdia);
        std::string text_trak = atom ("trak", atom ("tkhd", tkhd) + atom ("mdia", atom ("mdhd", mdhd) + atom ("minf", stbl)));

        std::ofstream file (_path, std::ios::binary | std::ios::trunc);
        file << ftyp << atom ("mdat", samples) << atom ("moov", audio_trak + text_trak + udta);
        return stsz;
    }

    std::vector<std::string> chapterTitles () {
        std::vector<std::string> res;
        DB_FILE *fp = deadbeef->fopen (_path);
        mp4p_file_callbacks_t callbacks = {};
        callbacks.ptrhandle = fp;
        mp4_init_ddb_file_callbacks (&callbacks);
        mp4p_atom_t *mp4file = mp4p_open (&callbacks);
        int count = 0;
        mp4_chapter_t *chapters = mp4_load_chapters (mp4file, mp4p_atom_find (mp4file, "moov/trak"), fp, 0, 44100, &count);
        for (int i = 0; i < count; i++) {
            res.push_back (chapters[i].title ? chapters[i].title : "");
            EXPECT_EQ (chapters[i].startsample, i * 44100);
        }
        mp4_chapters_free (chapters, count);
        mp4p_atom_free_list (mp4file);
        deadbeef->fclose (fp);
        return res;
    }

    void expectRefused () {
        std::string before = fileContent ();
        for (const char *title : { "T", "A longer title" }) {
            pl_replace_meta (_it, "title", title);
            EXPECT_EQ (mp4_write_metadata ((DB_playItem_t *)_it), -1);
            EXPECT_EQ (fileContent (), before);
        }
    }

    // A "data" atom of a picture; 13 is JPEG, 14 is PNG
    static std::string picture (int type, char fill, size_t size) {
        return atom ("data", int32 (type) + int32 (0) + (type == 13 ? "\xff\xd8" : "\x89PNG") + std::string (size, fill));
    }

    std::string fileContent () {
        std::ifstream file (_path, std::ios::binary);
        return std::string (std::istreambuf_iterator<char> (file), std::istreambuf_iterator<char> ());
    }

    static std::vector<std::string> values (playItem_t *it, const char *key) {
        std::vector<std::string> res;
        DB_metaInfo_t *meta = pl_meta_for_key (it, key);
        if (meta) {
            for (const char *p = meta->value; p < meta->value + meta->valuesize; p += strlen (p) + 1) {
                res.push_back (p);
            }
        }
        return res;
    }

    // Returns the values of the field in the file
    std::vector<std::string> readValues (const char *key) {
        playItem_t *it = pl_item_alloc_init (_path, "aac");
        EXPECT_EQ (mp4_read_metadata ((DB_playItem_t *)it), 0);
        std::vector<std::string> res = values (it, key);
        pl_item_unref (it);
        return res;
    }

    // Writes the values twice, as they are read from the file the second time, and returns those in the file
    std::vector<std::string> writeAndReadValues (const char *key, const std::vector<std::string> &list) {
        pl_delete_all_meta (_it);
        for (const std::string &value : list) {
            pl_append_meta (_it, key, value.c_str ());
        }
        for (int i = 0; i < 2; i++) {
            EXPECT_EQ (mp4_write_metadata ((DB_playItem_t *)_it), 0);
            EXPECT_EQ (mp4_read_metadata ((DB_playItem_t *)_it), 0);
        }
        return readValues (key);
    }

    typedef std::vector<std::string> List;
    char _path[64];
    playItem_t *_it = nullptr;
};

TEST_F (Mp4MultiValueTagTests, writeText_severalValues_allAreRead) {
    EXPECT_EQ (writeAndReadValues ("artist", { "One", "Two", "Three" }), List ({ "One", "Two", "Three" }));
    EXPECT_EQ (writeAndReadValues ("composer", { "One", "Two" }), List ({ "One", "Two" }));
}

TEST_F (Mp4MultiValueTagTests, writeCustomField_severalValues_allAreRead) {
    EXPECT_EQ (writeAndReadValues ("mood", { "One", "Two" }), List ({ "One", "Two" }));
    EXPECT_EQ (writeAndReadValues ("musicbrainz_trackid", { "One", "Two" }), List ({ "One", "Two" }));
}

TEST_F (Mp4MultiValueTagTests, writeGenre_severalValues_allAreRead) {
    EXPECT_EQ (writeAndReadValues ("genre", { "One", "Two" }), List ({ "One", "Two" }));
    // with names from the list of genres, which have numbers
    EXPECT_EQ (writeAndReadValues ("genre", { "Rock", "Two" }), List ({ "Rock", "Two" }));
    EXPECT_EQ (writeAndReadValues ("genre", { "One", "Rock" }), List ({ "One", "Rock" }));
    EXPECT_EQ (writeAndReadValues ("genre", { "Rock", "Pop" }), List ({ "Rock", "Pop" }));
}

TEST_F (Mp4MultiValueTagTests, writeGenre_oneValue_formatStays) {
    EXPECT_EQ (writeAndReadValues ("genre", { "Rock" }), List ({ "Rock" }));
    EXPECT_NE (fileContent ().find ("gnre"), std::string::npos);
    EXPECT_EQ (writeAndReadValues ("genre", { "One" }), List ({ "One" }));
    EXPECT_NE (fileContent ().find ("\xa9gen"), std::string::npos);
    EXPECT_EQ (fileContent ().find ("gnre"), std::string::npos);
}

TEST_F (Mp4MultiValueTagTests, writeNumber_severalValues_allAreRead) {
    EXPECT_EQ (writeAndReadValues ("bpm", { "100", "120" }), List ({ "100", "120" }));
}

// Other programs write one atom for the field, with a "data" atom for each value
TEST_F (Mp4MultiValueTagTests, readAtomsWithSeveralValues_allAreReadAndKept) {
    std::string custom = atom ("mean", int32 (0) + "org.example") + atom ("name", int32 (0) + "MOOD") + text ("Calm") + text ("Dark");
    writeFile (atom ("\xa9" "ART", text ("One") + text ("Two") + text ("Three")) + atom ("\xa9gen", text ("Rock") + text ("Other One"))
        + atom ("----", custom) + atom ("\xa9nam", text ("Title")));

    for (int i = 0; i < 2; i++) {
        EXPECT_EQ (readValues ("artist"), List ({ "One", "Two", "Three" }));
        EXPECT_EQ (readValues ("genre"), List ({ "Rock", "Other One" }));
        EXPECT_EQ (readValues ("mood"), List ({ "Calm", "Dark" }));
        EXPECT_EQ (readValues ("title"), List ({ "Title" }));

        EXPECT_EQ (mp4_read_metadata ((DB_playItem_t *)_it), 0);
        EXPECT_EQ (mp4_write_metadata ((DB_playItem_t *)_it), 0);
    }
}

TEST_F (Mp4MultiValueTagTests, writeTags_severalPictures_allAreKept) {
    expectKeptAfterWriting ("covr", atom ("covr", picture (13, 'a', 300) + picture (14, 'b', 501)));
    expectKeptAfterWriting ("covr", atom ("covr", picture (14, 'a', 300) + picture (13, 'b', 2000) + picture (13, 'c', 7)));
    expectKeptAfterWriting ("covr", atom ("covr", picture (13, 'a', 300)) + atom ("covr", picture (14, 'b', 40) + picture (13, 'c', 50)));
}

TEST_F (Mp4MultiValueTagTests, writeTags_onePictureOrNone_isKept) {
    expectKeptAfterWriting ("covr", atom ("covr", picture (13, 'a', 300)));
    expectKeptAfterWriting ("covr", "");
}

TEST_F (Mp4MultiValueTagTests, writeTags_unknownFieldsWithSeveralValues_allAreKept) {
    expectKeptAfterWriting ("soar", atom ("soar", text ("One") + text ("Two")));
    std::string name = atom ("mean", int32 (0) + "org.example") + atom ("name", int32 (0) + "DATA");
    std::string binary = atom ("data", int32 (0) + int32 (0) + "1234") + atom ("data", int32 (0) + int32 (0) + "56");
    expectKeptAfterWriting ("----", atom ("----", name + binary));
}

// Bytes which mp4p can't parse as a field, so it keeps them as they are. As its structure they would be a custom field with
// a data type, where 1 is text, and with this pointer to the name.
static std::string
damagedField (int data_type, char pointer) {
    return std::string ("\1\0\0\0" "\0\0\0\0", 8) + (char)data_type + std::string (7, '\0') + std::string (8, pointer)
        + std::string (24, '\0');
}

TEST_F (Mp4MultiValueTagTests, writeTags_damagedUnknownFields_areKept) {
    for (char pointer : { '\0', '\1' }) {
        for (const char *type : { "soar", "covr", "----" }) {
            expectKeptAfterWriting (type, atom (type, damagedField (1, pointer)));
        }
    }
    expectKeptAfterWriting ("soar", atom ("soar", "x"));
}

TEST_F (Mp4MultiValueTagTests, writeTags_damagedKnownField_isReplaced) {
    for (int data_type : { 0, 1 }) {
        writeFile (atom ("\xa9nam", damagedField (data_type, '\0')) + atom ("\xa9" "ART", text ("Artist")));
        EXPECT_EQ (mp4_read_metadata ((DB_playItem_t *)_it), 0);
        EXPECT_EQ (readValues ("title"), List ());
        pl_replace_meta (_it, "title", "New");
        EXPECT_EQ (mp4_write_metadata ((DB_playItem_t *)_it), 0);
        EXPECT_EQ (atomsInFile ("\xa9nam"), atom ("\xa9nam", text ("New")));
        EXPECT_EQ (readValues ("artist"), List ({ "Artist" }));
        EXPECT_EQ (audioInFile (), audio ());
    }
}

// Longer than the old tags, shorter, a little shorter (no place for padding), and as long as them
#define EXPECT_WRITTEN(layout)                          \
    for (size_t size : { 3000, 150, 1, 97, 100 }) {     \
        expectWritten (layout, size);                   \
    }

TEST_F (Mp4MultiValueTagTests, writeTags_tagsBeforeAudio_fileIsValid) {
    EXPECT_WRITTEN (tagsFirst);
    EXPECT_WRITTEN (tagsFirstWithPadding);
}

TEST_F (Mp4MultiValueTagTests, writeTags_tagsAfterOtherAtomBeforeAudio_fileIsValid) {
    EXPECT_WRITTEN (tagsAfterOtherAtom);
}

TEST_F (Mp4MultiValueTagTests, writeTags_paddingBeforeAudioAndTagsAfterIt_fileIsValid) {
    EXPECT_WRITTEN (tagsLastWithPadding);
}

TEST_F (Mp4MultiValueTagTests, writeTags_tagsAfterAudio_fileIsValid) {
    EXPECT_WRITTEN (tagsLast);
}

TEST_F (Mp4MultiValueTagTests, writeTags_tagsAfterAudioBeforeOtherAtom_fileIsValid) {
    EXPECT_WRITTEN (tagsLastButOne);
}

TEST_F (Mp4MultiValueTagTests, writeTags_tagsWithPaddingAroundAfterAudio_fileIsValid) {
    EXPECT_WRITTEN (tagsBetweenPadding);
}

TEST_F (Mp4MultiValueTagTests, writeTags_audioWith64BitSize_failsAndKeepsFile) {
    std::string mdat = int32 (1) + "mdat" + int32 (0) + int32 (32) + audio ();
    for (Layout layout : { tagsFirst, tagsFirstWithPadding, tagsAfterOtherAtom }) {
        writeFile (atom ("\xa9nam", text ("Title")), layout);
        replaceInFile (atom ("mdat", audio ()), mdat);
        expectRefused ();
    }
}

// The tags can't be moved behind such audio data, since they would become a part of it
TEST_F (Mp4MultiValueTagTests, writeTags_audioReachesToEndOfFile_failsAndKeepsFile) {
    for (Layout layout : { tagsFirst, tagsFirstWithPadding }) {
        writeFile (atom ("\xa9nam", text ("Title")), layout);
        replaceInFile (atom ("mdat", audio ()), int32 (0) + "mdat" + audio ());
        EXPECT_EQ (readValues ("title"), List ({ "Title" }));
        expectRefused ();
    }
}

TEST_F (Mp4MultiValueTagTests, loadChapters_titlesOfSameLength_areReadAndKeptWhenWritingTags) {
    const List titles = { "One", "Two", "Six" };
    std::string stsz = writeFileWithChapters (titles, 3);
    EXPECT_EQ (chapterTitles (), titles);

    pl_replace_meta (_it, "title", "New");
    EXPECT_EQ (mp4_write_metadata ((DB_playItem_t *)_it), 0);
    EXPECT_EQ (readValues ("title"), List ({ "New" }));
    EXPECT_EQ (atomsInFile ("stsz"), stsz);
    EXPECT_EQ (chapterTitles (), titles);
}

TEST_F (Mp4MultiValueTagTests, loadChapters_moreChaptersThanFitInFile_noneAreRead) {
    writeFileWithChapters ({ "One", "Two", "Six" }, 0xffffffff);
    EXPECT_EQ (chapterTitles (), List ());
}

TEST_F (Mp4MultiValueTagTests, writeTags_readOnlyFile_failsAndKeepsFile) {
    writeFile (atom ("\xa9nam", text ("Title")));
    ASSERT_EQ (chmod (_path, 0444), 0);
    if (access (_path, W_OK) == 0) {
        GTEST_SKIP () << "root can write to all files";
    }
    expectRefused ();
}

TEST_F (Mp4MultiValueTagTests, writeTags_audioIsIncomplete_failsAndKeepsFile) {
    writeFile (atom ("\xa9nam", text ("Title")));
    replaceInFile (audio (), audio ().substr (0, 10));
    expectRefused ();
}

TEST_F (Mp4MultiValueTagTests, writeTags_otherDataAtTheEnd_failsAndKeepsFile) {
    for (const std::string &end : { "TAG" + std::string (125, ' '), std::string (5000, '\0') + "x", std::string ("x") }) {
        for (Layout layout : { tagsFirst, tagsLast }) {
            writeFile (atom ("\xa9nam", text ("Title")), layout);
            replaceInFile ("", end);
            expectRefused ();
        }
    }
}

TEST_F (Mp4MultiValueTagTests, writeTags_zerosAtTheEnd_areRemoved) {
    for (size_t size : { 1, 7, 8, 5000 }) {
        writeFile (atom ("\xa9nam", text ("Title")));
        replaceInFile ("", std::string (size, '\0'));
        pl_replace_meta (_it, "title", "New");
        EXPECT_EQ (mp4_write_metadata ((DB_playItem_t *)_it), 0);
        EXPECT_EQ (readValues ("title"), List ({ "New" }));
        EXPECT_EQ (audioInFile (), audio ());
        EXPECT_EQ (topAtoms ().size (), 4); // ftyp, free, mdat, moov, and nothing else
    }
}

TEST_F (Mp4MultiValueTagTests, readAtomWithDamagedSecondValue_firstValueIsRead) {
    std::string second = text ("Two");
    second[3] = 100; // longer than the field
    writeFile (atom ("\xa9" "ART", text ("One") + second) + atom ("\xa9nam", text ("Title") + std::string (5, '\0')));

    EXPECT_EQ (readValues ("artist"), List ({ "One" }));
    EXPECT_EQ (readValues ("title"), List ({ "Title" }));
}

// The tracks which the plugins make from the chapters of a file. The parameter is the format of the audio.
class Mp4ChapterTests : public Mp4MultiValueTagTests, public ::testing::WithParamInterface<const char *> {
protected:
    void SetUp () override {
        Mp4MultiValueTagTests::SetUp ();
        _plt = plt_alloc ("test");
    }

    void TearDown () override {
        plt_free (_plt);
        Mp4MultiValueTagTests::TearDown ();
    }

    static std::string int16 (uint16_t value) {
        return { (char)(value >> 8), (char)value };
    }

    // Three seconds of audio
    static std::string audioMdia (bool is_aac) {
        const std::string start = std::string (6, '\0') + int16 (1) + std::string (8, '\0');
        // the number of the channels, the size of the samples, and the sample rate
        std::string format = is_aac ? int16 (2) + int16 (16) + int16 (0) + int32 (44100) + int16 (0)
            : int16 (2) + int16 (4096) + int16 (16) + int32 (44100) + std::string (14, '\0');
        if (is_aac) {
            std::string esds = int32 (0) + std::string (3, '\0') + std::string ("\x04\x11\x40\x15", 4) + std::string (11, '\0') + std::string ("\x05\x02\x12\x10", 4);
            format += atom ("esds", esds);
        }
        std::string stbl = atom ("stsd", int32 (0) + int32 (1) + atom (is_aac ? "mp4a" : "alac", start + format))
            + atom ("stts", int32 (0) + int32 (1) + int32 (3) + int32 (44100))
            + atom ("stsc", int32 (0) + int32 (1) + int32 (1) + int32 (3) + int32 (1))
            + atom ("stsz", int32 (0) + int32 (1) + int32 (3))
            + atom ("stco", int32 (0) + int32 (1) + int32 (0));
        std::string mdhd = int32 (0) + int32 (0) + int32 (0) + int32 (44100) + int32 (3 * 44100) + int32 (0);
        return atom ("mdia", atom ("mdhd", mdhd) + atom ("minf", atom ("stbl", stbl)));
    }

    static std::string titleField () {
        return atom ("\xa9nam", text ("Book"));
    }

    // The number of the track is 7 of 12
    static std::string otherFields () {
        return atom ("\xa9" "ART", text ("Artist")) + atom ("\xa9" "alb", text ("Album")) + atom ("\xa9gen", text ("Genre"))
            + atom ("trkn", atom ("data", int32 (0) + int32 (0) + int16 (0) + int16 (7) + int16 (12) + int16 (0)));
    }

    // Makes the file, and adds it to the playlist with the plugin
    void addFile (const std::string &fields) {
        bool is_aac = !strcmp (GetParam (), "aac");
        writeFileWithChapters ({ "One", "Two", "Six" }, 3, audioMdia (is_aac), tags (fields));
        DB_decoder_t *decoder = (DB_decoder_t *)(is_aac ? aac_load (deadbeef) : alac_load (deadbeef));
        decoder->insert ((ddb_playlist_t *)_plt, NULL, _path);
        ASSERT_EQ (plt_get_item_count (_plt, PL_MAIN), 3);
    }

    playItem_t *firstTrack () {
        return _plt->head[PL_MAIN];
    }

    playlist_t *_plt;
};

INSTANTIATE_TEST_SUITE_P (, Mp4ChapterTests, ::testing::Values ("aac", "alac"));

TEST_P (Mp4ChapterTests, insertFile_tracksHaveTagsOfFileAndTitlesOfChapters) {
    addFile (titleField () + otherFields ());
    const char *titles[] = { "One", "Two", "Six" };
    playItem_t *it = firstTrack ();
    for (const char *title : titles) {
        EXPECT_EQ (values (it, "title"), List ({ title }));
        EXPECT_EQ (values (it, "artist"), List ({ "Artist" }));
        EXPECT_EQ (values (it, "album"), List ({ "Album" }));
        EXPECT_EQ (values (it, "genre"), List ({ "Genre" }));
        it = it->next[PL_MAIN];
    }
}

TEST_P (Mp4ChapterTests, writeTags_changedAlbum_otherTagsOfFileStay) {
    addFile (titleField () + otherFields ());
    pl_replace_meta (firstTrack (), "album", "New");
    ASSERT_EQ (mp4_write_metadata ((DB_playItem_t *)firstTrack ()), 0);
    EXPECT_EQ (readValues ("album"), List ({ "New" }));
    EXPECT_EQ (readValues ("title"), List ({ "Book" }));
    EXPECT_EQ (readValues ("artist"), List ({ "Artist" }));
    EXPECT_EQ (readValues ("genre"), List ({ "Genre" }));
    EXPECT_EQ (readValues ("track"), List ({ "7" }));
    EXPECT_EQ (readValues ("numtracks"), List ({ "12" }));
    EXPECT_EQ (chapterTitles (), List ({ "One", "Two", "Six" }));
}

TEST_P (Mp4ChapterTests, writeTags_fileWithoutTitle_getsNone) {
    addFile (atom ("\xa9" "alb", text ("Album")));
    pl_replace_meta (firstTrack (), "album", "New");
    ASSERT_EQ (mp4_write_metadata ((DB_playItem_t *)firstTrack ()), 0);
    EXPECT_EQ (readValues ("album"), List ({ "New" }));
    EXPECT_EQ (readValues ("title"), List ());
    EXPECT_EQ (readValues ("track"), List ());
}

// The title of a chapter isn't in the tags. It is changed in the playlist only.
TEST_P (Mp4ChapterTests, writeTrack_changedTitleOfChapter_staysInPlaylistAndIsNotTheTitleOfFile) {
    addFile (titleField () + otherFields ());
    std::string track_number = pl_find_meta (firstTrack (), "track");
    pl_replace_meta (firstTrack (), "title", "Renamed");
    pl_replace_meta (firstTrack (), "album", "New");

    DB_decoder_t *decoders[] = { (DB_decoder_t *)alac_load (deadbeef), (DB_decoder_t *)aac_load (deadbeef), NULL };
    static DB_decoder_t **decoder_list;
    decoder_list = decoders;
    DB_functions_t *saved_api = deadbeef;
    DB_functions_t api = *deadbeef;
    api.plug_get_decoder_list = [] { return decoder_list; };
    deadbeef = &api;
    int res = trkproperties_write_track ((DB_playItem_t *)firstTrack ());
    deadbeef = saved_api;

    EXPECT_EQ (res, 0);
    EXPECT_EQ (values (firstTrack (), "title"), List ({ "Renamed" }));
    EXPECT_EQ (values (firstTrack (), "track"), List ({ track_number }));
    EXPECT_EQ (values (firstTrack (), "album"), List ({ "New" }));
    EXPECT_EQ (readValues ("title"), List ({ "Book" }));
    EXPECT_EQ (readValues ("track"), List ({ "7" }));
}

// Older versions added the chapters of an AAC file without the tags of the file
TEST_P (Mp4ChapterTests, writeTrack_playlistOfOlderVersion_tagsOfFileStay) {
    addFile (titleField () + otherFields ());
    for (const char *key : { "artist", "album", "genre", "numtracks" }) {
        pl_delete_meta (firstTrack (), key);
    }
    DB_playItem_t *edited = deadbeef->pl_item_alloc ();
    deadbeef->pl_item_copy (edited, (DB_playItem_t *)firstTrack ());
    deadbeef->pl_replace_meta (edited, "album", "New");

    DB_decoder_t *decoders[] = { (DB_decoder_t *)alac_load (deadbeef), (DB_decoder_t *)aac_load (deadbeef), NULL };
    static DB_decoder_t **decoder_list;
    decoder_list = decoders;
    DB_functions_t *saved_api = deadbeef;
    DB_functions_t api = *deadbeef;
    api.plug_get_decoder_list = [] { return decoder_list; };
    deadbeef = &api;
    trkproperties_add_tags_of_file (edited, (DB_playItem_t *)firstTrack ());
    int res = trkproperties_write_track (edited);
    deadbeef = saved_api;
    deadbeef->pl_item_unref (edited);

    EXPECT_EQ (res, 0);
    EXPECT_EQ (readValues ("title"), List ({ "Book" }));
    EXPECT_EQ (readValues ("artist"), List ({ "Artist" }));
    EXPECT_EQ (readValues ("album"), List ({ "New" }));
    EXPECT_EQ (readValues ("genre"), List ({ "Genre" }));
}

// MP4 files which have APEv2 or ID3 tags too. Each field is taken from the MP4 tag, and the other tags only add the
// fields which it doesn't have.
class Mp4OtherTagsTests : public Mp4ChapterTests {
protected:
    typedef std::vector<std::pair<const char *, const char *>> Fields;

    // Makes a file with these fields in the MP4 tag, or without that tag
    void writeMp4 (const std::string &fields, int chapters = 0) {
        bool is_aac = !strcmp (GetParam (), "aac");
        writeFileWithChapters ({ "One", "Two", "Six" }, chapters, audioMdia (is_aac), fields.empty () ? "" : tags (fields));
    }

    // Adds a tag of another kind to the file
    void addTag (uint32_t flags, const Fields &fields, float trackgain = 0, float albumgain = 0) {
        playItem_t *it = pl_item_alloc_init (_path, "aac");
        for (auto &field : fields) {
            pl_append_meta (it, field.first, field.second);
        }
        if (trackgain != 0) {
            pl_set_item_replaygain (it, DDB_REPLAYGAIN_TRACKGAIN, trackgain);
        }
        if (albumgain != 0) {
            pl_set_item_replaygain (it, DDB_REPLAYGAIN_ALBUMGAIN, albumgain);
        }
        ASSERT_EQ (junk_rewrite_tags (it, flags, 4, "cp1252"), 0);
        pl_item_unref (it);
    }

    // The first track which the plugin adds to the playlist
    playItem_t *insert () {
        DB_decoder_t *decoder = (DB_decoder_t *)(!strcmp (GetParam (), "aac") ? aac_load (deadbeef) : alac_load (deadbeef));
        decoder->insert ((ddb_playlist_t *)_plt, NULL, _path);
        return firstTrack ();
    }

    static std::string value (playItem_t *it, const char *key) {
        std::string res;
        for (const std::string &v : values (it, key)) {
            res += (res.empty () ? "" : ";") + v;
        }
        return res;
    }

    static std::string field (const char *type, const char *value) {
        return atom (type, text (value));
    }

    static std::string customField (const std::string &name, const std::string &value) {
        return atom ("----", atom ("mean", int32 (0) + "org.example") + atom ("name", int32 (0) + name) + text (value));
    }

    std::string mp4Fields () {
        return field ("\xa9nam", "Mp4") + field ("\xa9" "ART", "Mp4 artist")
            + atom ("trkn", atom ("data", int32 (0) + int32 (0) + int16 (0) + int16 (7) + int16 (0) + int16 (0)))
            + customField ("replaygain_track_gain", "-1.00 dB");
    }

    const Fields otherFields = { { "title", "Other" }, { "artist", "Other artist" }, { "composer", "Composer" },
                                 { "track", "3" }, { "numtracks", "9" } };

    void expectMergedTags (playItem_t *it) {
        EXPECT_EQ (value (it, "title"), "Mp4");
        EXPECT_EQ (value (it, "artist"), "Mp4 artist");
        EXPECT_EQ (value (it, "composer"), "Composer");
        // the number and the total are one field
        EXPECT_EQ (value (it, "track"), "7");
        EXPECT_EQ (value (it, "numtracks"), "");
        EXPECT_STREQ (pl_find_meta (it, ":REPLAYGAIN_TRACKGAIN"), "-1.00 dB");
        EXPECT_STREQ (pl_find_meta (it, ":REPLAYGAIN_ALBUMGAIN"), "-3.00 dB");
    }
};

INSTANTIATE_TEST_SUITE_P (, Mp4OtherTagsTests, ::testing::Values ("aac", "alac"));

TEST_P (Mp4OtherTagsTests, insertFile_mp4AndApeTag_mp4TagWins) {
    writeMp4 (mp4Fields ());
    addTag (JUNK_WRITE_APEV2, otherFields, -2, -3);
    expectMergedTags (insert ());
    EXPECT_EQ (plt_get_item_count (_plt, PL_MAIN), 1);
}

TEST_P (Mp4OtherTagsTests, insertFile_mp4AndId3Tags_mp4TagWins) {
    writeMp4 (mp4Fields ());
    addTag (JUNK_WRITE_ID3V1, { { "title", "V1" }, { "album", "V1 album" } });
    addTag (JUNK_WRITE_ID3V2, otherFields, -2, -3);
    playItem_t *it = insert ();
    expectMergedTags (it);
    EXPECT_EQ (value (it, "album"), "V1 album");
}

TEST_P (Mp4OtherTagsTests, readTags_mp4AndApeTag_mp4TagWins) {
    writeMp4 (mp4Fields ());
    addTag (JUNK_WRITE_APEV2, otherFields, -2, -3);
    pl_replace_meta (_it, "comment", "Old");
    ASSERT_EQ (mp4_read_metadata ((DB_playItem_t *)_it), 0);
    expectMergedTags (_it);
    EXPECT_EQ (value (_it, "comment"), "");
}

TEST_P (Mp4OtherTagsTests, insertFileWithChapters_mp4AndApeTag_mp4TagWins) {
    writeMp4 (mp4Fields (), 3);
    addTag (JUNK_WRITE_APEV2, otherFields);
    playItem_t *it = insert ();
    ASSERT_EQ (plt_get_item_count (_plt, PL_MAIN), 3);
    EXPECT_EQ (value (it, "title"), "One");
    EXPECT_EQ (value (it, "artist"), "Mp4 artist");
    EXPECT_EQ (value (it, "composer"), "Composer");

    ASSERT_EQ (mp4_read_metadata ((DB_playItem_t *)it), 0);
    EXPECT_EQ (value (it, "title"), "One");
    EXPECT_EQ (value (it, "artist"), "Mp4 artist");
}

TEST_P (Mp4OtherTagsTests, insertAndReadTags_apeTagWithoutMp4Tag_showsItsValues) {
    writeMp4 ("");
    addTag (JUNK_WRITE_APEV2, otherFields, -2);
    playItem_t *it = insert ();
    EXPECT_EQ (value (it, "title"), "Other");
    EXPECT_EQ (value (it, "composer"), "Composer");

    ASSERT_EQ (mp4_read_metadata ((DB_playItem_t *)_it), 0);
    EXPECT_EQ (value (_it, "title"), "Other");
    EXPECT_EQ (value (_it, "numtracks"), "9");
    EXPECT_STREQ (pl_find_meta (_it, ":REPLAYGAIN_TRACKGAIN"), "-2.00 dB");
}

TEST_F (Mp4MultiValueTagTests, writeTags_shownFileSizeIsTheNewOne) {
    writeFile (atom ("\xa9nam", text ("Title")));
    pl_add_meta (_it, ":FILE_SIZE", "1");
    pl_add_meta (_it, "title", "A title which makes the file larger");
    ASSERT_EQ (mp4_write_metadata ((DB_playItem_t *)_it), 0);
    EXPECT_EQ (std::string (pl_find_meta (_it, ":FILE_SIZE")), std::to_string (fileContent ().size ()));
}

TEST_F (Mp4MultiValueTagTests, writeTags_failed_keepsTheShownFileSize) {
    writeFile (atom ("\xa9nam", text ("Title")));
    std::ofstream (_path, std::ios::binary | std::ios::trunc) << "not an mp4 file";
    pl_add_meta (_it, ":FILE_SIZE", "1");
    pl_add_meta (_it, "title", "New");
    EXPECT_EQ (mp4_write_metadata ((DB_playItem_t *)_it), -1);
    EXPECT_STREQ (pl_find_meta (_it, ":FILE_SIZE"), "1");
}
