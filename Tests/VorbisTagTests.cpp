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

// The tags of Ogg Vorbis files, and the library which writes them for all Ogg files. The files are made by the tests: a
// stream with the smallest possible headers, and with a few packets of silence.

// (the headers of the player define macros "min" and "max", so they come last)
#include <climits>
#include <csignal>
#include <cstring>
#include <dirent.h>
#include <fstream>
#include <gtest/gtest.h>
#include <iterator>
#include <string>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include <vorbis/vorbisfile.h>
#include "LongPath.h"
#include "conf.h"
#include "playlist.h"
#include "plmeta.h"
#include "plugins.h"
#include "vfs.h"
#include <deadbeef/common.h>
extern "C" {
#include "../plugins/liboggedit/oggedit.h"
}

extern "C" DB_plugin_t *
vorbis_load (DB_functions_t *api);

typedef std::vector<std::string> Comments;
typedef std::vector<std::string> Packets;

class VorbisTagTests: public ::testing::Test {
protected:
    void SetUp() override {
        conf_init ();
        conf_enable_saving (0);
        plugin = (DB_decoder_t *)vorbis_load (plug_get_api ());
        ASSERT_NE(mkdtemp (folder), nullptr);
        path = std::string (folder) + "/test.ogg";
        it = pl_item_alloc_init (path.c_str (), "stdogg");
    }

    void TearDown() override {
        pl_item_unref (it);
        unlink (path.c_str ());
        rmdir (folder);
        conf_free ();
    }

    static std::string packetData (oggpack_buffer *bits) {
        std::string res ((const char *)oggpack_get_buffer (bits), oggpack_bytes (bits));
        oggpack_writeclear (bits);
        return res;
    }

    static void writeString (oggpack_buffer *bits, const std::string &s) {
        for (char c : s) {
            oggpack_write (bits, (unsigned char)c, 8);
        }
    }

    static std::string identificationHeader () {
        oggpack_buffer bits;
        oggpack_writeinit (&bits);
        writeString (&bits, "\x01vorbis");
        oggpack_write (&bits, 0, 32); // version
        oggpack_write (&bits, 1, 8); // channels
        oggpack_write (&bits, 44100, 32);
        for (int i = 0; i < 3; i++) {
            oggpack_write (&bits, 0, 32); // bitrates
        }
        oggpack_write (&bits, 8, 4); // blocks of 256 and 2048 samples
        oggpack_write (&bits, 11, 4);
        oggpack_write (&bits, 1, 1);
        return packetData (&bits);
    }

    static std::string commentHeader (const Comments &comments) {
        const std::string vendor = "vendor";
        oggpack_buffer bits;
        oggpack_writeinit (&bits);
        writeString (&bits, "\x03vorbis");
        oggpack_write (&bits, vendor.size (), 32);
        writeString (&bits, vendor);
        oggpack_write (&bits, comments.size (), 32);
        for (const std::string &comment : comments) {
            oggpack_write (&bits, comment.size (), 32);
            writeString (&bits, comment);
        }
        oggpack_write (&bits, 1, 1);
        return packetData (&bits);
    }

    // One codebook, floor, residue, mapping and mode
    static std::string setupHeader () {
        oggpack_buffer bits;
        oggpack_writeinit (&bits);
        writeString (&bits, "\x05vorbis");
        oggpack_write (&bits, 0, 8);
        oggpack_write (&bits, 0x564342, 24); // codebook
        oggpack_write (&bits, 1, 16); // dimensions
        oggpack_write (&bits, 2, 24); // entries
        oggpack_write (&bits, 0, 1);
        oggpack_write (&bits, 0, 1);
        oggpack_write (&bits, 0, 5); // the lengths of the two entries: 1
        oggpack_write (&bits, 0, 5);
        oggpack_write (&bits, 0, 4);
        oggpack_write (&bits, 0, 6); // time
        oggpack_write (&bits, 0, 16);
        oggpack_write (&bits, 0, 6); // floor
        oggpack_write (&bits, 1, 16); // type
        oggpack_write (&bits, 0, 5); // partitions
        oggpack_write (&bits, 0, 2);
        oggpack_write (&bits, 4, 4);
        oggpack_write (&bits, 0, 6); // residue
        oggpack_write (&bits, 0, 16); // type
        oggpack_write (&bits, 0, 24); // begin
        oggpack_write (&bits, 0, 24); // end
        oggpack_write (&bits, 0, 24);
        oggpack_write (&bits, 0, 6);
        oggpack_write (&bits, 0, 8);
        oggpack_write (&bits, 0, 4);
        oggpack_write (&bits, 0, 6); // mapping
        oggpack_write (&bits, 0, 16);
        oggpack_write (&bits, 0, 4);
        oggpack_write (&bits, 0, 24);
        oggpack_write (&bits, 0, 6); // mode
        oggpack_write (&bits, 0, 1);
        oggpack_write (&bits, 0, 32);
        oggpack_write (&bits, 0, 8);
        oggpack_write (&bits, 1, 1);
        return packetData (&bits);
    }

