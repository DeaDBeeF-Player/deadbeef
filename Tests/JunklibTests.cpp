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

#include "ConvertUTF.h"
#include "conf.h"
#include "junklib.h"
#include "playlist.h"
#include "plmeta.h"
#include "vfs.h"
#include <deadbeef/common.h>
#include <fstream>
#include <iterator>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <sys/stat.h>
#include <utility>
#include <vector>
#include <unistd.h>
#include <gtest/gtest.h>

extern DB_functions_t *deadbeef;

extern "C" {
#include "platformfile.h"

    ConversionResult
    ConvertUTF16BEtoUTF8 (const UTF16** sourceStart, const UTF16* sourceEnd, UTF8** targetStart, UTF8* targetEnd, ConversionFlags flags);

    ConversionResult
    ConvertUTF8toUTF16BE (const UTF8** sourceStart, const UTF8* sourceEnd, UTF16** targetStart, UTF16* targetEnd, ConversionFlags flags);

    void
    _split_multivalue (char *text, size_t text_size);

    int
    junk_utf8_to_cp1252(const uint8_t *in, int inlen, uint8_t *out, int outlen);

    int
    junk_id3v2_remove_txxx_frame (DB_id3v2_tag_t *tag, const char *key);
}

#if !HAVE_ICONV // these functions are used instead of iconv
TEST(JunklibTests, testConvertUTF16BEtoUTF8) {
    const char input[] = {0x04, 0x10, 0x04, 0x11, 0x04, 0x12, 0x04, 0x13, 0x04, 0x14, 0x00, 0x61, 0x00, 0x62, 0x00, 0x63, 0x00, 0x64};
    const char *pInput = input;
    size_t inlen = sizeof (input);
    char output[1024];
    size_t outlen = sizeof (output);
    memset (output, 0, outlen);
    char *pOut = output;
    ConversionResult result = ConvertUTF16BEtoUTF8 ((const UTF16**)&pInput, (const UTF16*)(input + inlen), (UTF8**)&pOut, (UTF8*)(output + outlen), strictConversion);

    *pOut = 0;

    EXPECT_TRUE(result == conversionOK && !strcmp (output, "АБВГДabcd"));
}

TEST(JunklibTests, testConvertUTF16toUTF8) {
    const char input[] = {0x10, 0x04, 0x11, 0x04, 0x12, 0x04, 0x13, 0x04, 0x14, 0x04, 0x61, 0x00, 0x62, 0x00, 0x63, 0x00, 0x64, 0x00};
    const char *pInput = input;
    size_t inlen = sizeof (input);
    char output[1024];
    size_t outlen = sizeof (output);
    memset (output, 0, outlen);
    char *pOut = output;
    ConversionResult result = ConvertUTF16toUTF8 ((const UTF16**)&pInput, (const UTF16*)(input + inlen), (UTF8**)&pOut, (UTF8*)(output + outlen), strictConversion);

    *pOut = 0;

    EXPECT_TRUE(result == conversionOK && !strcmp (output, "АБВГДabcd"));
}

TEST(JunklibTests, testConvertUTF8toUTF16) {
    const char input[] = "АБВГДabcd";
    const char *pInput = input;
    size_t inlen = sizeof (input);
    char output[1024];
    size_t outlen = sizeof (output);
    memset (output, 0, outlen);
    char *pOut = output;
    ConversionResult result = ConvertUTF8toUTF16 ((const UTF8**)&pInput, (const UTF8*)(input + inlen), (UTF16**)&pOut, (UTF16*)(output + outlen), strictConversion);

    *pOut = 0;

    const char utf16be_reference[] = {0x10, 0x04, 0x11, 0x04, 0x12, 0x04, 0x13, 0x04, 0x14, 0x04, 0x61, 0x00, 0x62, 0x00, 0x63, 0x00, 0x64, 0x00};
    EXPECT_TRUE(result == conversionOK && !memcmp (output, utf16be_reference, sizeof (utf16be_reference)));
}


TEST(JunklibTests, testConvertUTF8toUTF16BE) {

    const char input[] = "АБВГДabcd";
    const char *pInput = input;
    size_t inlen = sizeof (input);
    char output[1024];
    size_t outlen = sizeof (output);
    memset (output, 0, outlen);
    char *pOut = output;
    ConversionResult result = ConvertUTF8toUTF16BE ((const UTF8**)&pInput, (const UTF8*)(input + inlen), (UTF16**)&pOut, (UTF16*)(output + outlen), strictConversion);

    *pOut = 0;

    const char utf16be_reference[] = {0x04, 0x10, 0x04, 0x11, 0x04, 0x12, 0x04, 0x13, 0x04, 0x14, 0x00, 0x61, 0x00, 0x62, 0x00, 0x63, 0x00, 0x64};
    EXPECT_TRUE(result == conversionOK && !memcmp (output, utf16be_reference, sizeof (utf16be_reference)));
}

TEST(JunklibTests, testConvertUTF8toCP1252) {
    const char input[] = "€ù‰•abcd";
    size_t inlen = sizeof (input)-1;
    char output[1024];
    size_t outlen = sizeof (output);
    memset (output, 0, outlen);

    int res = junk_utf8_to_cp1252((const uint8_t *)input, (int)inlen, (uint8_t *)output, (int)outlen);

    const unsigned char cp1252_reference[] = { 0x80, 0xf9, 0x89, 0x95, 0x61, 0x62, 0x63, 0x64 };
    EXPECT_TRUE(res == sizeof (cp1252_reference) && !memcmp (output, cp1252_reference, sizeof (cp1252_reference)));
}
#endif

// Converts with every size of the output buffer, and checks that nothing is written after the buffer
static void
expectStaysInBuffer (const std::string &in, const char *cs_in, const char *cs_out) {
    const int guard = 16;
    const bool utf16 = !strncmp (cs_out, "UTF-16", 6);
    for (int size = 1; size < 64; size++) {
        std::vector<char> buffer (size + guard, 0x55);
        int res = junk_iconv (in.data (), (int)in.size (), buffer.data (), size, cs_in, cs_out);
        for (int i = size; i < size + guard; i++) {
            ASSERT_EQ(buffer[i], 0x55) << cs_in << " to " << cs_out << ", size " << size << ", byte " << i;
        }
        ASSERT_LE(res, size) << cs_in << " to " << cs_out;
        if (res >= 0 && !utf16) {
            ASSERT_NE(memchr (buffer.data (), 0, size), nullptr) << cs_in << " to " << cs_out << ", size " << size;
        }
    }
}

TEST(JunklibTests, test_iconvToSingleByteCharset_anyOutputSize_staysInBuffer) {
    expectStaysInBuffer ("abcdefghijklmnop", "utf-8", "cp1252");
    expectStaysInBuffer ("€ù‰•abcd", "utf-8", "cp1252");
    expectStaysInBuffer ("abcdefghijklmnop", "utf-8", "ascii");
}

TEST(JunklibTests, test_iconvToUTF8_anyOutputSize_staysInBuffer) {
    expectStaysInBuffer ("abcdéЖ🌙efgh", "utf-8", "utf-8");
    expectStaysInBuffer ("a\x80\x80\xe9" "bcd\x80", "cp1252", "utf-8");
    expectStaysInBuffer ("abc\xc0\xc1\xc2\xc3", "cp1251", "utf-8");
    expectStaysInBuffer (std::string ("a\0b\0\x16\x04\x3c\xd8\x19\xdf" "c\0", 12), "UTF-16LE", "utf-8");
    expectStaysInBuffer (std::string ("\0a\0b\x04\x16\xd8\x3c\xdf\x19\0c", 12), "UTF-16BE", "utf-8");
}

TEST(JunklibTests, test_iconvToUTF16_anyOutputSize_staysInBuffer) {
    expectStaysInBuffer ("abcdЖ🌙efgh", "utf-8", "UTF-16LE");
    expectStaysInBuffer ("abcdЖ🌙efgh", "utf-8", "UTF-16BE");
}

TEST(JunklibTests, test_iconvToCP1252_inputEndsInsideCharacter_fails) {
    // the rest of the character is in the buffer, but not in the input
    char in[128] = "ab\xc3\xa9";
    char out[64];
    EXPECT_EQ(junk_iconv (in, 3, out, sizeof (out), "utf-8", "cp1252"), -1);
}

TEST(JunklibTests, test_iconvToASCII_inputEndsInsideCharacter_readsOnlyTheInput) {
    char in[128] = "ab\xc3\xa9" "cdef";
    char out[64];
    EXPECT_LE(junk_iconv (in, 3, out, sizeof (out), "utf-8", "ascii"), 2);
}

TEST(JunklibTests, testSplitMultivalue_IgnoresUnspacedSlash) {
    char input[] = "Test/Value/With/Shashes";
    _split_multivalue(input, sizeof (input)-1);

    EXPECT_TRUE(!strcmp (input, "Test/Value/With/Shashes"));
}

