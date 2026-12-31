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

// The extension "oga" is shared by the Vorbis, Opus and FLAC plugins: each of them takes the files with its own codec
// and leaves the other ones alone. The files are made by the tests: a few packets of silence.

// (the headers of the player define macros "min" and "max", so they come last)
#include <FLAC/stream_encoder.h>
#include <fstream>
#include <gtest/gtest.h>
#include <ogg/ogg.h>
#include <string>
#include <strings.h>
#include <unistd.h>
#include <vector>
#include "conf.h"
#include "playlist.h"
#include "plmeta.h"
#include "plugins.h"
#include <deadbeef/common.h>

extern "C" DB_plugin_t *
vorbis_load (DB_functions_t *api);
extern "C" DB_plugin_t *
opus_load (DB_functions_t *api);
extern "C" DB_plugin_t *
flac_load (DB_functions_t *api);

namespace {

std::string pages (ogg_stream_state *os) {
    std::string res;
    ogg_page page;
    while (ogg_stream_flush (os, &page)) {
        res.append ((const char *)page.header, page.header_len);
        res.append ((const char *)page.body, page.body_len);
    }
    return res;
}

void addPacket (ogg_stream_state *os, const std::string &data, int number, ogg_int64_t position, bool last) {
    ogg_packet packet = {};
    packet.packet = (unsigned char *)data.data ();
    packet.bytes = (long)data.size ();
    packet.b_o_s = number == 0;
    packet.e_o_s = last;
    packet.granulepos = position;
    packet.packetno = number;
    ogg_stream_packetin (os, &packet);
}

std::string packetData (oggpack_buffer *bits) {
    std::string res ((const char *)oggpack_get_buffer (bits), oggpack_bytes (bits));
    oggpack_writeclear (bits);
    return res;
}

void writeString (oggpack_buffer *bits, const std::string &s) {
    for (char c : s) {
        oggpack_write (bits, (unsigned char)c, 8);
    }
}

// The smallest headers of a mono Vorbis stream
std::string vorbisStream () {
    oggpack_buffer bits;
    oggpack_writeinit (&bits);
    writeString (&bits, "\x01vorbis");
    oggpack_write (&bits, 0, 32);
    oggpack_write (&bits, 1, 8);
    oggpack_write (&bits, 44100, 32);
    for (int i = 0; i < 3; i++) {
        oggpack_write (&bits, 0, 32);
    }
    oggpack_write (&bits, 8, 4);
    oggpack_write (&bits, 11, 4);
    oggpack_write (&bits, 1, 1);
    const std::string identification = packetData (&bits);

    oggpack_writeinit (&bits);
    writeString (&bits, "\x03vorbis");
    oggpack_write (&bits, 0, 32); // vendor
    oggpack_write (&bits, 0, 32); // comments
    oggpack_write (&bits, 1, 1);
    const std::string comments = packetData (&bits);

    // one codebook, floor, residue, mapping and mode
    const std::pair<unsigned long, int> setupFields[] = {
        {0, 8}, {0x564342, 24}, {1, 16}, {2, 24}, {0, 1}, {0, 1}, {0, 5}, {0, 5}, {0, 4},
        {0, 6}, {0, 16},
        {0, 6}, {1, 16}, {0, 5}, {0, 2}, {4, 4},
        {0, 6}, {0, 16}, {0, 24}, {0, 24}, {0, 24}, {0, 6}, {0, 8}, {0, 4},
        {0, 6}, {0, 16}, {0, 4}, {0, 24},
        {0, 6}, {0, 1}, {0, 32}, {0, 8}, {1, 1},
    };
    oggpack_writeinit (&bits);
    writeString (&bits, "\x05vorbis");
    for (auto &field : setupFields) {
        oggpack_write (&bits, field.first, field.second);
    }
    const std::string setup = packetData (&bits);

    ogg_stream_state os;
    ogg_stream_init (&os, 1);
    addPacket (&os, identification, 0, 0, false);
    std::string res = pages (&os);
    addPacket (&os, comments, 1, 0, false);
    addPacket (&os, setup, 2, 0, false);
    res += pages (&os);
    for (int i = 0; i < 4; i++) {
        addPacket (&os, std::string (1, '\0'), 3 + i, i * 128, i == 3);
    }
    res += pages (&os);
    ogg_stream_clear (&os);
    return res;
}

std::string opusStream () {
    const std::string head ("OpusHead\x01\x01\0\0\x80\xbb\0\0\0\0\0", 19);
    const std::string tags ("OpusTags\0\0\0\0\0\0\0\0", 16);
    ogg_stream_state os;
    ogg_stream_init (&os, 2);
    addPacket (&os, head, 0, 0, false);
    std::string res = pages (&os);
    addPacket (&os, tags, 1, 0, false);
    res += pages (&os);
    for (int i = 0; i < 4; i++) {
        addPacket (&os, "\xf8\xff\xfe", 2 + i, (i + 1) * 960, i == 3);
    }
    res += pages (&os);
    ogg_stream_clear (&os);
    return res;
}

FLAC__StreamEncoderWriteStatus writeEncoded (const FLAC__StreamEncoder *encoder, const FLAC__byte buffer[], size_t bytes, uint32_t samples, uint32_t frame, void *ctx) {
    ((std::string *)ctx)->append ((const char *)buffer, bytes);
    return FLAC__STREAM_ENCODER_WRITE_STATUS_OK;
}

std::string flacStream () {
    std::string res;
    FLAC__StreamEncoder *encoder = FLAC__stream_encoder_new ();
    FLAC__stream_encoder_set_channels (encoder, 1);
    FLAC__stream_encoder_set_bits_per_sample (encoder, 16);
    FLAC__stream_encoder_set_sample_rate (encoder, 44100);
    FLAC__stream_encoder_set_ogg_serial_number (encoder, 3);
    EXPECT_EQ(FLAC__stream_encoder_init_ogg_stream (encoder, nullptr, writeEncoded, nullptr, nullptr, nullptr, &res), FLAC__STREAM_ENCODER_INIT_STATUS_OK);
    std::vector<FLAC__int32> data (5000, 0);
    EXPECT_TRUE(FLAC__stream_encoder_process_interleaved (encoder, data.data (), (uint32_t)data.size ()));
    FLAC__stream_encoder_finish (encoder);
    FLAC__stream_encoder_delete (encoder);
    return res;
}

} // namespace