    static void addPacket (ogg_stream_state *os, const std::string &data, int number, ogg_int64_t position, bool last) {
        ogg_packet packet = {};
        packet.packet = (unsigned char *)data.data ();
        packet.bytes = (long)data.size ();
        packet.b_o_s = number == 0;
        packet.e_o_s = last;
        packet.granulepos = position;
        packet.packetno = number;
        ogg_stream_packetin (os, &packet);
    }

    static std::string pages (ogg_stream_state *os) {
        std::string res;
        ogg_page page;
        while (ogg_stream_flush (os, &page)) {
            res.append ((const char *)page.header, page.header_len);
            res.append ((const char *)page.body, page.body_len);
        }
        return res;
    }

    // Returns a complete stream. With a second stream, the first page of that one comes first, and its data at the end.
    static std::string stream (int serial, const Comments &comments, bool multiplexed = false) {
        std::string res;
        ogg_stream_state other;
        if (multiplexed) {
            ogg_stream_init (&other, serial + 1000);
            addPacket (&other, std::string ("fishead\0", 8) + std::string (72, '\0'), 0, 0, false);
            res += pages (&other);
        }

        ogg_stream_state os;
        ogg_stream_init (&os, serial);
        addPacket (&os, identificationHeader (), 0, 0, false);
        res += pages (&os);
        addPacket (&os, commentHeader (comments), 1, 0, false);
        addPacket (&os, setupHeader (), 2, 0, false);
        res += pages (&os);
        for (int i = 0; i < 4; i++) {
            addPacket (&os, std::string (1, '\0'), 3 + i, i * 128, i == 3);
        }
        const std::string audio = pages (&os);
        ogg_stream_clear (&os);

        if (multiplexed) {
            addPacket (&other, "other data", 1, 1, true);
            res += pages (&other);
            ogg_stream_clear (&other);
        }
        return res + audio;
    }

    // Returns a stream of any codec: each of the headers begins on a page of its own. After the headers, the pages of
    // the remains follow, if given: without the first one, as older versions have left them in the file.
    static std::string streamOfPackets (const Packets &headers, const Packets &data, const Packets &remains = {}) {
        std::string res;
        ogg_stream_state os;
        ogg_stream_init (&os, 1);
        int number = 0;
        for (const std::string &packet : headers) {
            addPacket (&os, packet, number++, 0, false);
            res += pages (&os);
        }
        if (!remains.empty ()) {
            ogg_stream_state old;
            ogg_stream_init (&old, 1);
            old.b_o_s = 1;
            old.pageno = os.pageno - 1;
            for (const std::string &packet : remains) {
                addPacket (&old, packet, number++, 0, false);
            }
            ogg_page page;
            ogg_stream_flush (&old, &page);
            res += pages (&old);
            os.pageno = old.pageno;
            ogg_stream_clear (&old);
        }
        for (size_t i = 0; i < data.size (); i++) {
            addPacket (&os, data[i], number++, (i + 1) * 128, i == data.size () - 1);
        }
        res += pages (&os);
        ogg_stream_clear (&os);
        return res;
    }