TEST(JunklibTests, testSplitMultivalue_SplitsOnSpacedSlash) {
    char input[] = "Test / Value / With / Shashes";
    _split_multivalue(input, sizeof (input)-1);

    EXPECT_TRUE(!strcmp (input, "Test\0\0\0Value\0\0\0With\0\0\0Shashes"));
}

TEST(JunklibTests, testSplitMultivalue_IgnoreSpacedSlashBegin) {
    char input[] = "/ Test";
    _split_multivalue(input, sizeof (input)-1);

    EXPECT_TRUE(!strcmp (input, "/ Test"));
}

TEST(JunklibTests, testSplitMultivalue_IgnoreSpacedSlashEnd) {
    char input[] = "Test /";
    _split_multivalue(input, sizeof (input)-1);

    EXPECT_TRUE(!strcmp (input, "Test /"));
}

TEST(JunklibTests, test_starsFromPopmRating_0_0) {
    unsigned stars = junk_stars_from_popm_rating (0);
    EXPECT_EQ(stars, 0);
}

TEST(JunklibTests, test_starsFromPopmRating_1_1) {
    unsigned stars = junk_stars_from_popm_rating (1);
    EXPECT_EQ(stars, 1);
}

TEST(JunklibTests, test_starsFromPopmRating_63_1) {
    unsigned stars = junk_stars_from_popm_rating (63);
    EXPECT_EQ(stars, 1);
}

TEST(JunklibTests, test_starsFromPopmRating_64_2) {
    unsigned stars = junk_stars_from_popm_rating (64);
    EXPECT_EQ(stars, 2);
}

TEST(JunklibTests, test_starsFromPopmRating_127_2) {
    unsigned stars = junk_stars_from_popm_rating (127);
    EXPECT_EQ(stars, 2);
}

TEST(JunklibTests, test_starsFromPopmRating_128_3) {
    unsigned stars = junk_stars_from_popm_rating (128);
    EXPECT_EQ(stars, 3);
}

TEST(JunklibTests, test_starsFromPopmRating_195_3) {
    unsigned stars = junk_stars_from_popm_rating (195);
    EXPECT_EQ(stars, 3);
}

TEST(JunklibTests, test_starsFromPopmRating_196_4) {
    unsigned stars = junk_stars_from_popm_rating (196);
    EXPECT_EQ(stars, 4);
}

TEST(JunklibTests, test_starsFromPopmRating_254_4) {
    unsigned stars = junk_stars_from_popm_rating (254);
    EXPECT_EQ(stars, 4);
}

TEST(JunklibTests, test_starsFromPopmRating_255_5) {
    unsigned stars = junk_stars_from_popm_rating (255);
    EXPECT_EQ(stars, 5);
}

TEST(JunklibTests, test_popmRatingFromStars_0_0) {
    uint8_t rating = junk_popm_rating_from_stars(0);
    EXPECT_EQ(rating, 0);
}

TEST(JunklibTests, test_popmRatingFromStars_1_63) {
    uint8_t rating = junk_popm_rating_from_stars(1);
    EXPECT_EQ(rating, 63);
}

TEST(JunklibTests, test_popmRatingFromStars_2_127) {
    uint8_t rating = junk_popm_rating_from_stars(2);
    EXPECT_EQ(rating, 127);
}

TEST(JunklibTests, test_popmRatingFromStars_3_195) {
    uint8_t rating = junk_popm_rating_from_stars(3);
    EXPECT_EQ(rating, 195);
}

TEST(JunklibTests, test_popmRatingFromStars_4_254) {
    uint8_t rating = junk_popm_rating_from_stars(4);
    EXPECT_EQ(rating, 254);
}

TEST(JunklibTests, test_junkMakeTdrcString_fullInput_validOutput) {
    char buffer[100];
    junk_make_tdrc_string(buffer, sizeof(buffer), 2022, 11, 7, 16, 55);

    EXPECT_TRUE(!strcmp(buffer, "2022-11-07-T16:55"));
}

TEST(JunklibTests, test_junkMakeTdrcString_invalidHours_noTimeInOutput) {
    char buffer[100];
    junk_make_tdrc_string(buffer, sizeof(buffer), 2022, 11, 7, -1, 55);

    EXPECT_TRUE(!strcmp(buffer, "2022-11-07"));
}

TEST(JunklibTests, test_junkMakeTdrcString_invalidMinutes_noTimeInOutput) {
    char buffer[100];
    junk_make_tdrc_string(buffer, sizeof(buffer), 2022, 11, 7, 16, -1);

    EXPECT_TRUE(!strcmp(buffer, "2022-11-07"));
}

TEST(JunklibTests, test_junkMakeTdrcString_zeroMinutes_validOutputWithTime) {
    char buffer[100];
    junk_make_tdrc_string(buffer, sizeof(buffer), 2022, 11, 7, 16, 00);

    EXPECT_TRUE(!strcmp(buffer, "2022-11-07-T16:00"));
}

TEST(JunklibTests, test_junkMakeTdrcString_zeroHours_validOutputWithTime) {
    char buffer[100];
    junk_make_tdrc_string(buffer, sizeof(buffer), 2022, 11, 7, 00, 55);

    EXPECT_TRUE(!strcmp(buffer, "2022-11-07-T00:55"));
}

TEST(JunklibTests, test_junkMakeTdrcString_invalidDay_emptyOutput) {
    char buffer[100];
    junk_make_tdrc_string(buffer, sizeof(buffer), 2022, 11, -1, 16, 55);

    EXPECT_STREQ(buffer, "");
}

TEST(JunklibTests, test_junkMakeTdrcString_invalidMonth_emptyOutput) {
    char buffer[100];
    junk_make_tdrc_string(buffer, sizeof(buffer), 2022, 0, 7, 16, 55);

    EXPECT_STREQ(buffer, "");
}

TEST(JunklibTests, test_junkMakeTdrcString_invalidYear_emptyOutput) {
    char buffer[100];
    junk_make_tdrc_string(buffer, sizeof(buffer), 0, 11, 7, 16, 55);

    EXPECT_STREQ(buffer, "");
}

TEST(JunklibTests, test_junkMakeTdrcString_bufferTooSmallForTime_outputClippedAtDateBoundary) {
    char buffer[12];
    junk_make_tdrc_string(buffer, sizeof(buffer), 2022, 11, 7, 16, 55);

    EXPECT_TRUE(!strcmp(buffer, "2022-11-07"));
}

TEST(JunklibTests, test_junkMakeTdrcString_bufferTooSmallForDate_outputEmpty) {
    char buffer[5];
    junk_make_tdrc_string(buffer, sizeof(buffer), 2022, 11, 7, 16, 55);

    EXPECT_TRUE(!strcmp(buffer, ""));
}

class JunklibTPE2Tests: public ::testing::Test {
protected:
    char _testFile[64]; // with a name which no other test and no other run of the tests uses

    void SetUp() override {
        conf_init ();
        conf_enable_saving (0);

        snprintf (_testFile, sizeof (_testFile), "/tmp/ddb_junklib_test_XXXXXX.mp3");
        int fd = mkstemps (_testFile, 4);
        ASSERT_NE (fd, -1);
        close (fd);

        char path[PATH_MAX];
        snprintf (path, sizeof (path), "%s/TestData/empty.mp3", dbplugindir);
        std::ifstream src (path, std::ios::binary);
        std::ofstream dst (_testFile, std::ios::binary | std::ios::trunc);
        dst << src.rdbuf ();
        dst.close ();

        it = pl_item_alloc_init (_testFile, "stdmpg");
    }

    void TearDown() override {
        pl_item_unref (it);
        unlink (_testFile);
        conf_remove_items ("junk.id3v2_tpe2_album_artist");
        junk_configchanged ();
        conf_free ();
    }

    void setTPE2IsAlbumArtist (int enable) {
        conf_set_int ("junk.id3v2_tpe2_album_artist", enable);
        junk_configchanged ();
    }

    void writeTags (int id3v2_version) {
        junk_rewrite_tags (it, JUNK_WRITE_ID3V2, id3v2_version, NULL);
    }

    // Reads the test file into a new track, which must be unref'd by the caller
    playItem_t *readTags () {
        playItem_t *res = pl_item_alloc_init (_testFile, "stdmpg");
        DB_FILE *fp = vfs_fopen (_testFile);
        junk_id3v2_read (res, fp);
        vfs_fclose (fp);
        return res;
    }

