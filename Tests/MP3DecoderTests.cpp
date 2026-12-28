//
//  MP3Decoder.m
//  Tests
//
//  Created by Oleksiy Yakovenko on 03/07/2018.
//  Copyright © 2018 Oleksiy Yakovenko. All rights reserved.
//

#include "conf.h"
#include "logger.h"
#include <deadbeef/deadbeef.h>
#include <deadbeef/common.h>
#include "playlist.h"
#include <gtest/gtest.h>
#include <math.h>

extern DB_functions_t *deadbeef;

class MP3DecoderTests: public ::testing::Test {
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
};

static float maxDifference(const unsigned char *buffer1, const unsigned char *buffer2, int64_t size) {
    const float *samples1 = (const float *)buffer1;
    const float *samples2 = (const float *)buffer2;
    float res = 0;
    for (int64_t i = 0; i < size / (int64_t)sizeof (float); i++) {
        res = fmaxf (res, fabsf (samples1[i] - samples2[i]));
    }
    return res;
}

// tolerance: the largest allowed difference of a sample, whose full scale is 1
static void runMp3TwoPieceTestWithBackend(int backend, float tolerance) {
    deadbeef->conf_set_int ("mp3.backend", backend);

    char path[PATH_MAX];
    snprintf (path, sizeof (path), "%s/TestData/chirp-1sec.mp3", dbplugindir);

    playlist_t *plt = plt_alloc ("testplt");

    DB_playItem_t *it = deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, NULL, path, NULL, NULL, NULL);


    DB_decoder_t *dec = (DB_decoder_t *)deadbeef->plug_get_for_id ("stdmpg");

    DB_fileinfo_t *fi = dec->open (0);
    dec->init (fi, it);

    const int64_t size = 44100*2*sizeof(uint16_t);
    unsigned char *buffer1 = (unsigned char *)calloc (1, size);
    unsigned char *buffer2 = (unsigned char *)calloc (1, size);

    // Read whole 1 second
    int res1 = dec->read (fi, (char *)buffer1, (int)size);
    EXPECT_EQ(res1, size);

    // read first part
    dec->seek_sample (fi, 0);

    int res2 = dec->read (fi, (char *)buffer2, (int)size/2);
    EXPECT_EQ(res2, size/2);

    dec->seek_sample (fi, 44100/2);
    int res3 = dec->read (fi, (char *)(buffer2 + size/2), (int)size/2);
    EXPECT_EQ(res3, size/2);

#if 0
    FILE *fp1 = fopen ("/Users/waker/buffer1.raw", "w+b");
    FILE *fp2 = fopen ("/Users/waker/buffer2.raw", "w+b");
    fwrite (buffer1, size, 1, fp1);
    fwrite (buffer2, size, 1, fp2);
    fclose (fp1);
    fclose (fp2);
#endif

    ASSERT_EQ(fi->fmt.bps, 32);
    ASSERT_TRUE(fi->fmt.is_float);

    // not silence
    unsigned char *silence = (unsigned char *)calloc (1, size);
    EXPECT_GT(maxDifference (buffer1, silence, size/2), 0.1f);
    EXPECT_GT(maxDifference (buffer1+size/2, silence, size/2), 0.1f);
    free (silence);

    EXPECT_LE(maxDifference (buffer1, buffer2, size/2), tolerance);
    EXPECT_LE(maxDifference (buffer1+size/2, buffer2+size/2, size/2), tolerance);

    free (buffer1);
    free (buffer2);

    dec->free (fi);

    deadbeef->plt_unref ((ddb_playlist_t *)plt);

}

// mpg123 doesn't promise the same bits after a seek (#3107). It adds up the products for a sample in an order which depends
// on the position in a ring buffer, and that is another one when decoding starts at another frame. So the last bit can be
// rounded differently, by about 1e-7. The results are only identical when the starts are a multiple of 4 frames apart, or 2
// with the AVX code.
TEST_F(MP3DecoderTests, test_DecodeMP3As2PiecesMPG123_SameAs1Piece) {
    runMp3TwoPieceTestWithBackend(0, 1e-6f); // mpg123
}

// libmad calculates with integers
TEST_F(MP3DecoderTests, test_DecodeMP3As2PiecesLibMAD_SameAs1Piece) {
    runMp3TwoPieceTestWithBackend(1, 0); // libmad
}

TEST_F(MP3DecoderTests, test_FiniteVBRNetworkStream_DecodesFullAmountOfSamples) {
    char path[PATH_MAX];
    snprintf (path, sizeof (path), "%s/TestData/mp3parser/vbr_rhytm_30sec.mp3", dbplugindir);

    deadbeef->conf_set_int ("mp3.backend", 0);

    playlist_t *plt = plt_alloc ("testplt");

    DB_playItem_t *it = deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, NULL, path, NULL, NULL, NULL);

    DB_decoder_t *dec = (DB_decoder_t *)deadbeef->plug_get_for_id ("stdmpg");

    DB_fileinfo_t *fi = dec->open (1<<31); // indicate with a flag to decode in streaming mode (internal flag)
    dec->init (fi, it);

    size_t size = 1024751 * 4;
    char *buffer = (char *)malloc (size*2);

    int res = dec->read (fi, buffer, (int)size*2);

    free (buffer);

    dec->free (fi);

    deadbeef->plt_unref ((ddb_playlist_t *)plt);

    EXPECT_EQ(res/4, size/4);
}

TEST_F(MP3DecoderTests, test_InsertMP3_SetsBPSBeforePlayback) {
    char path[PATH_MAX];
    snprintf (path, sizeof (path), "%s/TestData/chirp-1sec.mp3", dbplugindir);

    playlist_t *plt = plt_alloc ("testplt");

    deadbeef->conf_set_int ("mp3.force16bit", 0);
    DB_playItem_t *it32 = deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, NULL, path, NULL, NULL, NULL);
    ASSERT_NE(it32, nullptr);
    const char *bps32 = deadbeef->pl_find_meta (it32, ":BPS");
    ASSERT_NE(bps32, nullptr);
    EXPECT_STREQ(bps32, "32");

    deadbeef->conf_set_int ("mp3.force16bit", 1);
    DB_playItem_t *it16 = deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, NULL, path, NULL, NULL, NULL);
    ASSERT_NE(it16, nullptr);
    const char *bps16 = deadbeef->pl_find_meta (it16, ":BPS");
    ASSERT_NE(bps16, nullptr);
    EXPECT_STREQ(bps16, "16");

    deadbeef->plt_unref ((ddb_playlist_t *)plt);
}