    // Returns all packets of the first stream in the file
    Packets readPackets () {
        std::ifstream f (path, std::ios::binary);
        const std::string data ((std::istreambuf_iterator<char> (f)), std::istreambuf_iterator<char> ());
        ogg_sync_state sync;
        ogg_sync_init (&sync);
        memcpy (ogg_sync_buffer (&sync, (long)data.size ()), data.data (), data.size ());
        ogg_sync_wrote (&sync, (long)data.size ());

        Packets res;
        ogg_stream_state os;
        ogg_page page;
        bool started = false;
        while (ogg_sync_pageout (&sync, &page) == 1) {
            if (!started) {
                ogg_stream_init (&os, ogg_page_serialno (&page));
                started = true;
            }
            ogg_stream_pagein (&os, &page);
            ogg_packet packet;
            int status;
            while ((status = ogg_stream_packetout (&os, &packet)) != 0) {
                res.push_back (status == 1 ? std::string ((char *)packet.packet, packet.bytes) : "a page is missing");
            }
        }
        if (started) {
            ogg_stream_clear (&os);
        }
        ogg_sync_clear (&sync);
        return res;
    }

    size_t fileSize () {
        std::ifstream f (path, std::ios::binary | std::ios::ate);
        return (size_t)f.tellg ();
    }

    // The packet with the comments is always the second one
    Packets readPacketsWithoutComments () {
        Packets res = readPackets ();
        if (res.size () > 1) {
            res.erase (res.begin () + 1);
        }
        return res;
    }

    void writeFile (const std::string &data) {
        std::ofstream f (path, std::ios::binary | std::ios::trunc);
        f << data;
    }

    // Returns the comments in the file, which has to be a valid one
    Comments readComments (int link = 0) {
        Comments res;
        OggVorbis_File file;
        if (ov_fopen (path.c_str (), &file)) {
            ADD_FAILURE() << "not a Vorbis file";
            return res;
        }
        EXPECT_GT(ov_pcm_total (&file, link), 0);
        const vorbis_comment *vc = ov_comment (&file, link);
        for (int i = 0; vc && i < vc->comments; i++) {
            res.push_back (std::string (vc->user_comments[i], vc->comment_lengths[i]));
        }
        ov_clear (&file);
        return res;
    }

    int readTags () {
        return plugin->read_metadata ((DB_playItem_t *)it);
    }

    int writeTags () {
        return plugin->write_metadata ((DB_playItem_t *)it);
    }

    // Reads the tags into the track, changes the title, and writes the tags
    void editTitle (const char *title) {
        ASSERT_EQ(readTags (), 0);
        pl_replace_meta (it, "title", title);
        ASSERT_EQ(writeTags (), 0);
    }

    enum Codec { vorbis, opus, flac };
    const Codec allCodecs[3] = { vorbis, opus, flac };

    // Returns a stream with two data packets, of which the first one has the given size
    static std::string streamOfCodec (Codec codec, size_t size) {
        const std::string zero (4, '\0');
        const Packets data = { std::string (size, '1'), "two" };
        switch (codec) {
        case vorbis:
            return streamOfPackets ({ identificationHeader (), commentHeader ({ "TITLE=Old" }), setupHeader () }, data);
        case opus:
            return streamOfPackets ({ "OpusHead" + std::string (11, '\1'), "OpusTags" + zero + zero }, data);
        case flac:
            return streamOfPackets ({ "\177FLAC" + std::string (46, '\1'), "\x84" + zero.substr (1) + zero + zero }, data);
        }
        return "";
    }

    off_t writeTitle (Codec codec, const char *title, DB_FILE *in) {
        std::string tag = std::string ("TITLE=") + title;
        char *tags[] = { (char *)tag.c_str () };
        switch (codec) {
        case vorbis:
            return oggedit_write_vorbis_metadata (in, path.c_str (), 0, 0, 1, tags);
        case opus:
            return oggedit_write_opus_metadata (in, path.c_str (), 0, 0, INT_MIN, 1, tags);
        case flac:
            return oggedit_write_flac_metadata (in, path.c_str (), 0, 1, tags);
        }
        return 0;
    }

    // Nothing can be written to files. What is still in the buffer fails when the file is closed.
    off_t writeTitleOnFullDisk (Codec codec, const char *title) {
        DB_FILE *in = vfs_fopen (path.c_str ());
        struct rlimit old_limit;
        getrlimit (RLIMIT_FSIZE, &old_limit);
        struct rlimit limit = old_limit;
        limit.rlim_cur = 0;
        auto old_handler = signal (SIGXFSZ, SIG_IGN);
        setrlimit (RLIMIT_FSIZE, &limit);
        off_t res = writeTitle (codec, title, in);
        setrlimit (RLIMIT_FSIZE, &old_limit);
        signal (SIGXFSZ, old_handler);
        return res;
    }