    // Returns the value of the TPE2 frame, or of the TXXX frame with the given description, as an ASCII string
    std::string frameValue (const char *frame_id, const char *txxx_desc = nullptr) {
        std::string res;
        DB_id3v2_tag_t id3v2;
        memset (&id3v2, 0, sizeof (id3v2));
        DB_FILE *fp = vfs_fopen (_testFile);
        junk_id3v2_read_full (NULL, &id3v2, fp);
        vfs_fclose (fp);
        for (DB_id3v2_frame_t *f = id3v2.frames; f; f = f->next) {
            if (strcmp (f->id, frame_id)) {
                continue;
            }
            const char *text = (const char *)f->data + 1;
            const char *end = (const char *)f->data + f->size;
            if (txxx_desc) {
                if (strcmp (text, txxx_desc)) {
                    continue;
                }
                text += strlen (text) + 1;
            }
            res.assign (text, strnlen (text, end - text));
            break;
        }
        junk_id3v2_free (&id3v2);
        return res;
    }

    playItem_t *it;
};

TEST_F(JunklibTPE2Tests, test_writeAlbumArtistAndBand_tpe2IsAlbumArtist_writesAlbumArtistToTPE2AndBandToTXXX) {
    setTPE2IsAlbumArtist (1);
    pl_add_meta (it, "album artist", "Album Artist Value");
    pl_add_meta (it, "band", "Band Value");
    writeTags (4);

    EXPECT_EQ(frameValue ("TPE2"), "Album Artist Value");
    EXPECT_EQ(frameValue ("TXXX", "BAND"), "Band Value");
    EXPECT_EQ(frameValue ("TXXX", "album artist"), "");
}

TEST_F(JunklibTPE2Tests, test_writeAlbumArtistAndBand_tpe2IsBand_writesBandToTPE2AndAlbumArtistToTXXX) {
    setTPE2IsAlbumArtist (0);
    pl_add_meta (it, "album artist", "Album Artist Value");
    pl_add_meta (it, "band", "Band Value");
    writeTags (4);

    EXPECT_EQ(frameValue ("TPE2"), "Band Value");
    EXPECT_EQ(frameValue ("TXXX", "album artist"), "Album Artist Value");
    EXPECT_EQ(frameValue ("TXXX", "BAND"), "");
}

TEST_F(JunklibTPE2Tests, test_readTPE2_tpe2IsAlbumArtist_readsAsAlbumArtist) {
    setTPE2IsAlbumArtist (0);
    pl_add_meta (it, "band", "Value");
    writeTags (3);

    setTPE2IsAlbumArtist (1);
    playItem_t *read = readTags ();
    EXPECT_STREQ(pl_find_meta (read, "album artist"), "Value");
    EXPECT_EQ(pl_find_meta (read, "band"), nullptr);
    pl_item_unref (read);
}

TEST_F(JunklibTPE2Tests, test_readTPE2_tpe2IsBand_readsAsBand) {
    setTPE2IsAlbumArtist (1);
    pl_add_meta (it, "album artist", "Value");
    writeTags (4);

    setTPE2IsAlbumArtist (0);
    playItem_t *read = readTags ();
    EXPECT_STREQ(pl_find_meta (read, "band"), "Value");
    EXPECT_EQ(pl_find_meta (read, "album artist"), nullptr);
    pl_item_unref (read);
}

TEST_F(JunklibTPE2Tests, test_readTPE2_defaultSettings_readsAsBand) {
    setTPE2IsAlbumArtist (1);
    pl_add_meta (it, "album artist", "Value");
    writeTags (3);

    conf_remove_items ("junk.id3v2_tpe2_album_artist");
    junk_configchanged ();
    playItem_t *read = readTags ();
    EXPECT_STREQ(pl_find_meta (read, "band"), "Value");
    EXPECT_EQ(pl_find_meta (read, "album artist"), nullptr);
    pl_item_unref (read);
}

TEST_F(JunklibTPE2Tests, test_writeBand_defaultSettings_keepsTPE2) {
    junk_configchanged ();
    pl_add_meta (it, "band", "Value");
    writeTags (3);

    EXPECT_EQ(frameValue ("TPE2"), "Value");
    EXPECT_EQ(frameValue ("TXXX", "BAND"), "");
}

TEST_F(JunklibTPE2Tests, test_readTXXXBand_tpe2IsAlbumArtist_readsAsBand) {
    setTPE2IsAlbumArtist (1);
    pl_add_meta (it, "album artist", "Album Artist Value");
    pl_add_meta (it, "band", "Band Value");
    writeTags (3);

    playItem_t *read = readTags ();
    EXPECT_STREQ(pl_find_meta (read, "album artist"), "Album Artist Value");
    EXPECT_STREQ(pl_find_meta (read, "band"), "Band Value");
    pl_item_unref (read);
}

TEST_F(JunklibTPE2Tests, test_readOldLayoutWithDifferentTXXXAlbumArtist_tpe2IsAlbumArtist_readsTPE2AsBand) {
    setTPE2IsAlbumArtist (0);
    pl_add_meta (it, "album artist", "Album Artist Value");
    pl_add_meta (it, "band", "Band Value");
    writeTags (4);

    setTPE2IsAlbumArtist (1);
    playItem_t *read = readTags ();
    DB_metaInfo_t *meta = pl_meta_for_key (read, "album artist");
    ASSERT_NE(meta, nullptr);
    EXPECT_STREQ(meta->value, "Album Artist Value");
    EXPECT_EQ(meta->valuesize, (int)strlen ("Album Artist Value") + 1);
    EXPECT_STREQ(pl_find_meta (read, "band"), "Band Value");
    pl_item_unref (read);
}

TEST_F(JunklibTPE2Tests, test_readOldLayoutWithSameTXXXAlbumArtist_tpe2IsAlbumArtist_readsSingleAlbumArtist) {
    setTPE2IsAlbumArtist (0);
    pl_add_meta (it, "album artist", "Value");
    pl_add_meta (it, "band", "Value");
    writeTags (4);

    setTPE2IsAlbumArtist (1);
    playItem_t *read = readTags ();
    DB_metaInfo_t *meta = pl_meta_for_key (read, "album artist");
    ASSERT_NE(meta, nullptr);
    EXPECT_STREQ(meta->value, "Value");
    EXPECT_EQ(meta->valuesize, (int)strlen ("Value") + 1);
    EXPECT_EQ(pl_find_meta (read, "band"), nullptr);
    pl_item_unref (read);
}

TEST_F(JunklibTPE2Tests, test_rewriteOldLayout_tpe2IsAlbumArtist_convertsToNewLayout) {
    setTPE2IsAlbumArtist (0);
    pl_add_meta (it, "album artist", "Album Artist Value");
    pl_add_meta (it, "band", "Band Value");
    writeTags (4);

    setTPE2IsAlbumArtist (1);
    pl_item_unref (it);
    it = readTags ();
    writeTags (4);

    EXPECT_EQ(frameValue ("TPE2"), "Album Artist Value");
    EXPECT_EQ(frameValue ("TXXX", "BAND"), "Band Value");
    EXPECT_EQ(frameValue ("TXXX", "album artist"), "");
}

class JunklibID3v2DateTests: public JunklibTPE2Tests {
protected:
    // Replaces the first occurrence of the given bytes in the test file with other bytes of the same length
    void patchFile (const std::string &from, const std::string &to) {
        std::fstream f (_testFile, std::ios::binary | std::ios::in | std::ios::out);
        std::string data ((std::istreambuf_iterator<char> (f)), std::istreambuf_iterator<char> ());
        size_t pos = data.find (from);
        ASSERT_NE(pos, std::string::npos);
        f.seekp (pos);
        f.write (to.data (), to.size ());
    }

    // Returns the value of the given text frame of the tag, as an ASCII string
    static std::string tagFrameValue (DB_id3v2_tag_t *tag, const char *frame_id) {
        for (DB_id3v2_frame_t *f = tag->frames; f; f = f->next) {
            if (!strcmp (f->id, frame_id)) {
                const char *text = (const char *)f->data + 1;
                return std::string (text, strnlen (text, f->size - 1));
            }
        }
        return "";
    }

    std::string readYear () {
        playItem_t *read = readTags ();
        const char *year = pl_find_meta (read, "year");
        std::string res = year ? year : "";
        pl_item_unref (read);
        return res;
    }
};

TEST_F(JunklibID3v2DateTests, test_writeFullDate_id3v23_writesTYERAndDDMMTDAT) {
    pl_add_meta (it, "year", "2026-11-13");
    writeTags (3);

    EXPECT_EQ(frameValue ("TYER"), "2026");
    EXPECT_EQ(frameValue ("TDAT"), "1311");
}

TEST_F(JunklibID3v2DateTests, test_readTYERAndTDAT_id3v23_readsFullDate) {
    pl_add_meta (it, "year", "2026-11-13");
    writeTags (3);

    EXPECT_EQ(readYear (), "2026-11-13");
}

TEST_F(JunklibID3v2DateTests, test_readTDATWrittenAsMMDD_id3v23_readsFullDate) {
    pl_add_meta (it, "year", "2026-11-13");
    writeTags (3);
    patchFile ("1311", "1113");

    EXPECT_EQ(readYear (), "2026-11-13");
}

