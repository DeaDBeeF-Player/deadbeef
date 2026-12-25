/*
    SID plugin for DeaDBeeF Player
    Copyright (C) 2009-2014 Oleksiy Yakovenko <waker@users.sourceforge.net>

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 2 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif
#include "sidplayfp/sidplayfp.h"
#include "sidplayfp/SidInfo.h"
#include "sidplayfp/SidTune.h"
#include "sidplayfp/SidTuneInfo.h"
#include "builders/residfp-builder/residfp.h"
#include "builders/sidlite-builder/sidlite.h"
//#include "md5.h"
// #include "sidplay/sidendian.h"

#include <deadbeef/deadbeef.h>
#include <deadbeef/strdupa.h>
#include "csid.h"
#include "sldb.h"

extern DB_decoder_t sid_plugin;

//#define trace(...) { fprintf(stderr, __VA_ARGS__); }
#define trace(fmt,...)

DB_functions_t *deadbeef;

#define min(x,y) ((x)<(y)?(x):(y))
#define max(x,y) ((x)>(y)?(x):(y))

typedef struct {
    DB_fileinfo_t info;
    sidplayfp *sidplay;
    sidbuilder *builder; // ReSIDfpBuilder or SIDLiteBuilder, according to sid.engine
    SidTune *tune;
    float duration; // of the current song
    int chip_voices;
    int rawsignal;
    short *mixbuf; // output of sidplayfp::mix, which wasn't returned by csid_read yet
    int mixbuf_size; // capacity, in samples (shorts)
    int mixbuf_pos; // read position, in bytes
    int mixbuf_avail; // number of valid bytes
} sid_info_t;

// Number of CPU cycles to emulate per sidplayfp::play call: ~5 ms at ~1 MHz.
// Must stay well below 20 ms, since the SID emulations allocate 20 ms sample buffers.
#define CSID_CHUNK_CYCLES 5000

static sldb_t *sldb;
static int sldb_loaded;
static int sldb_disable;
static int sldb_legacy;

static int conf_hvsc_enable = 0;

static void
sldb_load()
{
    if (sldb_disable) {
        return;
    }
    trace ("sldb_load\n");
    if (sldb_loaded || !conf_hvsc_enable) {
        sldb_disable = 1;
        return;
    }
    char conf_hvsc_path[1000];
    deadbeef->conf_get_str ("hvsc_path", "", conf_hvsc_path, sizeof (conf_hvsc_path));
    if (!conf_hvsc_path[0]) {
        sldb_disable = 1;
        return;
    }
    sldb_loaded = 1;

    size_t pathlen = strlen (conf_hvsc_path);
    sldb_legacy = pathlen >= 4 && !strcmp (conf_hvsc_path + pathlen - 4, ".txt");

    sldb = sldb_load_path (conf_hvsc_path);
    sldb_disable = 1;
    if (!sldb) {
        trace ("sid: failed to load song length database %s\n", conf_hvsc_path);
        return;
    }
    trace ("HVSC sldb loaded %d songs, %d subsongs total\n", (int)sldb->count, (int)sldb->lengths_count);
}

DB_fileinfo_t *
csid_open (uint32_t hints) {
    sid_info_t *info = (sid_info_t *)calloc (1, sizeof (sid_info_t));
    info->rawsignal = hints & DDB_DECODER_HINT_RAW_SIGNAL;
    info->chip_voices = 0xff;
    return &info->info;
}

// Apply the chip.voices mask (set from the chiptune voices UI) to the voices of all SID chips.
// Muting is not applied when the raw signal is requested.
// With force=0, does nothing if the mask didn't change since the last call.
// Must be called with force=1 after sidplayfp::load, which re-creates the emulated chips.
static void
csid_mute_voices (sid_info_t *info, int force) {
    if (info->rawsignal) {
        return;
    }
    int chip_voices = deadbeef->conf_get_int ("chip.voices", 0xff);
    if (!force && chip_voices == info->chip_voices) {
        return;
    }
    info->chip_voices = chip_voices;

    const unsigned int nsids = info->sidplay->installedSIDs ();
    for (unsigned int k = 0; k < nsids; k++) {
        for (unsigned int i = 0; i < 3; i++) {
            // NOTE: contrary to its documentation, sidplayfp::mute mutes the voice when the last argument is true
            // (still the case in libsidplayfp 3.1.2: it sets sidemu::isMuted[voice] to the argument)
            info->sidplay->mute (k, i, (chip_voices & (1 << i)) == 0);
        }
    }
}

// Load the tune into the player, and set up the per-chip state, which the load resets:
// the mixer, the filters, and the voice mutes.
static int
csid_load_tune (sid_info_t *info) {
    if (!info->sidplay->load (info->tune)) {
        deadbeef->log_detailed (&sid_plugin.plugin, 0, "sid: failed to load tune: %s\n", info->sidplay->error ());
        return -1;
    }
    info->sidplay->initMixer (info->info.fmt.channels == 2);
    const unsigned int nsids = info->sidplay->installedSIDs ();
    for (unsigned int k = 0; k < nsids; k++) {
        info->sidplay->filter (k, true);
    }
    csid_mute_voices (info, 1);
    info->mixbuf_pos = 0;
    info->mixbuf_avail = 0;
    return 0;
}

int
csid_init (DB_fileinfo_t *_info, DB_playItem_t *it) {
    sid_info_t *info = (sid_info_t *)_info;

    // libsidplay crashes if file doesn't exist
    // so i have to check it here
    deadbeef->pl_lock ();
    const char *uri = strdupa (deadbeef->pl_find_meta (it, ":URI"));
    deadbeef->pl_unlock ();
    DB_FILE *fp = deadbeef->fopen (uri);
    if (!fp ){
        return -1;
    }
    deadbeef->fclose (fp);

    int samplerate = deadbeef->conf_get_int ("sid.samplerate", 44100);

    info->sidplay = new sidplayfp;
    // 0: reSIDfp (accurate, slower), 1: SIDLite (faster, less accurate)
    int is_sidlite = deadbeef->conf_get_int ("sid.engine", 0) == 1;
    if (is_sidlite && (samplerate < 8000 || samplerate > 48000)) {
        // SIDLite only supports 8000-48000 Hz, and doesn't report the error
        deadbeef->log_detailed (&sid_plugin.plugin, 0, "sid: SIDLite doesn't support samplerate %d, using reSIDfp\n", samplerate);
        is_sidlite = 0;
    }
    if (is_sidlite) {
        info->builder = new SIDLiteBuilder ("SIDLite");
    }
    else {
        info->builder = new ReSIDfpBuilder ("reSIDfp");
    }

    int bps = deadbeef->conf_get_int ("sid.bps", 16);
    if (bps != 16 && bps != 8) {
        bps = 16;
    }

    info->duration = deadbeef->pl_get_item_duration (it);
    deadbeef->pl_lock ();
    info->tune = new SidTune (deadbeef->pl_find_meta (it, ":URI"));
    deadbeef->pl_unlock ();

    info->tune->selectSong (deadbeef->pl_find_meta_int (it, ":TRACKNUM", 0)+1);
    SidConfig conf = info->sidplay->config();
    conf.frequency = samplerate;
    conf.samplingMethod = SidConfig::INTERPOLATE;

    // 0 = Auto (use whatever the tune itself specifies, PAL if unknown), 1 = force PAL, 2 = force NTSC
    int clockmode = deadbeef->conf_get_int ("sid.clock", 0);
    switch (clockmode) {
    case 1:
        conf.defaultC64Model = SidConfig::PAL;
        conf.forceC64Model = true;
        break;
    case 2:
        conf.defaultC64Model = SidConfig::NTSC;
        conf.forceC64Model = true;
        break;
    default:
        conf.defaultC64Model = SidConfig::PAL;
        conf.forceC64Model = false;
        break;
    }

    conf.sidEmulation = info->builder;
    if (!info->sidplay->config (conf)) {
        deadbeef->log_detailed (&sid_plugin.plugin, 0, "sid: failed to configure the player: %s\n", info->sidplay->error ());
        return -1;
    }

    _info->plugin = &sid_plugin;
    _info->fmt.channels = deadbeef->conf_get_int ("sid.mono", 0) ? 1 : 2;
    _info->fmt.bps = bps;
    _info->fmt.samplerate = conf.frequency;
    _info->fmt.channelmask = _info->fmt.channels == 1 ? DDB_SPEAKER_FRONT_LEFT : (DDB_SPEAKER_FRONT_LEFT | DDB_SPEAKER_FRONT_RIGHT);
    _info->readpos = 0;

    if (csid_load_tune (info) < 0) {
        return -1;
    }

    // getBufSize is documented to return bytes, but actually returns samples*channels: use it as a count of shorts,
    // which is the larger of the two, plus some slack for rounding.
    int bufsize = info->sidplay->getBufSize (CSID_CHUNK_CYCLES);
    if (bufsize <= 0) {
        return -1;
    }
    info->mixbuf_size = bufsize + 4 * _info->fmt.channels;
    info->mixbuf = (short *)malloc (info->mixbuf_size * sizeof (short));

    return 0;
}

void
csid_free (DB_fileinfo_t *_info) {
    sid_info_t *info = (sid_info_t *)_info;
    if (info) {
        delete info->sidplay;
        delete info->builder;
        delete info->tune;
        free (info->mixbuf);
        free (info);
    }
}

int
csid_read (DB_fileinfo_t *_info, char *bytes, int size) {
    sid_info_t *info = (sid_info_t *)_info;
    if (_info->readpos > info->duration) {
        return 0;
    }

    csid_mute_voices (info, 0);

    // sidplayfp::play produces a variable number of samples per call, so the mixed output which doesn't fit
    // into the requested size is kept in mixbuf for the next call.
    int produced = 0;
    while (produced < size) {
        if (info->mixbuf_pos >= info->mixbuf_avail) {
            int samples = info->sidplay->play (CSID_CHUNK_CYCLES);
            if (samples < 0) {
                deadbeef->log_detailed (&sid_plugin.plugin, 0, "sid: playback error: %s\n", info->sidplay->error ());
                break;
            }
            // play() resets the chip buffers, so whatever doesn't fit into mixbuf would be dropped (not expected)
            int maxsamples = info->mixbuf_size / _info->fmt.channels;
            if (samples > maxsamples) {
                trace ("sid: mix buffer overflow (%d > %d)\n", samples, maxsamples);
                samples = maxsamples;
            }
            unsigned int mixed = info->sidplay->mix (info->mixbuf, (unsigned int)samples);
            if (mixed == 0) {
                break;
            }
            info->mixbuf_pos = 0;
            info->mixbuf_avail = (int)(mixed * sizeof (short));
        }
        int n = min (size - produced, info->mixbuf_avail - info->mixbuf_pos);
        memcpy (bytes + produced, (char *)info->mixbuf + info->mixbuf_pos, n);
        info->mixbuf_pos += n;
        produced += n;
    }

    int samplesize = (_info->fmt.bps>>3) * _info->fmt.channels;

    _info->readpos += produced / samplesize / (float)_info->fmt.samplerate;

    return produced;
}

int
csid_seek (DB_fileinfo_t *_info, float time) {
    sid_info_t *info = (sid_info_t *)_info;
    if (time < _info->readpos) {
        // reinit
        if (csid_load_tune (info) < 0) {
            return -1;
        }
    }

    // The emulation runs ahead of readpos by the contents of mixbuf, which is dropped.
    info->mixbuf_pos = 0;
    info->mixbuf_avail = 0;

    // Run the emulation without mixing: play() resets the chip buffers on every call, so mix() can be skipped.
    const unsigned int nsids = info->sidplay->installedSIDs ();
    for (unsigned int k = 0; k < nsids; k++) {
        info->sidplay->filter (k, false);
    }
    // Keep clocking the CPU(s), but skip the synthesizer (no-op with SIDLite)
    info->sidplay->setIsMuted (true);
    const uint_least32_t target_ms = (uint_least32_t)(time * 1000);
    int res = 0;
    while (info->sidplay->timeMs () < target_ms) {
        if (info->sidplay->play (CSID_CHUNK_CYCLES) < 0) {
            trace ("sid seek failure\n");
            res = -1;
            break;
        }
    }
    info->sidplay->setIsMuted (false);
    for (unsigned int k = 0; k < nsids; k++) {
        info->sidplay->filter (k, true);
    }
    if (res == 0) {
        _info->readpos = time;
    }

    return res;
}

static const char *
convstr (const char* str, int sz, char *out, int out_sz) {
    const char *cs = deadbeef->junk_detect_charset (str);
    if (!cs) {
        return str;
    }
    else {
        if (deadbeef->junk_iconv (str, sz, out, out_sz, cs, "utf-8") >= 0) {
            return out;
        }
    }
    return NULL;
}

static void
find_hvsc_path_from_fname (const char *fname) {
    if (conf_hvsc_enable && !sldb_loaded && !sldb_disable) {
        char conf_hvsc_path[1000];
        deadbeef->conf_get_str ("hvsc_path", "", conf_hvsc_path, sizeof (conf_hvsc_path));
        if (!conf_hvsc_path[0]) {
            strcpy (conf_hvsc_path, fname);
            char *p;
            while ((p = strrchr (conf_hvsc_path, '/'))) {
                struct stat st;
                strcpy (p, "/DOCUMENTS/Songlengths.md5");
                int err = stat (conf_hvsc_path, &st);
                if (!err && (st.st_mode & S_IFREG)) {
                    deadbeef->conf_set_str ("hvsc_path", conf_hvsc_path);
                    deadbeef->conf_save ();
                    break;
                }
                strcpy (p, "/DOCUMENTS/Songlengths.txt");
                err = stat (conf_hvsc_path, &st);
                if (!err && (st.st_mode & S_IFREG)) {
                    deadbeef->conf_set_str ("hvsc_path", conf_hvsc_path);
                    deadbeef->conf_save ();
                    break;
                }
                *p = 0;
            }
        }
    }
}

extern "C" DB_playItem_t *
csid_insert (ddb_playlist_t *plt, DB_playItem_t *after, const char *fname) {
    trace ("inserting %s\n", fname);

    find_hvsc_path_from_fname (fname);

    sldb_load ();
    SidTune *tune;
    trace ("new SidTune\n");
    tune = new SidTune (fname);
    int tunes = tune->getInfo ()->songs();
    trace ("subtunes: %d\n", tunes);

    int song = -1;
    if (sldb_loaded) {
        // libsidplayfp returns the md5 as a hex string, while the SLDB stores binary digests.
        // createMD5 is the legacy (Songlengths.txt) fingerprint, createMD5New is for Songlengths.md5.
        // Both return NULL for tune formats which don't support fingerprinting (e.g. PRG, MUS).
        char md5_hex[SidTune::MD5_LENGTH + 1];
        const char *res = sldb_legacy ? tune->createMD5 (md5_hex) : tune->createMD5New (md5_hex);
        uint8_t sig[16];
        if (res && !sldb_hex_to_digest (res, sig)) {
            song = sldb_find (sldb, sig);
        }
    }

    trace ("inserting tunes...\n");
    for (int s = 0; s < tunes; s++) {
        trace ("select %d...\n", s);
        if (tune->selectSong (s+1)) {
            DB_playItem_t *it = deadbeef->pl_item_alloc_init (fname, sid_plugin.plugin.id);
            deadbeef->pl_set_meta_int (it, ":TRACKNUM", s);
            const SidTuneInfo *sidinfo = tune->getInfo ();
            int i = sidinfo->numberOfInfoStrings();
            int title_added = 0;
            trace ("set %d metainfo...\n", s);
            char temp[2048];
            if (i >= 1 && sidinfo->infoString(0) && sidinfo->infoString(0)[0]) {
                const char *meta;
                if (sidinfo->songs() > 1) {
                    meta = "album";
                }
                else {
                    meta = "title";
                    title_added = 1;
                }
                deadbeef->pl_add_meta (it, meta, convstr (sidinfo->infoString(0), (int)strlen (sidinfo->infoString(0)), temp, sizeof (temp)));
            }
            if (i >= 2 && sidinfo->infoString(1) && sidinfo->infoString(1)[0]) {
                deadbeef->pl_add_meta (it, "artist", convstr (sidinfo->infoString(1), (int)strlen (sidinfo->infoString(1)), temp, sizeof (temp)));
            }
            if (i >= 3 && sidinfo->infoString(2) && sidinfo->infoString(2)[0]) {
                deadbeef->pl_add_meta (it, "copyright", convstr (sidinfo->infoString(2), (int)strlen (sidinfo->infoString(2)), temp, sizeof (temp)));
            }

            for (int j = 3; j < i; j++)
            {
                if (sidinfo->infoString(j) && sidinfo->infoString(j)[0]) {
                    deadbeef->pl_add_meta (it, "info", convstr (sidinfo->infoString(j), (int)strlen (sidinfo->infoString(j)), temp, sizeof (temp)));
                }
            }
            char trk[10];
            snprintf (trk, 10, "%d", s+1);
            deadbeef->pl_add_meta (it, "track", trk);
            if (!title_added) {
                deadbeef->pl_add_meta (it, "title", NULL);
            }

            float length = deadbeef->conf_get_float ("sid.defaultlength", 180);
            int32_t length_ms = sldb_get_length_ms (sldb, song, s);
            if (length_ms != SLDB_LENGTH_UNKNOWN) {
                length = length_ms / 1000.0f;
            }
            deadbeef->plt_set_item_duration (plt, it, length);
            deadbeef->pl_add_meta (it, ":FILETYPE", "SID");
            if (tunes > 1) {
                deadbeef->pl_set_item_flags (it, deadbeef->pl_get_item_flags (it) | DDB_IS_SUBTRACK);
            }

            after = deadbeef->plt_insert_item (plt, after, it);
            deadbeef->pl_item_unref (it);
        }
    }
    trace ("delete sidtune\n");
    delete tune;
    return after;
}

static void
csid_sldb_free (void) {
    sldb_free (sldb);
    sldb = NULL;
    sldb_loaded = 0;
    sldb_legacy = 0;
}

static int
sid_configchanged (void) {
    conf_hvsc_enable = deadbeef->conf_get_int ("hvsc_enable", 0);
    int disable = !conf_hvsc_enable;
    if (disable != sldb_disable) {
        sldb_disable = disable;
    }

    // pick up new sldb filename in case it was changed
    csid_sldb_free ();

    return 0;
}

int
sid_message (uint32_t id, uintptr_t ctx, uint32_t p1, uint32_t p2) {
    switch (id) {
    case DB_EV_CONFIGCHANGED:
        sid_configchanged ();
        break;
    }
    return 0;
}

int
csid_start (void) {
    sid_configchanged ();
    return 0;
}

int
csid_stop (void) {
    csid_sldb_free ();
    return 0;
}

extern "C" DB_plugin_t *
sid_load (DB_functions_t *api) {
    deadbeef = api;
    return DB_PLUGIN (&sid_plugin);
}