    static size_t readUntilDamage (void *ptr, size_t size, size_t nmemb, DB_FILE *stream) {
        int64_t left = (_damagedPosition - stream->vfs->tell (stream)) / (int64_t)size;
        nmemb = left <= 0 ? 0 : (size_t)left < nmemb ? (size_t)left : nmemb;
        return nmemb ? _originalVfs->read (ptr, size, nmemb, stream) : 0;
    }

    static int64_t givenLength (DB_FILE *stream) {
        return _givenLength;
    }

    // Opens the file, of which nothing can be read from this position on
    DB_FILE *openWithDamage (int64_t position, int64_t length = 0) {
        DB_FILE *in = vfs_fopen (path.c_str ());
        _originalVfs = in->vfs;
        _damagedPosition = position;
        _damagedVfs = *in->vfs;
        _damagedVfs.read = readUntilDamage;
        if (length) {
            _givenLength = length;
            _damagedVfs.getlength = givenLength;
        }
        in->vfs = &_damagedVfs;
        return in;
    }

    std::string fileContent () {
        std::ifstream f (path, std::ios::binary);
        return std::string (std::istreambuf_iterator<char> (f), std::istreambuf_iterator<char> ());
    }

    // The file is the only one in its folder, and has this content
    void expectOnlyFile (const std::string &data) {
        EXPECT_TRUE(fileContent () == data);
        DIR *dir = opendir (folder);
        while (struct dirent *entry = readdir (dir)) {
            const std::string name = entry->d_name;
            if (name != "." && name != ".." && name != "test.ogg") {
                ADD_FAILURE() << name;
                unlink ((std::string (folder) + "/" + name).c_str ());
            }
        }
        closedir (dir);
    }

    static DB_vfs_t *_originalVfs;
    static DB_vfs_t _damagedVfs;
    static int64_t _damagedPosition;
    static int64_t _givenLength;

    char folder[64] = "/tmp/ddb_vorbis_test.XXXXXX";
    std::string path;
    DB_decoder_t *plugin;
    playItem_t *it;

    // takes four pages of an Ogg file, on two of which nothing begins or ends
    const std::string front = "METADATA_BLOCK_PICTURE=" + std::string (200000, 'A') + "==";
    const std::string back = "metadata_block_picture=" + std::string (300, 'B');
};

DB_vfs_t *VorbisTagTests::_originalVfs;
DB_vfs_t VorbisTagTests::_damagedVfs;
int64_t VorbisTagTests::_damagedPosition;
int64_t VorbisTagTests::_givenLength;

TEST_F(VorbisTagTests, test_writeTags_fileWithPictures_keepsAllPictures) {
    writeFile (stream (1, {"ARTIST=Artist", front, "TITLE=Old", back}));
    editTitle ("New");
    EXPECT_EQ(readComments (), Comments ({"ARTIST=Artist", "TITLE=New", front, back}));

    editTitle ("Newer");
    EXPECT_EQ(readComments (), Comments ({"ARTIST=Artist", "TITLE=Newer", front, back}));
}

TEST_F(VorbisTagTests, test_writeTags_fileWithPictures_picturesAreNotInTheMetadata) {
    writeFile (stream (1, {front, "TITLE=Old", back}));
    editTitle ("New");
    ASSERT_EQ(readTags (), 0);
    EXPECT_EQ(pl_find_meta (it, "metadata_block_picture"), nullptr);
    EXPECT_STREQ(pl_find_meta (it, "title"), "New");
}

TEST_F(VorbisTagTests, test_writeTags_doesNotReadThemBack) {
    // the caller decides about that
    writeFile (stream (1, {"TITLE=Old"}));
    ASSERT_EQ(readTags (), 0);
    pl_set_item_flags (it, 0); // reading sets the type of the tags
    pl_replace_meta (it, ":REPLAYGAIN_TRACKGAIN", "-1.234567 dB");
    ASSERT_EQ(writeTags (), 0);
    EXPECT_EQ(pl_get_item_flags (it), 0u);
    EXPECT_STREQ(pl_find_meta (it, ":REPLAYGAIN_TRACKGAIN"), "-1.234567 dB");
    EXPECT_EQ(pl_find_meta_int (it, ":FILE_SIZE", 0), (int)fileSize ());
}