TEST_F(JunklibID3v2DateTests, test_readInvalidTDAT_id3v23_readsYearOnly) {
    pl_add_meta (it, "year", "2026-11-13");
    writeTags (3);
    patchFile ("1311", "1399");

    EXPECT_EQ(readYear (), "2026");
}

TEST_F(JunklibID3v2DateTests, test_rewriteYearOnly_id3v23_removesTDAT) {
    pl_add_meta (it, "year", "2026-11-13");
    writeTags (3);
    pl_replace_meta (it, "year", "2025");
    writeTags (3);

    EXPECT_EQ(frameValue ("TYER"), "2025");
    EXPECT_EQ(frameValue ("TDAT"), "");
    EXPECT_EQ(readYear (), "2025");
}

TEST_F(JunklibID3v2DateTests, test_convert23To24_TYERAndTDAT_combinedIntoTDRC) {
    pl_add_meta (it, "year", "2026-11-13");
    writeTags (3);

    DB_id3v2_tag_t tag23, tag24;
    memset (&tag23, 0, sizeof (tag23));
    memset (&tag24, 0, sizeof (tag24));
    DB_FILE *fp = vfs_fopen (_testFile);
    junk_id3v2_read_full (NULL, &tag23, fp);
    vfs_fclose (fp);
    junk_id3v2_convert_23_to_24 (&tag23, &tag24);

    EXPECT_EQ(tagFrameValue (&tag24, "TDRC"), "2026-11-13");
    EXPECT_EQ(tagFrameValue (&tag24, "TYER"), "");
    EXPECT_EQ(tagFrameValue (&tag24, "TDAT"), "");
    junk_id3v2_free (&tag23);
    junk_id3v2_free (&tag24);
}

TEST_F(JunklibID3v2DateTests, test_convert24To23_TDRC_splitIntoTYERAndDDMMTDAT) {
    pl_add_meta (it, "year", "2026-11-13");
    writeTags (4);

    DB_id3v2_tag_t tag24, tag23;
    memset (&tag24, 0, sizeof (tag24));
    memset (&tag23, 0, sizeof (tag23));
    DB_FILE *fp = vfs_fopen (_testFile);
    junk_id3v2_read_full (NULL, &tag24, fp);
    vfs_fclose (fp);
    junk_id3v2_convert_24_to_23 (&tag24, &tag23);

    EXPECT_EQ(tagFrameValue (&tag23, "TYER"), "2026");
    EXPECT_EQ(tagFrameValue (&tag23, "TDAT"), "1311");
    junk_id3v2_free (&tag24);
    junk_id3v2_free (&tag23);
}

TEST_F(JunklibID3v2DateTests, test_rewrite23As24_TYERAndTDAT_writesFullTDRC) {
    pl_add_meta (it, "year", "2026-11-13");
    writeTags (3);
    pl_item_unref (it);
    it = readTags ();
    writeTags (4);

    EXPECT_EQ(frameValue ("TDRC"), "2026-11-13");
    EXPECT_EQ(frameValue ("TYER"), "");
    EXPECT_EQ(frameValue ("TDAT"), "");
}

class JunklibID3v1Tests: public JunklibTPE2Tests {
protected:
    // Writes the ID3v1 tag, and returns the 30 bytes of its title
    std::string writtenTitle (const std::string &title, const char *charset) {
        pl_add_meta (it, "title", title.c_str ());
        pl_add_meta (it, "artist", "Artist");
        EXPECT_EQ(junk_rewrite_tags (it, JUNK_WRITE_ID3V1, 3, charset), 0);
        std::ifstream f (_testFile, std::ios::binary);
        std::string data ((std::istreambuf_iterator<char> (f)), std::istreambuf_iterator<char> ());
        if (data.size () < 128 || data.compare (data.size () - 128, 3, "TAG")) {
            return "no tag";
        }
        EXPECT_STREQ(data.substr (data.size () - 128 + 33, 30).c_str (), "Artist");
        return data.substr (data.size () - 128 + 3, 30);
    }
};

TEST_F(JunklibID3v1Tests, test_writeLongTitle_id3v1_writesTheBeginning) {
    EXPECT_EQ(writtenTitle (std::string (2000, 'y'), "cp1252"), std::string (30, 'y'));
}

TEST_F(JunklibID3v1Tests, test_writeLongTitleWithNonASCII_id3v1_writesTheBeginning) {
    std::string title;
    for (int i = 0; i < 1000; i++) {
        title += "é";
    }
    EXPECT_EQ(writtenTitle (title, "cp1252"), std::string (30, '\xe9'));
}

TEST_F(JunklibID3v1Tests, test_writeTitleOf30Characters_id3v1_writesAll) {
    EXPECT_EQ(writtenTitle (std::string (30, 'y'), "cp1252"), std::string (30, 'y'));
}

TEST_F(JunklibID3v1Tests, test_writeUTF8Title_id3v1_isNotCutInsideCharacter) {
    EXPECT_EQ(writtenTitle (std::string (29, 'y') + "é", "utf-8"), std::string (29, 'y') + '\0');
}

class JunklibUnicodeTests: public JunklibTPE2Tests {
protected:
    // The text in UTF-16LE, without a byte order mark
    static std::string utf16 (const std::u16string &text) {
        std::string res;
        for (char16_t c : text) {
            res += (char)(c & 0xff);
            res += (char)(c >> 8);
        }
        return res;
    }

    // Returns the data of the first frame with the given id and beginning, with the byte of the encoding
    std::string frameData (const char *frame_id, const std::string &beginning = "") {
        std::string res;
        DB_id3v2_tag_t id3v2;
        memset (&id3v2, 0, sizeof (id3v2));
        DB_FILE *fp = vfs_fopen (_testFile);
        junk_id3v2_read_full (NULL, &id3v2, fp);
        vfs_fclose (fp);
        for (DB_id3v2_frame_t *f = id3v2.frames; f; f = f->next) {
            std::string data ((const char *)f->data, f->size);
            if (!strcmp (f->id, frame_id) && !data.compare (0, beginning.size (), beginning)) {
                res = data;
                break;
            }
        }
        junk_id3v2_free (&id3v2);
        return res;
    }

    // Replaces the test file with one which has the given ID3v2 frame only
    void writeFileWithFrame (int version, const std::string &frame_id, const std::string &data) {
        std::string frame = frame_id + std::string (3, '\0') + (char)data.size () + std::string (2, '\0') + data;
        ASSERT_LT(frame.size (), 128); // the sizes are written as one byte
        std::ofstream f (_testFile, std::ios::binary | std::ios::trunc);
        f << "ID3" << (char)version << std::string (5, '\0') << (char)frame.size () << frame << std::string (512, '\0');
    }

    // Returns all values of the field, each with the zero byte after it
    std::string readValues (const char *key) {
        playItem_t *read = readTags ();
        DB_metaInfo_t *meta = pl_meta_for_key (read, key);
        std::string res = meta ? std::string (meta->value, meta->valuesize) : "";
        pl_item_unref (read);
        return res;
    }

    static std::string values (const std::vector<std::string> &list) {
        std::string res;
        for (const std::string &value : list) {
            res += value + '\0';
        }
        return res;
    }

    const std::string zero = std::string (1, '\0');
    const std::string bom8 = "\xEF\xBB\xBF";
};

TEST_F(JunklibUnicodeTests, test_writeEmoji_id3v23_writesSurrogatePairs) {
    pl_add_meta (it, "title", "Moon 🌙");
    pl_add_meta (it, "comment", "Comment 🌙");
    pl_add_meta (it, "mood 🌙", "👩‍🚀");
    writeTags (3);

    EXPECT_EQ(frameData ("TIT2"), "\x01" + utf16 (u"\uFEFFMoon 🌙"));
    EXPECT_EQ(frameData ("COMM"), "\x01" "eng" + utf16 (u"\uFEFF" + std::u16string (1, 0) + u"Comment 🌙"));
    EXPECT_EQ(frameData ("TXXX", "\x01" + utf16 (u"\uFEFFmood")), "\x01" + utf16 (u"\uFEFFmood 🌙" + std::u16string (1, 0) + u"👩‍🚀"));
}

TEST_F(JunklibUnicodeTests, test_writeEmoji_id3v23_readsTheSame) {
    pl_add_meta (it, "title", "Moon 🌙");
    pl_add_meta (it, "comment", "Comment 🌙");
    pl_add_meta (it, "mood 🌙", "👩‍🚀");
    writeTags (3);

    EXPECT_EQ(readValues ("title"), values ({"Moon 🌙"}));
    EXPECT_EQ(readValues ("comment"), values ({"Comment 🌙"}));
    EXPECT_EQ(readValues ("mood 🌙"), values ({"👩‍🚀"}));
}

