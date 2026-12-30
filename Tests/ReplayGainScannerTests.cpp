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

#include "playlist.h"
#include "plmeta.h"
#include "../plugins/rg_scanner/rg_scanner.h"
#include <gtest/gtest.h>
#include <string.h>

extern DB_functions_t *deadbeef;

extern "C" DB_plugin_t *
rg_scanner_load (DB_functions_t *api);

static int _writeResult;

static int
_write_metadata (DB_playItem_t *it) {
    return _writeResult;
}

static DB_decoder_t _decoder;
static DB_decoder_t *_decoders[] = { &_decoder, NULL };

static DB_decoder_t **
_get_decoder_list (void) {
    return _decoders;
}

static void
_log_detailed (DB_plugin_t *plugin, uint32_t layers, const char *fmt, ...) {
}

// Tests what the tracks of the playlist have after the scanner has written the tags of their files, or has failed to
class ReplayGainScannerTests : public ::testing::Test {
protected:
    void SetUp () override {
        _decoder.plugin.id = "fakerg";
        _decoder.write_metadata = _write_metadata;
        _writeResult = 0;

        _api = *deadbeef;
        _api.plug_get_decoder_list = _get_decoder_list;
        _api.log_detailed = _log_detailed;
        _rg = (ddb_rg_scanner_t *)rg_scanner_load (&_api);

        _it = pl_item_alloc_init ("/nonexistent-deadbeef-test/a.fake", "fakerg");
    }

    void TearDown () override {
        pl_item_unref (_it);
    }

    void setFileValues () {
        pl_replace_meta (_it, ":REPLAYGAIN_TRACKGAIN", "-1.00 dB");
        pl_replace_meta (_it, ":REPLAYGAIN_TRACKPEAK", "0.100000");
        pl_replace_meta (_it, ":REPLAYGAIN_ALBUMGAIN", "-2.00 dB");
        pl_replace_meta (_it, ":REPLAYGAIN_ALBUMPEAK", "0.200000");
    }

    int apply () {
        uint32_t flags = (1 << DDB_REPLAYGAIN_TRACKGAIN) | (1 << DDB_REPLAYGAIN_TRACKPEAK)
            | (1 << DDB_REPLAYGAIN_ALBUMGAIN) | (1 << DDB_REPLAYGAIN_ALBUMPEAK);
        return _rg->apply ((DB_playItem_t *)_it, flags, -3, 0.3f, -4, 0.4f);
    }

    const char *value (const char *key) {
        const char *v = pl_find_meta_raw (_it, key);
        return v ? v : "none";
    }

    void expectFileValues () {
        EXPECT_STREQ (value (":REPLAYGAIN_TRACKGAIN"), "-1.00 dB");
        EXPECT_STREQ (value (":REPLAYGAIN_TRACKPEAK"), "0.100000");
        EXPECT_STREQ (value (":REPLAYGAIN_ALBUMGAIN"), "-2.00 dB");
        EXPECT_STREQ (value (":REPLAYGAIN_ALBUMPEAK"), "0.200000");
    }

    DB_functions_t _api;
    ddb_rg_scanner_t *_rg;
    playItem_t *_it;
};

TEST_F (ReplayGainScannerTests, apply_tagsAreWritten_trackHasTheNewValues) {
    setFileValues ();
    EXPECT_EQ (apply (), 0);
    EXPECT_STREQ (value (":REPLAYGAIN_TRACKGAIN"), "-3.00 dB");
    EXPECT_STREQ (value (":REPLAYGAIN_ALBUMGAIN"), "-4.00 dB");
}

TEST_F (ReplayGainScannerTests, apply_writingFails_trackKeepsTheValuesOfTheFile) {
    setFileValues ();
    _writeResult = -1;
    EXPECT_NE (apply (), 0);
    expectFileValues ();
}

TEST_F (ReplayGainScannerTests, apply_writingFailsForFileWithoutValues_trackGetsNone) {
    _writeResult = -1;
    EXPECT_NE (apply (), 0);
    EXPECT_STREQ (value (":REPLAYGAIN_TRACKGAIN"), "none");
    EXPECT_STREQ (value (":REPLAYGAIN_TRACKPEAK"), "none");
    EXPECT_STREQ (value (":REPLAYGAIN_ALBUMGAIN"), "none");
    EXPECT_STREQ (value (":REPLAYGAIN_ALBUMPEAK"), "none");
}

TEST_F (ReplayGainScannerTests, remove_writingFails_trackKeepsTheValuesOfTheFile) {
    setFileValues ();
    _writeResult = -1;
    EXPECT_NE (_rg->remove ((DB_playItem_t *)_it), 0);
    expectFileValues ();
}

// The values of a track of a CUE sheet are only in the playlist, so nothing has failed
TEST_F (ReplayGainScannerTests, apply_subtrack_valuesStayInThePlaylist) {
    pl_set_item_flags (_it, pl_get_item_flags (_it) | DDB_IS_SUBTRACK);
    _writeResult = -1;
    EXPECT_EQ (apply (), 0);
    EXPECT_STREQ (value (":REPLAYGAIN_TRACKGAIN"), "-3.00 dB");
}