TEST_F(VorbisTagTests, test_writeTags_pictureInTheMetadata_isNotWrittenTwice) {
    // playlists of older versions had the pictures
    writeFile (stream (1, {"TITLE=Old", front}));
    ASSERT_EQ(readTags (), 0);
    pl_append_meta (it, "METADATA_BLOCK_PICTURE", std::string (100, 'C').c_str ());
    ASSERT_EQ(writeTags (), 0);
    EXPECT_EQ(readComments (), Comments ({"TITLE=Old", front}));
}

TEST_F(VorbisTagTests, test_writeTags_pictureWasReplacedOrRemovedInTheFile_oldPictureIsNotWritten) {
    writeFile (stream (1, {"TITLE=Old", front}));
    ASSERT_EQ(readTags (), 0);

    writeFile (stream (1, {"TITLE=Old", back}));
    ASSERT_EQ(writeTags (), 0);
    EXPECT_EQ(readComments (), Comments ({"TITLE=Old", back}));

    writeFile (stream (1, {"TITLE=Old"}));
    ASSERT_EQ(writeTags (), 0);
    EXPECT_EQ(readComments (), Comments ({"TITLE=Old"}));
}

TEST_F(VorbisTagTests, test_writeTags_fileWithCoverArt_keepsItOnce) {
    const std::string cover = "COVERART=" + std::string (5000, 'D');
    writeFile (stream (1, {"TITLE=Old", "COVERARTMIME=image/png", cover}));
    editTitle ("New");
    EXPECT_EQ(readComments (), Comments ({"TITLE=New", "COVERARTMIME=image/png", cover}));
}

TEST_F(VorbisTagTests, test_writeTags_multiplexedFile_keepsPictures) {
    writeFile (stream (1, {"TITLE=Old", front}, true));
    editTitle ("New");
    EXPECT_EQ(readComments (), Comments ({"TITLE=New", front}));
}

TEST_F(VorbisTagTests, test_writeTags_pictureLongerThanPage_otherPacketsStay) {
    writeFile (stream (1, {"TITLE=Old", front}));
    const Packets packets = readPacketsWithoutComments ();
    editTitle ("New");
    EXPECT_TRUE(readPacketsWithoutComments () == packets);

    editTitle ("Newer");
    EXPECT_TRUE(readPacketsWithoutComments () == packets);
}

TEST_F(VorbisTagTests, test_writeTags_remainsOfPictureFromOlderVersion_areRemoved) {
    const Packets headers = {identificationHeader (), commentHeader ({"TITLE=Old"}), setupHeader ()};
    const Packets data (4, std::string (1, '\0'));
    writeFile (streamOfPackets (headers, data));
    const Packets packets = readPacketsWithoutComments ();

    writeFile (streamOfPackets (headers, data, {commentHeader ({"TITLE=Old", front}), setupHeader ()}));
    ASSERT_GT(readPacketsWithoutComments ().size (), packets.size ());
    editTitle ("New");
    EXPECT_TRUE(readPacketsWithoutComments () == packets);
}

TEST_F(VorbisTagTests, test_writeOpusTags_commentsLongerThanPage_otherPacketsStay) {
    const std::string zero (4, '\0');
    writeFile (streamOfPackets ({"OpusHead" + std::string (11, '\1'), "OpusTags" + zero + zero + front}, {"one", std::string (70000, '2'), "three"}));
    const Packets packets = readPacketsWithoutComments ();
    char *tags[] = {(char *)"TITLE=New", (char *)front.c_str ()};
    const size_t size = fileSize ();
    ASSERT_GT(oggedit_write_opus_metadata (vfs_fopen (path.c_str ()), path.c_str (), 0, 0, INT_MIN, 2, tags), 0);
    EXPECT_TRUE(readPacketsWithoutComments () == packets);
    EXPECT_LT(fileSize (), size + 1000); // libogg skips the remains of the old comments, so they are not in the packets
}