TEST_F(JunklibUnicodeTests, test_readSurrogatePairs_id3v23_bothByteOrders) {
    writeFileWithFrame (3, "TIT2", "\x01" + utf16 (u"\uFEFFMoon 🌙"));
    EXPECT_EQ(readValues ("title"), values ({"Moon 🌙"}));

    std::string data = utf16 (u"\uFEFFMoon 🌙");
    for (size_t i = 0; i < data.size (); i += 2) {
        std::swap (data[i], data[i + 1]);
    }
    writeFileWithFrame (3, "TIT2", "\x01" + data);
    EXPECT_EQ(readValues ("title"), values ({"Moon 🌙"}));
}

TEST_F(JunklibUnicodeTests, test_writeTextWithoutEmoji_encodingAndBytesStay) {
    pl_add_meta (it, "title", "Plain");
    pl_add_meta (it, "artist", "é€");
    pl_add_meta (it, "album", "Тиша");
    pl_add_meta (it, "composer", "静か");
    pl_append_meta (it, "composer", "B");
    pl_add_meta (it, "comment", "Тиша");
    pl_add_meta (it, "zone", "静か");
    writeTags (3);

    EXPECT_EQ(frameData ("TIT2"), zero + "Plain");
    EXPECT_EQ(frameData ("TPE1"), zero + "\xe9\x80");
    EXPECT_EQ(frameData ("TALB"), "\x01" + utf16 (u"\uFEFFТиша"));
    EXPECT_EQ(frameData ("TCOM"), "\x01" + utf16 (u"\uFEFF静か / B"));
    EXPECT_EQ(frameData ("COMM"), "\x01" "eng" + utf16 (u"\uFEFF" + std::u16string (1, 0) + u"Тиша"));
    EXPECT_EQ(frameData ("TXXX", "\x01" + utf16 (u"\uFEFFzone")), "\x01" + utf16 (u"\uFEFFzone" + std::u16string (1, 0) + u"静か"));

    writeTags (4);
    EXPECT_EQ(frameData ("TIT2"), "\x03" + values ({"Plain"}));
    EXPECT_EQ(frameData ("TPE1"), "\x03" + values ({"é€"}));
    EXPECT_EQ(frameData ("TALB"), "\x03" + values ({"Тиша"}));
    EXPECT_EQ(frameData ("TCOM"), "\x03" + values ({"静か", "B"}));
    EXPECT_EQ(frameData ("COMM"), "\x03" "eng" + zero + "Тиша");
}

TEST_F(JunklibUnicodeTests, test_readValuesWithByteOrderMarks_marksAreNotInTheValues) {
    const std::u16string sep (1, 0);
    writeFileWithFrame (3, "TCOM", "\x01" + utf16 (u"\uFEFFOne" + sep + u"\uFEFFTwo" + sep + u"\uFEFFТри"));
    EXPECT_EQ(readValues ("composer"), values ({"One", "Two", "Три"}));

    writeFileWithFrame (4, "TIT2", "\x01" + utf16 (u"\uFEFFOne" + sep + u"\uFEFFTwo"));
    EXPECT_EQ(readValues ("title"), values ({"One", "Two"}));

    writeFileWithFrame (3, "TXXX", "\x01" + utf16 (u"\uFEFFmood" + sep + u"\uFEFFOne" + sep + u"\uFEFFTwo"));
    EXPECT_EQ(readValues ("mood"), values ({"One", "Two"}));

    writeFileWithFrame (3, "COMM", "\x01" "eng" + utf16 (u"\uFEFF" + sep + u"\uFEFFOne"));
    EXPECT_EQ(readValues ("comment"), values ({"One"}));
}

TEST_F(JunklibUnicodeTests, test_readMarksWrittenByOlderVersions_marksAreNotInTheValues) {
    // these versions have read the marks as a part of the second value, and then written them
    writeFileWithFrame (3, "TCOM", "\x01" + utf16 (u"\uFEFFOne / \uFEFFTwo"));
    EXPECT_EQ(readValues ("composer"), values ({"One", "Two"}));

    writeFileWithFrame (4, "TCOM", "\x03" + values ({"One", bom8 + "Two"}));
    EXPECT_EQ(readValues ("composer"), values ({"One", "Two"}));

    pl_add_meta (it, "composer", "One");
    pl_append_meta (it, "composer", (bom8 + "Two").c_str ());
    junk_rewrite_tags (it, JUNK_STRIP_ID3V2 | JUNK_WRITE_APEV2, 3, NULL);
    playItem_t *read = pl_item_alloc_init (_testFile, "stdmpg");
    DB_FILE *fp = vfs_fopen (_testFile);
    junk_apev2_read (read, fp);
    vfs_fclose (fp);
    DB_metaInfo_t *meta = pl_meta_for_key (read, "composer");
    ASSERT_NE(meta, nullptr);
    EXPECT_EQ(std::string (meta->value, meta->valuesize), values ({"One", "Two"}));
    pl_item_unref (read);
}

TEST_F(JunklibUnicodeTests, test_readMarkInsideValue_isKept) {
    writeFileWithFrame (3, "TIT2", "\x01" + utf16 (u"\uFEFFOne\uFEFFTwo"));
    EXPECT_EQ(readValues ("title"), values ({"One" + bom8 + "Two"}));
}

// With a leak checker, this finds the buffers of the values which could not be converted
TEST_F(JunklibUnicodeTests, test_writeValuesWhichCantBeConverted_id3v23_writesTheOtherFields) {
    pl_add_meta (it, "title", "bad \xff\xfe");
    pl_add_meta (it, "comment", "bad \xff\xfe");
    pl_add_meta (it, "mood", "bad \xff\xfe");
    pl_add_meta (it, "artist", "Тиша");
    pl_add_meta (it, "zone", "Тиша");
    writeTags (3);

    EXPECT_EQ(readValues ("title"), "");
    EXPECT_EQ(readValues ("comment"), "");
    EXPECT_EQ(readValues ("mood"), "");
    EXPECT_EQ(readValues ("artist"), values ({"Тиша"}));
    EXPECT_EQ(readValues ("zone"), values ({"Тиша"}));
}

class JunklibReplaceFileTests: public JunklibTPE2Tests {
protected:
    void SetUp() override {
        JunklibTPE2Tests::SetUp ();
        ASSERT_EQ(platform_temp_path_for (_testFile, ".temp", _tempFile, sizeof (_tempFile)), 0);
        _savedApi = deadbeef;
        _api = *deadbeef;
        deadbeef = &_api;
        _replacedFile = _testFile;
    }

    void TearDown() override {
        deadbeef = _savedApi;
        JunklibTPE2Tests::TearDown ();
    }

    // The source is closed just before the new file gets its name. A folder can't be replaced with a file.
    static void closeAndPutFolder (DB_FILE *fp) {
        _savedApi->fclose (fp);
        unlink (_replacedFile);
        mkdir (_replacedFile, 0755);
    }

    // Reads nothing from this part of the file, like from a damaged disk
    static size_t readExceptDamagedPart (void *ptr, size_t size, size_t nmemb, DB_FILE *stream) {
        int64_t begin = _savedApi->ftell (stream);
        int64_t end = begin + (int64_t)(size * nmemb);
        if (begin < _damagedEnd && end > _damagedBegin) {
            nmemb = begin < _damagedBegin ? (size_t)(_damagedBegin - begin) / size : 0;
        }
        return nmemb ? _savedApi->fread (ptr, size, nmemb, stream) : 0;
    }

    static int seekExceptTo100 (DB_FILE *stream, int64_t offset, int whence) {
        return whence == SEEK_SET && offset == 100 ? -1 : _savedApi->fseek (stream, offset, whence);
    }

    void writeFile (const std::string &content) {
        std::ofstream file (_testFile, std::ios::binary | std::ios::trunc);
        file << content;
    }

    std::string fileContent () {
        std::ifstream file (_testFile, std::ios::binary);
        return std::string (std::istreambuf_iterator<char> (file), std::istreambuf_iterator<char> ());
    }

    // An ID3v2.3 tag of this size, with a picture
    static std::string id3v2WithPicture (size_t size) {
        std::string res = "ID3\x03" + std::string (4, '\0') + (char)((size - 10) >> 7) + (char)((size - 10) & 0x7f);
        size_t frame_size = size - 20;
        return res + "APIC" + std::string (2, '\0') + (char)(frame_size >> 8) + (char)frame_size + std::string (2, '\0') + std::string (frame_size, 'p');
    }

    // An APEv2 tag with a picture, without a header
    static std::string apev2WithPicture () {
        std::string picture = "cover.jpg" + std::string (1, '\0') + std::string (50, 'p');
        const std::string zeros (3, '\0');
        std::string item = (char)picture.size () + zeros + "\x02" + zeros + "Cover Art (Front)" + std::string (1, '\0') + picture;
        return item + "APETAGEX" + "\xd0\x07" + std::string (2, '\0') + (char)(item.size () + 32) + zeros + "\x01" + zeros + std::string (12, '\0');
    }