class OgaDecoderTests: public ::testing::Test {
protected:
    void SetUp() override {
        conf_init ();
        conf_enable_saving (0);
        plugins = {
            (DB_decoder_t *)vorbis_load (plug_get_api ()),
            (DB_decoder_t *)opus_load (plug_get_api ()),
            (DB_decoder_t *)flac_load (plug_get_api ()),
        };
        ASSERT_NE(mkdtemp (folder), nullptr);
        path = std::string (folder) + "/test.oga";
    }

    void TearDown() override {
        unlink (path.c_str ());
        rmdir (folder);
        conf_free ();
    }

    static bool listsOga (DB_decoder_t *plugin) {
        for (int i = 0; plugin->exts[i]; i++) {
            if (!strcasecmp (plugin->exts[i], "oga")) {
                return true;
            }
        }
        return false;
    }

    // Plays the start of the track
    static bool plays (DB_decoder_t *plugin, playItem_t *it) {
        DB_fileinfo_t *info = plugin->open (0);
        bool res = plugin->init (info, (DB_playItem_t *)it) == 0;
        if (res) {
            char buffer[512];
            res = plugin->read (info, buffer, sizeof (buffer)) > 0;
        }
        plugin->free (info);
        return res;
    }

    // Each plugin is asked on its own, so the order in which they are asked makes no difference
    void expectOnlyPlugin (int codec, const std::string &data) {
        std::ofstream (path, std::ios::binary) << data;
        for (int i = 0; i < 3; i++) {
            SCOPED_TRACE(plugins[i]->plugin.id);
            EXPECT_TRUE(listsOga (plugins[i]));

            playlist_t *plt = plt_alloc ("test");
            plugins[i]->insert ((ddb_playlist_t *)plt, nullptr, path.c_str ());
            playItem_t *it = plt_get_first (plt, PL_MAIN);
            EXPECT_EQ(it != nullptr, i == codec);
            if (it) {
                EXPECT_STREQ(pl_find_meta (it, ":DECODER"), plugins[i]->plugin.id);
                EXPECT_TRUE(plays (plugins[i], it));
                pl_item_unref (it);
            }
            plt_unref (plt);

            // a track without the codec of the plugin, as if it was given to it anyway
            if (i != codec) {
                playItem_t *other = pl_item_alloc_init (path.c_str (), plugins[i]->plugin.id);
                EXPECT_FALSE(plays (plugins[i], other));
                pl_item_unref (other);
            }
        }
    }

    char folder[64] = "/tmp/ddb_oga_test.XXXXXX";
    std::string path;
    std::vector<DB_decoder_t *> plugins;
};

TEST_F(OgaDecoderTests, test_ogaWithVorbis_belongsToTheVorbisPlugin) {
    expectOnlyPlugin (0, vorbisStream ());
}

TEST_F(OgaDecoderTests, test_ogaWithOpus_belongsToTheOpusPlugin) {
    expectOnlyPlugin (1, opusStream ());
}

TEST_F(OgaDecoderTests, test_ogaWithFlac_belongsToTheFlacPlugin) {
    expectOnlyPlugin (2, flacStream ());
}