TEST_F(VorbisTagTests, test_writeFlacTags_headersAndFrameLongerThanPage_otherPacketsStay) {
    // the block with the picture and the first frame begin on pages of their own, on which they don't end
    const std::string zero (4, '\0');
    const std::string picture = "\x86" + std::string (70000, 'P');
    writeFile (streamOfPackets ({"\177FLAC" + std::string (46, '\1'), "\x04" + zero.substr (1) + zero + zero + front, picture}, {std::string (70000, '1'), "two"}));
    const Packets packets = readPacketsWithoutComments ();
    char *tags[] = {(char *)"TITLE=New"};
    ASSERT_GT(oggedit_write_flac_metadata (vfs_fopen (path.c_str ()), path.c_str (), 0, 1, tags), 0);
    EXPECT_TRUE(readPacketsWithoutComments () == packets);
}

TEST_F(VorbisTagTests, test_writeOggTags_readingFails_failsAndKeepsFile) {
    for (Codec codec : allCodecs) {
        SCOPED_TRACE(codec);
        const std::string data = streamOfCodec (codec, 200000); // takes four pages
        // in the first page, in the audio data, at the beginning of its last page, and just before the end
        for (size_t end : { (size_t)20, (size_t)100000, data.rfind ("OggS"), data.size () - 1 }) {
            writeFile (data);
            EXPECT_LT(writeTitle (codec, "Longer", openWithDamage ((int64_t)end)), OGGEDIT_OK) << end;
            expectOnlyFile (data);
        }
    }
}

TEST_F(VorbisTagTests, test_writeOggTags_temporaryFileCantBeFinished_failsAndKeepsFile) {
    for (Codec codec : allCodecs) {
        SCOPED_TRACE(codec);
        const std::string data = streamOfCodec (codec, 100); // is written when closing the file
        writeFile (data);
        EXPECT_LT(writeTitleOnFullDisk (codec, "New"), OGGEDIT_OK);
        expectOnlyFile (data);
    }
}

TEST_F(VorbisTagTests, test_writeOggTags_writingToTemporaryFileFails_failsAndKeepsFile) {
    for (Codec codec : allCodecs) {
        SCOPED_TRACE(codec);
        const std::string data = streamOfCodec (codec, 50000);
        writeFile (data);
        EXPECT_LT(writeTitleOnFullDisk (codec, "New"), OGGEDIT_OK);
        expectOnlyFile (data);
    }
}

TEST_F(VorbisTagTests, test_writeOggTags_tagsInPlaceCantBeWritten_fails) {
    for (Codec codec : allCodecs) {
        SCOPED_TRACE(codec);
        // the first time adds the padding
        writeFile (streamOfCodec (codec, 1200000));
        ASSERT_GE(writeTitle (codec, "Longer", vfs_fopen (path.c_str ())), OGGEDIT_OK);
        const std::string data = fileContent ();
        EXPECT_LT(writeTitleOnFullDisk (codec, "New"), OGGEDIT_OK);
        expectOnlyFile (data);
    }
}

TEST_F(VorbisTagTests, test_writeOggTags_readOnlyFile_failsAndKeepsFile) {
    for (Codec codec : allCodecs) {
        SCOPED_TRACE(codec);
        const std::string data = streamOfCodec (codec, 20000);
        writeFile (data);
        ASSERT_EQ(chmod (path.c_str (), 0444), 0);
        if (access (path.c_str (), W_OK) == 0) {
            GTEST_SKIP() << "root can write to all files";
        }
        EXPECT_LT(writeTitle (codec, "New", vfs_fopen (path.c_str ())), OGGEDIT_OK);
        expectOnlyFile (data);
        chmod (path.c_str (), 0644);
    }
}

TEST_F(VorbisTagTests, test_writeOggTags_link_staysAndItsFileGetsTheTags) {
    const std::string file = path;
    const std::string link = std::string (folder) + "/link.ogg";
    for (Codec codec : allCodecs) {
        for (const std::string &target : { std::string ("test.ogg"), file }) {
            SCOPED_TRACE(target);
            SCOPED_TRACE(codec);
            writeFile (streamOfCodec (codec, 20000));
            ASSERT_EQ(symlink (target.c_str (), link.c_str ()), 0);
            path = link;
            EXPECT_GE(writeTitle (codec, "New", vfs_fopen (path.c_str ())), OGGEDIT_OK);
            path = file;

            char text[PATH_MAX] = "";
            EXPECT_GT(readlink (link.c_str (), text, sizeof (text) - 1), 0);
            EXPECT_EQ(text, target);
            unlink (link.c_str ());
            const std::string written = fileContent ();
            EXPECT_NE(written.find ("TITLE=New"), std::string::npos);
            expectOnlyFile (written);
        }
    }
}