    // The tags can't be written, and nothing is changed
    void expectFailure (uint32_t junk_flags) {
        std::string before = fileContent ();
        uint32_t flags = pl_get_item_flags (it);
        pl_replace_meta (it, "title", "Title");
        EXPECT_EQ(junk_rewrite_tags (it, junk_flags, 3, NULL), -1);
        EXPECT_EQ(fileContent (), before);
        EXPECT_NE(access (_tempFile, F_OK), 0);
        EXPECT_EQ(pl_get_item_flags (it), flags);
    }

    static int64_t _damagedBegin;
    static int64_t _damagedEnd;
    static DB_functions_t *_savedApi;
    static const char *_replacedFile;
    DB_functions_t _api;
    char _tempFile[PATH_MAX];
};

DB_functions_t *JunklibReplaceFileTests::_savedApi;
const char *JunklibReplaceFileTests::_replacedFile;
int64_t JunklibReplaceFileTests::_damagedBegin;
int64_t JunklibReplaceFileTests::_damagedEnd;

TEST_F(JunklibReplaceFileTests, test_rewriteTags_audioCantBeRead_failsAndKeepsFile) {
    _api.fread = readExceptDamagedPart;
    writeFile (id3v2WithPicture (100) + std::string (20000, 'a'));
    const int64_t parts[][2] = { { 100, 20100 }, { 8292, 20100 }, { 10000, 10001 }, { 20099, 20100 } };
    for (const auto &part : parts) {
        _damagedBegin = part[0];
        _damagedEnd = part[1];
        expectFailure (JUNK_WRITE_ID3V2);
        expectFailure (JUNK_WRITE_APEV2);
    }
}

TEST_F(JunklibReplaceFileTests, test_rewriteTags_audioCantBeFound_failsAndKeepsFile) {
    _api.fseek = seekExceptTo100;
    writeFile (id3v2WithPicture (100) + std::string (20000, 'a'));
    expectFailure (JUNK_WRITE_ID3V2);
}

// Otherwise the pictures in the tag would be lost
TEST_F(JunklibReplaceFileTests, test_rewriteTags_oldTagCantBeRead_failsAndKeepsFile) {
    _api.fread = readExceptDamagedPart;
    writeFile (id3v2WithPicture (100) + std::string (20000, 'a'));
    _damagedBegin = 50;
    _damagedEnd = 60;
    expectFailure (JUNK_WRITE_ID3V2);

    std::string apev2 = apev2WithPicture ();
    writeFile (std::string (20000, 'a') + apev2);
    _damagedBegin = 20050;
    _damagedEnd = 20060;
    expectFailure (JUNK_WRITE_APEV2);
}

TEST_F(JunklibReplaceFileTests, test_rewriteTags_oldTagIsLongerThanFile_failsAndKeepsFile) {
    writeFile (id3v2WithPicture (100).substr (0, 60));
    expectFailure (JUNK_WRITE_ID3V2);
}

TEST_F(JunklibReplaceFileTests, test_rewriteTags_audioOfAnySizeAndTagsAtTheEnd_areKept) {
    pl_add_meta (it, "title", "Title");
    std::string id3v1 = "TAG" + std::string (125, '1');
    std::string apev2 = apev2WithPicture ();
    for (size_t size : { 0, 1, 8191, 8192, 8193, 16384 }) {
        std::string audio (size, 'a');
        for (const std::string &end : { std::string (), id3v1, apev2, apev2 + id3v1 }) {
            for (const std::string &begin : { std::string (), id3v2WithPicture (100) }) {
                writeFile (begin + audio + end);
                EXPECT_EQ(junk_rewrite_tags (it, JUNK_WRITE_ID3V2, 3, NULL), 0);
                EXPECT_EQ(frameValue ("TIT2"), "Title");
                std::string content = fileContent ();
                ASSERT_GE(content.size (), 10);
                size_t tag_size = 10 + ((size_t)content[8] << 7) + content[9];
                EXPECT_EQ(content.substr (tag_size), audio + end) << size;
                EXPECT_EQ(content.find ("APIC") != std::string::npos, !begin.empty ());

                writeFile (begin + audio + end);
                EXPECT_EQ(junk_rewrite_tags (it, JUNK_WRITE_APEV2, 3, NULL), 0);
                content = fileContent ();
                EXPECT_EQ(content.compare (0, begin.size () + audio.size (), begin + audio), 0) << size;
                EXPECT_NE(content.find ("Title"), std::string::npos);
                EXPECT_EQ(content.find ("Cover Art") != std::string::npos, end.find ("Cover Art") != std::string::npos);
            }
        }
    }
}

// A tag with wrong frames can be read, and is replaced
TEST_F(JunklibReplaceFileTests, test_rewriteTags_oldTagIsInvalid_isReplaced) {
    std::string tag = id3v2WithPicture (100);
    tag[16] = 100; // the frame is longer than the tag
    writeFile (tag + "audio");
    pl_add_meta (it, "title", "Title");
    EXPECT_EQ(junk_rewrite_tags (it, JUNK_WRITE_ID3V2, 3, NULL), 0);
    EXPECT_EQ(frameValue ("TIT2"), "Title");
    std::string content = fileContent ();
    EXPECT_EQ(content.substr (content.size () - 5), "audio");
}

TEST_F(JunklibReplaceFileTests, test_rewriteTags_fileCantBeReplaced_failsWithoutTemporaryFile) {
    _api.fclose = closeAndPutFolder;
    pl_add_meta (it, "title", "Title");
    uint32_t flags = pl_get_item_flags (it);

    EXPECT_EQ(junk_rewrite_tags (it, JUNK_WRITE_ID3V2 | JUNK_WRITE_APEV2, 3, NULL), -1);

    EXPECT_NE(access (_tempFile, F_OK), 0);
    EXPECT_EQ(pl_get_item_flags (it), flags);
    EXPECT_EQ(rmdir (_testFile), 0);
}

// The folder would allow to replace it
TEST_F(JunklibReplaceFileTests, test_rewriteTags_readOnlyFile_failsAndKeepsFile) {
    ASSERT_EQ(chmod (_testFile, 0444), 0);
    if (access (_testFile, W_OK) == 0) {
        GTEST_SKIP() << "root can write to all files";
    }
    expectFailure (JUNK_WRITE_ID3V2);
    expectFailure (JUNK_WRITE_APEV2);

    struct stat st;
    ASSERT_EQ(stat (_testFile, &st), 0);
    EXPECT_EQ(st.st_mode & 0777, 0444);
}

TEST_F(JunklibReplaceFileTests, test_rewriteTags_linkToReadOnlyFile_failsAndKeepsLink) {
    const std::string link = std::string (_testFile) + ".link.mp3";
    ASSERT_EQ(symlink (_testFile, link.c_str ()), 0);
    ASSERT_EQ(chmod (_testFile, 0444), 0);
    if (access (_testFile, W_OK) == 0) {
        unlink (link.c_str ());
        GTEST_SKIP() << "root can write to all files";
    }
    pl_replace_meta (it, ":URI", link.c_str ());
    expectFailure (JUNK_WRITE_ID3V2);

    struct stat st;
    EXPECT_EQ(lstat (link.c_str (), &st), 0);
    EXPECT_TRUE(S_ISLNK (st.st_mode));
    unlink (link.c_str ());
}

class JunklibRemoveTXXXTests: public JunklibUnicodeTests {
protected:
    typedef std::vector<std::string> List;

    // The encodings of the texts in the frames
    enum Encoding { latin1, utf16le, utf16be, utf16beWithoutMark, utf8 };

    static std::string encoded (Encoding encoding, const std::string &text) {
        std::string res;
        for (char c : text) {
            switch (encoding) {
            case latin1:
            case utf8:
                res += c;
                break;
            case utf16le:
                res += std::string ({ c, 0 });
                break;
            case utf16be:
            case utf16beWithoutMark:
                res += std::string ({ 0, c });
                break;
            }
        }
        return res;
    }

    static std::string frameText (Encoding encoding, const std::string &name) {
        static const std::string starts[] = { std::string (1, '\0'), "\x01\xff\xfe", "\x01\xfe\xff", "\x02", "\x03" };
        return starts[encoding] + encoded (encoding, name + '\0' + "value");
    }

