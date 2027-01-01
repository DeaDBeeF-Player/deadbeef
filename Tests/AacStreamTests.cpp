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

// An AAC radio station sends from anywhere in its stream, also from the middle of a frame, where the audio data can look
// like the header of a frame. fakeaacdecoder.c has the decoder.

#include <gtest/gtest.h>
#include <string.h>
#include <string>
#include "playlist.h"
#include "plugins.h"
#include <deadbeef/common.h>

extern "C" DB_plugin_t *
aac_load (DB_functions_t *api);

extern "C" int
aac_sync (const uint8_t *buf, int *channels, int *sample_rate, int *bit_rate, int *samples);

extern DB_functions_t *deadbeef;

namespace {

struct FakeStream {
    DB_FILE file;
    std::string data;
    int64_t position;
};

FakeStream _stream;

int _is_streaming (void) {
    return 1;
}

void _close (DB_FILE *f) {
}

size_t _read (void *ptr, size_t size, size_t nmemb, DB_FILE *f) {
    const size_t left = _stream.data.size () - (size_t)_stream.position;
    const size_t bytes = size * nmemb < left ? size * nmemb : left;
    memcpy (ptr, _stream.data.data () + _stream.position, bytes);
    _stream.position += bytes;
    return bytes / size;
}

int _seek (DB_FILE *f, int64_t offset, int whence) {
    const int64_t position = whence == SEEK_CUR ? _stream.position + offset : offset;
    if (whence == SEEK_END || position < 0 || position > (int64_t)_stream.data.size ()) {
        return -1;
    }
    _stream.position = position;
    return 0;
}

int64_t _tell (DB_FILE *f) {
    return _stream.position;
}

void _rewind (DB_FILE *f) {
    _stream.position = 0;
}

int64_t _getlength (DB_FILE *f) {
    return -1;
}

DB_FILE *_open (const char *fname) {
    _stream.position = 0;
    return &_stream.file;
}

void _set_track (DB_FILE *f, DB_playItem_t *it) {
}

constexpr int FRAME_SIZE = 300;

// AAC LC, 48 kHz, stereo
std::string frame (const std::string &start = "") {
    const unsigned char header[] = {0xff, 0xf1, 0x4c, (unsigned char)(0x80 | (FRAME_SIZE >> 11)),
                                    (unsigned char)(FRAME_SIZE >> 3), (unsigned char)((FRAME_SIZE & 7) << 5 | 0x1f), 0xfc};
    std::string res ((const char *)header, sizeof (header));
    res += start;
    res.resize (FRAME_SIZE, 0x55);
    return res;
}

std::string frames (int count) {
    std::string res;
    for (int i = 0; i < count; i++) {
        res += frame ();
    }
    return res;
}

} // namespace

class AacStreamTests : public ::testing::Test {
protected:
    void SetUp () override {
        _vfs.is_streaming = _is_streaming;
        _vfs.close = _close;
        _vfs.read = _read;
        _vfs.seek = _seek;
        _vfs.tell = _tell;
        _vfs.rewind = _rewind;
        _vfs.getlength = _getlength;
        _stream.file.vfs = &_vfs;
        _deadbeef = deadbeef;
        _api = *deadbeef;
        _api.fopen = _open;
        _api.fset_track = _set_track;
        _decoder = (DB_decoder_t *)aac_load (&_api);
        _it = pl_item_alloc_init ("http://example.org/radio", "aac");
    }

    void TearDown () override {
        pl_item_unref (_it);
        aac_load (_deadbeef); // (the plugin and the tests share the variable deadbeef)
    }

    // The place in the stream from which the audio is decoded, or -1
    int64_t startOf (const std::string &data) {
        _stream.data = data;
        DB_fileinfo_t *info = _decoder->open (0);
        const int res = _decoder->init (info, DB_PLAYITEM (_it));
        const int64_t position = _stream.position;
        _decoder->free (info);
        return res < 0 ? -1 : position;
    }

    DB_vfs_t _vfs = {};
    DB_functions_t *_deadbeef;
    DB_functions_t _api;
    DB_decoder_t *_decoder;
    playItem_t *_it;
};

TEST_F (AacStreamTests, test_init_streamFromStartOfFrame_startsAtFrame) {
    const int64_t start = startOf (frames (40));
    EXPECT_GT (start, 0);
    EXPECT_EQ (start % FRAME_SIZE, 0);
}

TEST_F (AacStreamTests, test_init_streamFromMiddleOfFrame_startsAtFrame) {
    const int64_t start = startOf (frames (40).substr (100));
    EXPECT_GT (start, 0);
    EXPECT_EQ ((start + 100) % FRAME_SIZE, 0);
}

TEST_F (AacStreamTests, test_init_audioDataLooksLikeHeader_startsAtFrame) {
    // "96 kHz, mono, 5786 bytes", from a stream made by FFmpeg
    const std::string misleading ("\x21\x10\x05\xff\xf0\x02\x5a\xd3\x4e\x84", 10);
    const int64_t start = startOf (frame (misleading) + frames (40));
    EXPECT_GT (start, 0);
    EXPECT_EQ (start % FRAME_SIZE, 0);
}

TEST_F (AacStreamTests, test_init_noAac_fails) {
    EXPECT_EQ (startOf (std::string (20000, 0x55)), -1);
}

TEST (AacParserTests, test_sync_largeFrameAt96kHz_bitRateDoesNotOverflow) {
    constexpr int size = 5786;
    const uint8_t header[] = {0xff, 0xf1, 0x40, 0x40 | (size >> 11), (size >> 3) & 0xff, (size & 7) << 5 | 0x1f, 0xfc, 0};
    int channels, samplerate, bitrate, samples;
    EXPECT_EQ (aac_sync (header, &channels, &samplerate, &bitrate, &samples), size);
    EXPECT_EQ (samplerate, 96000);
    EXPECT_EQ (bitrate, 4339500); // 5786 * 8 * 96000 / 1024
}