TEST_F(VorbisTagTests, test_writeOggTags_lengthOfFileIsUnknown_areWritten) {
    for (Codec codec : allCodecs) {
        SCOPED_TRACE(codec);
        writeFile (streamOfCodec (codec, 20000));
        const Packets packets = readPacketsWithoutComments ();
        EXPECT_GE(writeTitle (codec, "New", openWithDamage (INT64_MAX, -1)), OGGEDIT_OK);
        EXPECT_TRUE(readPacketsWithoutComments () == packets);
        EXPECT_NE(fileContent ().find ("TITLE=New"), std::string::npos);
    }
}

TEST_F(VorbisTagTests, test_writeOggTags_otherDataAtTheEnd_areWritten) {
    for (Codec codec : allCodecs) {
        const std::string data = streamOfCodec (codec, 20000);
        const std::string incompletePage = data.substr (data.rfind ("OggS"), 1000);
        for (const std::string &end : { std::string ("x"), "TAG" + std::string (125, ' '), std::string (5000, '\0'), incompletePage }) {
            SCOPED_TRACE(codec);
            writeFile (data);
            const Packets packets = readPacketsWithoutComments ();
            writeFile (data + end);
            EXPECT_GE(writeTitle (codec, "New", vfs_fopen (path.c_str ())), OGGEDIT_OK);
            EXPECT_TRUE(readPacketsWithoutComments () == packets);
        }
    }
}

TEST_F(VorbisTagTests, test_writeTags_noSpaceForTemporaryName_fileStays) {
    LongPath file ("test.ogg");
    char *tags[] = {(char *)"TITLE=New"};
    const std::string data = stream (1, {"TITLE=Old"});
    file.write (data);
    EXPECT_LT(oggedit_write_vorbis_metadata (vfs_fopen (file.path.c_str ()), file.path.c_str (), 0, 0, 1, tags), 0);
    EXPECT_TRUE(file.read () == data);
}

TEST_F(VorbisTagTests, test_writeTags_chainedFile_eachStreamKeepsItsPictures) {
    writeFile (stream (1, {"TITLE=First", front}) + stream (2, {"TITLE=Second", back}));
    pl_set_meta_int (it, ":TRACKNUM", 0);
    editTitle ("New");
    EXPECT_EQ(readComments (0), Comments ({"TITLE=New", front}));
    EXPECT_EQ(readComments (1), Comments ({"TITLE=Second", back}));
}

// The track of one part of a chained file
static void
setLink (playItem_t *it, int link) {
    pl_set_meta_int (it, ":TRACKNUM", link);
    pl_set_item_flags (it, DDB_IS_SUBTRACK);
}

TEST_F(VorbisTagTests, test_writeTags_partOfChainedFile_changesOnlyThatPart) {
    const std::string parts[] = {
        stream (1, {"TITLE=One", front}),
        stream (2, {"TITLE=Two", back}, true),
        stream (3, {"TITLE=Three"}),
    };
    for (int link = 0; link < 3; link++) {
        SCOPED_TRACE(link);
        writeFile (parts[0] + parts[1] + parts[2]);
        setLink (it, link);
        editTitle ("New");

        std::string before, after;
        for (int i = 0; i < 3; i++) {
            (i < link ? before : after) += i == link ? "" : parts[i];
        }
        const std::string data = fileContent ();
        ASSERT_GE(data.size (), before.size () + after.size ());
        EXPECT_TRUE(data.compare (0, before.size (), before) == 0);
        EXPECT_TRUE(data.compare (data.size () - after.size (), after.size (), after) == 0);

        Comments expected[] = { {"TITLE=One", front}, {"TITLE=Two", back}, {"TITLE=Three"} };
        expected[link][0] = "TITLE=New";
        for (int i = 0; i < 3; i++) {
            EXPECT_EQ(readComments (i), expected[i]);
        }
    }
}