    // Makes a tag with fields of these names, removes the ones with the given name, and returns the names of the others
    static List namesAfterRemoving (int version, Encoding encoding, const List &names, const char *name) {
        DB_id3v2_tag_t tag;
        memset (&tag, 0, sizeof (tag));
        tag.version[0] = (uint8_t)version;
        DB_id3v2_frame_t **tail = &tag.frames;
        for (const std::string &frame_name : names) {
            std::string text = frameText (encoding, frame_name);
            DB_id3v2_frame_t *f = (DB_id3v2_frame_t *)calloc (1, sizeof (DB_id3v2_frame_t) + text.size ());
            strcpy (f->id, "TXXX");
            f->size = (uint32_t)text.size ();
            memcpy (f->data, text.data (), text.size ());
            *tail = f;
            tail = &f->next;
        }

        junk_id3v2_remove_txxx_frame (&tag, name);

        List res;
        for (DB_id3v2_frame_t *f = tag.frames; f; f = f->next) {
            std::string text ((const char *)f->data, f->size);
            for (const std::string &frame_name : names) {
                if (text == frameText (encoding, frame_name)) {
                    res.push_back (frame_name);
                    break;
                }
            }
        }
        junk_id3v2_free (&tag);
        return res;
    }

    static void expectNames (const List &names, const char *name, const List &expected) {
        static const std::pair<int, Encoding> variants[] = {
            { 3, latin1 }, { 3, utf16le }, { 3, utf16be }, { 4, latin1 }, { 4, utf16le }, { 4, utf16be }, { 4, utf16beWithoutMark }, { 4, utf8 },
        };
        for (const auto &variant : variants) {
            EXPECT_EQ(namesAfterRemoving (variant.first, variant.second, names, name), expected)
                << "version 2." << variant.first << ", encoding " << variant.second;
        }
    }
};

TEST_F(JunklibRemoveTXXXTests, test_removeTXXX_nameIsBeginningOfAnotherName_otherIsKept) {
    expectNames ({"catalognumber", "catalog"}, "catalog", {"catalognumber"});
    expectNames ({"catalog", "catalognumber"}, "catalog", {"catalognumber"});
    expectNames ({"catalog", "catalognumber"}, "catalognumber", {"catalog"});
    expectNames ({"catalognumber"}, "catalog", {"catalognumber"});
}

TEST_F(JunklibRemoveTXXXTests, test_removeTXXX_betweenOtherFields_othersAreKept) {
    expectNames ({"mood", "catalog", "zone"}, "catalog", {"mood", "zone"});
    expectNames ({"mood", "zone", "catalog"}, "catalog", {"mood", "zone"});
}

TEST_F(JunklibRemoveTXXXTests, test_removeTXXX_severalWithTheName_allAreRemoved) {
    expectNames ({"catalog"}, "catalog", {});
    expectNames ({"catalog", "Catalog", "mood", "CATALOG"}, "catalog", {"mood"});
}

TEST_F(JunklibRemoveTXXXTests, test_writeFieldsWithTheSameBeginning_allAreWritten) {
    pl_add_meta (it, "catalognumber", "1");
    pl_add_meta (it, "catalog", "2");
    pl_add_meta (it, "catalogue", "3");
    for (int version = 3; version <= 4; version++) {
        writeTags (version);
        EXPECT_EQ(readValues ("catalognumber"), values ({"1"}));
        EXPECT_EQ(readValues ("catalog"), values ({"2"}));
        EXPECT_EQ(readValues ("catalogue"), values ({"3"}));
    }
}

/// The fields which are written to other frames than text frames, for both versions of the tag
class JunklibCommentFrameTests: public JunklibUnicodeTests, public ::testing::WithParamInterface<int> {
protected:
    using List = std::vector<std::string>;

    void write (uint32_t flags = JUNK_WRITE_ID3V2) {
        ASSERT_EQ(junk_rewrite_tags (it, flags, GetParam (), NULL), 0);
    }

    // Replaces the track with one which has the tags of the file, as after a reload
    void reload () {
        playItem_t *res = pl_item_alloc_init (_testFile, "stdmpg");
        DB_FILE *fp = vfs_fopen (_testFile);
        junk_apev2_read (res, fp);
        junk_id3v2_read (res, fp);
        vfs_fclose (fp);
        pl_item_unref (it);
        it = res;
    }

    std::string valuesOfTrack (const char *key) {
        DB_metaInfo_t *meta = pl_meta_for_key (it, key);
        return meta ? std::string (meta->value, meta->valuesize) : "";
    }

    // The frames COMM, USLT and TXXX as "ID:description=text", with ASCII texts
    List frames () {
        List res;
        DB_id3v2_tag_t id3v2;
        memset (&id3v2, 0, sizeof (id3v2));
        DB_FILE *fp = vfs_fopen (_testFile);
        junk_id3v2_read_full (NULL, &id3v2, fp);
        vfs_fclose (fp);
        for (DB_id3v2_frame_t *f = id3v2.frames; f; f = f->next) {
            std::string id = f->id;
            if (id != "COMM" && id != "USLT" && id != "TXXX") {
                continue;
            }
            size_t offset = id == "TXXX" ? 1 : 4; // the encoding, and the language
            std::string data ((const char *)f->data + offset, f->size - offset);
            size_t descriptionSize = data.find ('\0');
            std::string text = data.substr (descriptionSize + 1);
            res.push_back (id + ":" + data.substr (0, descriptionSize) + "=" + text.substr (0, text.find ('\0')));
        }
        junk_id3v2_free (&id3v2);
        return res;
    }

    // The value of a text item of the APEv2 tag
    std::string apev2Item (const char *key) {
        std::string res;
        DB_apev2_tag_t apev2;
        memset (&apev2, 0, sizeof (apev2));
        DB_FILE *fp = vfs_fopen (_testFile);
        junk_apev2_read_full (NULL, &apev2, fp);
        vfs_fclose (fp);
        for (DB_apev2_frame_t *f = apev2.frames; f; f = f->next) {
            if (!strcasecmp (f->key, key)) {
                res.assign ((const char *)f->data, strnlen ((const char *)f->data, f->size));
            }
        }
        junk_apev2_free (&apev2);
        return res;
    }

    // Replaces the file with one which has different lyrics in USLT and TXXX, as older versions wrote it, and loads it
    void loadFileWithTwoLyrics () {
        std::string uslt = zero + "eng" + zero + "Real";
        std::string txxx = zero + "lyrics" + zero + "Copy";
        loadFile (frame ("USLT", uslt) + frame ("TXXX", txxx));
        ASSERT_EQ(valuesOfTrack ("lyrics"), values ({"Real", "Copy"}));
        ASSERT_EQ(valuesOfTrack ("unsynced lyrics"), "");
    }

    // The same file, with the fields of a track which an older version has loaded and saved in a playlist
    void loadOldTrackWithTwoLyrics () {
        loadFileWithTwoLyrics ();
        pl_replace_meta (it, "lyrics", "Copy");
        pl_replace_meta (it, "unsynced lyrics", "Real");
    }

    // Replaces the file with one which has these frames, and loads it
    void loadFile (const std::string &frames, int version = 0) {
        ASSERT_LT(frames.size (), 128);
        std::ofstream f (_testFile, std::ios::binary | std::ios::trunc);
        f << "ID3" << (char)(version ? version : GetParam ()) << std::string (5, '\0') << (char)frames.size () << frames
          << std::string (512, '\0');
        f.close ();
        reload ();
    }

    static std::string frame (const std::string &id, const std::string &data) {
        return id + std::string (3, '\0') + (char)data.size () + std::string (2, '\0') + data;
    }
};

TEST_P(JunklibCommentFrameTests, test_writeComment_isWrittenOnce) {
    pl_add_meta (it, "comment", "Text");
    write ();
    EXPECT_EQ(frames (), (List{"COMM:=Text"}));
}

TEST_P(JunklibCommentFrameTests, test_writeSeveralComments_allAreKeptAfterEachWrite) {
    pl_append_meta (it, "comment", "One");
    pl_append_meta (it, "comment", "Two");
    for (int i = 0; i < 3; i++) {
        write ();
        EXPECT_EQ(frames (), (List{"COMM:=One", "COMM:2=Two"}));
        reload ();
        EXPECT_EQ(valuesOfTrack ("comment"), values ({"One", "Two"}));
    }
}

TEST_P(JunklibCommentFrameTests, test_writeLyrics_areWrittenToUSLT) {
    pl_add_meta (it, "lyrics", "Text");
    write ();
    EXPECT_EQ(frames (), (List{"USLT:=Text"}));
    reload ();
    EXPECT_EQ(valuesOfTrack ("lyrics"), values ({"Text"}));
    EXPECT_EQ(valuesOfTrack ("unsynced lyrics"), "");
}

TEST_P(JunklibCommentFrameTests, test_readLyrics_ofVersion22) {
    std::string ult = zero + "eng" + zero + "Text";
    loadFile (std::string ("ULT") + zero + zero + (char)ult.size () + ult + std::string (10, '\0'), 2);
    EXPECT_EQ(valuesOfTrack ("lyrics"), values ({"Text"}));
    EXPECT_EQ(valuesOfTrack ("unsynced lyrics"), "");
}

TEST_P(JunklibCommentFrameTests, test_severalLyricsFrames_allTextsStayAfterEachWrite) {
    loadFile (frame ("USLT", zero + "eng" + zero + "One") + frame ("USLT", zero + "deu" + "Text" + zero + "Two"));
    for (int i = 0; i < 3; i++) {
        EXPECT_EQ(valuesOfTrack ("lyrics"), values ({"One", "Two"}));
        write ();
        EXPECT_EQ(frames (), (List{"USLT:=One", "USLT:2=Two"}));
        reload ();
    }
}

TEST_P(JunklibCommentFrameTests, test_lyricsInUSLTAndAPEv2_eachTextStaysOnce) {
    for (const char *key : { "lyrics", "unsynced lyrics" }) {
        for (const char *text : { "Real", "Other" }) {
            std::string uslt = frame ("USLT", zero + "eng" + zero + "Real");
            bool same = !strcmp (text, "Real");
            loadFile (uslt);
            pl_delete_meta (it, "lyrics");
            pl_add_meta (it, key, text);
            write (JUNK_WRITE_APEV2);
            ASSERT_EQ(apev2Item (key), text);
            ASSERT_EQ(frames (), (List{"USLT:=Real"}));
            reload ();
            for (int i = 0; i < 2; i++) {
                std::string lyrics = valuesOfTrack ("lyrics");
                EXPECT_EQ(lyrics.size (), same ? 5 : 11) << key;
                EXPECT_NE(lyrics.find ("Real"), std::string::npos) << key;
                EXPECT_NE(lyrics.find (text), std::string::npos) << key;
                EXPECT_EQ(valuesOfTrack ("unsynced lyrics"), "") << key;
                write (JUNK_WRITE_ID3V2 | JUNK_WRITE_APEV2);
                EXPECT_EQ(frames ().size (), same ? 1 : 2) << key;
                EXPECT_EQ(apev2Item ("unsynced lyrics"), "") << key;
                reload ();
            }
        }
    }
}

TEST_P(JunklibCommentFrameTests, test_writeUnsyncedLyrics_areWrittenOnce) {
    pl_add_meta (it, "unsynced lyrics", "Text");
    write ();
    EXPECT_EQ(frames (), (List{"USLT:=Text"}));
}

TEST_P(JunklibCommentFrameTests, test_editLyrics_fileHasUSLT_replacesText) {
    pl_add_meta (it, "lyrics", "Old");
    write ();
    reload ();
    pl_replace_meta (it, "lyrics", "New");
    write ();
    EXPECT_EQ(frames (), (List{"USLT:=New"}));
}

TEST_P(JunklibCommentFrameTests, test_editLyrics_fileHasTwoDifferentLyrics_editedOnesReplaceBoth) {
    loadFileWithTwoLyrics ();
    pl_replace_meta (it, "lyrics", "New");
    write ();
    EXPECT_EQ(frames (), (List{"USLT:=New"}));

    for (const char *key : { "lyrics", "unsynced lyrics" }) {
        loadOldTrackWithTwoLyrics ();
        pl_replace_meta (it, key, "New");
        write ();
        EXPECT_EQ(frames (), (List{"USLT:=New"})) << key;
    }
}

TEST_P(JunklibCommentFrameTests, test_removeLyrics_noneAreWritten) {
    loadFileWithTwoLyrics ();
    pl_delete_meta (it, "lyrics");
    write ();
    EXPECT_EQ(frames (), List ());

    loadOldTrackWithTwoLyrics ();
    pl_delete_meta (it, "lyrics");
    pl_delete_meta (it, "unsynced lyrics");
    write ();
    EXPECT_EQ(frames (), List ());
}

TEST_P(JunklibCommentFrameTests, test_oldTrack_removeOneOfTwoLyrics_theOtherIsWrittenToUSLT) {
    loadOldTrackWithTwoLyrics ();
    pl_delete_meta (it, "lyrics");
    write ();
    EXPECT_EQ(frames (), (List{"USLT:=Real"}));

    loadOldTrackWithTwoLyrics ();
    pl_delete_meta (it, "unsynced lyrics");
    write ();
    EXPECT_EQ(frames (), (List{"USLT:=Copy"}));
}

TEST_P(JunklibCommentFrameTests, test_editTitle_fileHasTwoDifferentLyrics_bothStay) {
    loadFileWithTwoLyrics ();
    pl_replace_meta (it, "title", "New");
    write ();
    EXPECT_EQ(frames (), (List{"USLT:=Real", "USLT:2=Copy"}));

    loadOldTrackWithTwoLyrics ();
    pl_replace_meta (it, "title", "New");
    write ();
    EXPECT_EQ(frames (), (List{"USLT:=Copy", "USLT:2=Real"}));
}

TEST_P(JunklibCommentFrameTests, test_oldTrack_editLyrics_noOldTextStays) {
    for (const char *key : { "lyrics", "unsynced lyrics" }) {
        loadFile (frame ("USLT", zero + "eng" + zero + "Old"));
        pl_delete_meta (it, "lyrics");
        pl_add_meta (it, "unsynced lyrics", "Old");
        pl_replace_meta (it, key, "New");
        write (JUNK_WRITE_ID3V2 | JUNK_WRITE_APEV2);
        EXPECT_EQ(frames (), (List{"USLT:=New"})) << key;
        EXPECT_EQ(apev2Item (key), "New");
        reload ();
        EXPECT_EQ(valuesOfTrack ("lyrics"), values ({"New"})) << key;
        EXPECT_EQ(valuesOfTrack ("unsynced lyrics"), "") << key;
    }
}

TEST_P(JunklibCommentFrameTests, test_oldTrack_editTitle_lyricsAreWrittenOnce) {
    loadFile (frame ("USLT", zero + "eng" + zero + "Text"));
    pl_delete_meta (it, "lyrics");
    pl_add_meta (it, "unsynced lyrics", "Text");
    pl_replace_meta (it, "title", "New");
    write ();
    EXPECT_EQ(frames (), (List{"USLT:=Text"}));
}

TEST_P(JunklibCommentFrameTests, test_writeTwoDifferentLyrics_fileHasNone_bothAreWritten) {
    pl_add_meta (it, "lyrics", "One");
    pl_add_meta (it, "unsynced lyrics", "Two");
    write ();
    EXPECT_EQ(frames (), (List{"USLT:=One", "USLT:2=Two"}));
}

TEST_P(JunklibCommentFrameTests, test_editLyrics_fileHasAPEv2Too_noOldTextStays) {
    pl_add_meta (it, "unsynced lyrics", "Old");
    write (JUNK_WRITE_ID3V2 | JUNK_WRITE_APEV2);
    EXPECT_EQ(apev2Item ("unsynced lyrics"), "Old");
    reload ();
    pl_replace_meta (it, "lyrics", "New");
    write (JUNK_WRITE_ID3V2 | JUNK_WRITE_APEV2);
    EXPECT_EQ(frames (), (List{"USLT:=New"}));
    EXPECT_EQ(apev2Item ("lyrics"), "New");
    EXPECT_EQ(apev2Item ("unsynced lyrics"), "");
}

TEST_P(JunklibCommentFrameTests, test_writeOnlyAPEv2_fieldsKeepTheirNames) {
    pl_add_meta (it, "comment", "Text");
    pl_add_meta (it, "lyrics", "One");
    pl_add_meta (it, "unsynced lyrics", "Two");
    write (JUNK_WRITE_APEV2);
    EXPECT_EQ(apev2Item ("comment"), "Text");
    EXPECT_EQ(apev2Item ("lyrics"), "One");
    EXPECT_EQ(apev2Item ("unsynced lyrics"), "Two");
}

TEST_P(JunklibCommentFrameTests, test_writeTotals_withNumbers_areNotWrittenAgain) {
    pl_add_meta (it, "track", "1");
    pl_add_meta (it, "numtracks", "9");
    pl_add_meta (it, "disc", "2");
    pl_add_meta (it, "numdiscs", "3");
    write ();
    EXPECT_EQ(frames (), List ());
    EXPECT_EQ(frameValue ("TRCK"), "1/9");
    EXPECT_EQ(frameValue ("TPOS"), "2/3");
}

TEST_P(JunklibCommentFrameTests, test_writeTotals_withoutNumbers_areNotLost) {
    pl_add_meta (it, "numtracks", "9");
    pl_add_meta (it, "numdiscs", "3");
    write ();
    reload ();
    EXPECT_EQ(valuesOfTrack ("numtracks"), values ({"9"}));
    EXPECT_EQ(valuesOfTrack ("numdiscs"), values ({"3"}));
}

INSTANTIATE_TEST_SUITE_P(, JunklibCommentFrameTests, ::testing::Values (3, 4));