TEST_F(VorbisTagTests, test_writeTags_partOfChainedFileAfterPlaying_changesOnlyThatPart) {
    const std::string first = stream (1, {"TITLE=One"});
    writeFile (first + stream (2, {"TITLE=Two"}));
    setLink (it, 1);
    pl_item_set_startsample (it, 1);

    DB_fileinfo_t *info = plugin->open (0);
    ASSERT_EQ(plugin->init (info, (DB_playItem_t *)it), 0);
    plugin->free (info);

    editTitle ("New");
    EXPECT_TRUE(fileContent ().compare (0, first.size (), first) == 0);
    EXPECT_EQ(readComments (0), Comments ({"TITLE=One"}));
    EXPECT_EQ(readComments (1), Comments ({"TITLE=New"}));
}

// Former versions set the number of the part to 0 when it was played
TEST_F(VorbisTagTests, test_tags_partOfChainedFileWithLostNumber_foundByItsStart) {
    const std::string first = stream (1, {"TITLE=One"});
    writeFile (first + stream (2, {"TITLE=Two"}) + stream (3, {"TITLE=Three"}));
    OggVorbis_File file;
    ASSERT_EQ(ov_fopen (path.c_str (), &file), 0);
    const int64_t start = ov_pcm_total (&file, 0);
    ov_clear (&file);
    ASSERT_GT(start, 0);
    setLink (it, 0);
    pl_item_set_startsample (it, start);

    ASSERT_EQ(readTags (), 0);
    EXPECT_STREQ(pl_find_meta (it, "title"), "Two");
    editTitle ("New");
    EXPECT_TRUE(fileContent ().compare (0, first.size (), first) == 0);
    EXPECT_EQ(readComments (1), Comments ({"TITLE=New"}));
    EXPECT_EQ(readComments (2), Comments ({"TITLE=Three"}));
}

TEST_F(VorbisTagTests, test_writeTags_partOfLargeChainedFileWithRoomForTags_changesOnlyThatPart) {
    // a file of this size whose tags fit into the old packet could be changed in place
    const std::string first = stream (1, {"TITLE=One", front});
    const std::string second = stream (2, {"TITLE=Longer title", "COMMENT=" + std::string (1000, 'x')});
    writeFile (first + second);
    setLink (it, 1);
    ASSERT_EQ(readTags (), 0);
    pl_delete_meta (it, "comment");
    ASSERT_EQ(writeTags (), 0);

    EXPECT_TRUE(fileContent ().compare (0, first.size (), first) == 0);
    EXPECT_EQ(readComments (0), Comments ({"TITLE=One", front}));
    EXPECT_EQ(readComments (1), Comments ({"TITLE=Longer title"}));
}

TEST_F(VorbisTagTests, test_writeTags_partWhichTheFileDoesNotHave_fails) {
    const std::string data = stream (1, {"TITLE=One"}) + stream (2, {"TITLE=Two"});
    writeFile (data);
    pl_replace_meta (it, "title", "New");
    setLink (it, 2);
    EXPECT_NE(writeTags (), 0);
    expectOnlyFile (data);
}

// A file of 10 GB or more. The size is reported by the player, so the file doesn't have to be that large.
static DB_functions_t largeFileApi;

static int64_t largeFileLength (DB_FILE *stream) {
    return INT64_MAX;
}

TEST_F(VorbisTagTests, test_insert_hugeFile_hasTheWholeFileSize) {
    largeFileApi = *plug_get_api ();
    largeFileApi.fgetlength = largeFileLength;
    plugin = (DB_decoder_t *)vorbis_load (&largeFileApi);
    writeFile (stream (1, {"TITLE=One"}));

    playlist_t *plt = plt_alloc ("test");
    plugin->insert ((ddb_playlist_t *)plt, nullptr, path.c_str ());
    playItem_t *first = plt_get_first (plt, PL_MAIN);
    ASSERT_NE(first, nullptr);
    EXPECT_STREQ(pl_find_meta (first, ":FILE_SIZE"), "9223372036854775807");
    pl_item_unref (first);
    plt_unref (plt);

    vorbis_load (plug_get_api ()); // the plugin keeps the pointer
}
