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

// The artwork plugin itself, which is compiled by artworkplugin.c.

// (the headers of the player define macros "min" and "max", so they come last)
#include <condition_variable>
#include <memory>
#include <mutex>
#include "SaveFiles.h"
#include "playlist.h"
#include "plmeta.h"
#include "vfs.h"
#include "../plugins/artwork/artwork.h"

extern "C" DB_plugin_t *
artwork_load (DB_functions_t *api);

namespace {

typedef void (*StopFunction) (void (*) (DB_plugin_t *));

/// A signal between threads, which stays on
class Event {
public:
    void set () {
        std::lock_guard<std::mutex> lock (_mutex);
        _isSet = true;
        _condition.notify_all ();
    }

    void wait () {
        std::unique_lock<std::mutex> lock (_mutex);
        _condition.wait (lock, [this] { return _isSet; });
    }

private:
    std::mutex _mutex;
    std::condition_variable _condition;
    bool _isSet = false;
};

/// A query for a cover, and its result
struct Request {
    explicit Request (playItem_t *track) {
        query._size = sizeof (query);
        query.track = (DB_playItem_t *)track;
        query.user_data = this;
    }

    ddb_cover_query_t query = {};
    Event done;
    int error = 1;
    std::string filename; // of the picture
    size_t size = 0; // of this file, 0 if it doesn't exist
};

std::string _cacheDir;
StopFunction _stopPlugin;
Event *_stopped;

const char *
_getSystemDir (int dir) {
    return _cacheDir.c_str ();
}

void
_registerForAsyncDeinit (DB_plugin_t *plugin, StopFunction stop) {
    _stopPlugin = stop;
}

} // namespace

class ArtworkPluginTests : public SaveFilesTests {
protected:
    void SetUp () override {
        SaveFilesTests::SetUp ();
        _cacheDir = path ("cache");
        _api = *deadbeef;
        _api.get_system_dir = _getSystemDir;
        _api.plug_register_for_async_deinit = _registerForAsyncDeinit;
        _plugin = (ddb_artwork_plugin_t *)artwork_load (&_api);
        ASSERT_EQ (_plugin->plugin.plugin.start (), 0);
    }

    void TearDown () override {
        Event stopped;
        _stopped = &stopped;
        _stopPlugin ([] (DB_plugin_t *) { _stopped->set (); });
        stopped.wait ();
        for (playItem_t *track : _tracks) {
            pl_item_unref (track);
        }
        SaveFilesTests::TearDown ();
    }

    /// An mp3 file with only a tag, and with a picture in it
    playItem_t *trackWithPicture (const std::string &name, size_t pictureSize = 1000) {
        std::string body = std::string ("\0image/jpeg\0\3\0", 14) + std::string (pictureSize, 'x');
        std::string data = std::string ("ID3\3\0\0", 6) + size (body.size () + 10, 7) + "APIC" + size (body.size (), 8)
            + std::string (2, '\0') + body;
        write (name, data);
        return track (name);
    }

    static std::string atom (const std::string &type, const std::string &data) {
        return size (data.size () + 8, 8) + type + data;
    }

    /// An m4a file with only these fields
    playItem_t *trackWithMp4Fields (const std::string &name, const std::string &fields) {
        std::string hdlr = atom ("hdlr", std::string (8, '\0') + "mdirappl" + std::string (9, '\0'));
        std::string meta = atom ("meta", std::string (4, '\0') + hdlr + atom ("ilst", fields));
        write (name, atom ("ftyp", "M4A " + std::string (4, '\0')) + atom ("moov", atom ("udta", meta)));
        return track (name);
    }

    playItem_t *track (const std::string &name) {
        playItem_t *track = pl_item_alloc_init (path (name).c_str (), "stdmpg");
        pl_add_meta (track, "artist", "Artist");
        pl_add_meta (track, "album", name.c_str ());
        pl_add_meta (track, "title", "Title");
        _tracks.push_back (track);
        return track;
    }

    void start (Request &request) {
        _plugin->cover_get (&request.query, [] (int error, ddb_cover_query_t *query, ddb_cover_info_t *cover) {
            Request *request = (Request *)query->user_data;
            request->error = error;
            if (cover != NULL) {
                request->filename = cover->image_filename ? cover->image_filename : "";
                struct stat st;
                request->size = stat (request->filename.c_str (), &st) ? 0 : st.st_size;
                _shared->cover_info_release (cover);
            }
            request->done.set ();
        });
    }

    void load (Request &request) {
        _shared = _plugin;
        start (request);
        request.done.wait ();
    }

    DB_functions_t _api;
    ddb_artwork_plugin_t *_plugin;
    static ddb_artwork_plugin_t *_shared;

private:
    static std::string size (size_t value, int bits) {
        std::string res;
        for (int i = 3; i >= 0; i--) {
            res += (char)((value >> (i * bits)) & ((1 << bits) - 1));
        }
        return res;
    }

    std::vector<playItem_t *> _tracks;
};

ddb_artwork_plugin_t *ArtworkPluginTests::_shared;

TEST_F (ArtworkPluginTests, test_coverGet_embeddedPicture_savedInCache) {
    Request request (trackWithPicture ("other/a.mp3"));
    load (request);
    EXPECT_EQ (request.error, 0);
    EXPECT_EQ (request.size, 1000);
    EXPECT_EQ (files ("cache/covers2").size (), 1);
}

// A picture field which mp4p can't parse is kept by it as raw bytes. As its structure they would be 1000 bytes of data at the
// address `pointer`.
TEST_F (ArtworkPluginTests, test_coverGet_damagedMp4Picture_isSkipped) {
    const std::string picture = atom ("covr", atom ("data", std::string ("\0\0\0\15\0\0\0\0", 8) + std::string (1000, 'x')));
    for (char pointer : { '\0', '\1' }) {
        const std::string damaged = atom ("covr", std::string ("\1\0\0\0" "\350\3\0\0", 8) + std::string (32, '\0')
            + std::string (8, pointer));
        const std::string number = std::to_string (pointer);

        Request both (trackWithMp4Fields ("other/both" + number + ".m4a", damaged + picture));
        load (both);
        EXPECT_EQ (both.error, 0);
        EXPECT_EQ (both.size, 1000);

        Request onlyDamaged (trackWithMp4Fields ("other/damaged" + number + ".m4a", damaged));
        load (onlyDamaged);
        EXPECT_NE (onlyDamaged.error, 0);
        EXPECT_EQ (onlyDamaged.filename, "");
    }
}

// The folder of the cache can't be created
TEST_F (ArtworkPluginTests, test_coverGet_cacheNotWritable_notFound) {
    write ("cache", "a file");
    Request request (trackWithPicture ("other/a.mp3"));
    load (request);
    EXPECT_NE (request.error, 0);
    EXPECT_EQ (request.filename, "");
}

// A small picture is still in a buffer when the file is closed: only this fails
TEST_F (ArtworkPluginTests, test_coverGet_diskFull_notFoundAndNothingInCache) {
    for (size_t pictureSize : { 1000, 100000 }) {
        Request request (trackWithPicture ("other/" + std::to_string (pictureSize) + ".mp3", pictureSize));
        onFullDisk ([&] {
            load (request);
            return 0;
        });
        EXPECT_NE (request.error, 0) << pictureSize;
        EXPECT_EQ (request.filename, "") << pictureSize;
        EXPECT_EQ (files ("cache/covers2"), Strings ()) << pictureSize;
    }
}

// The file in the folder of the track is shown when it can't be copied to the cache
TEST_F (ArtworkPluginTests, test_coverGet_diskFullWithLocalCover_foundAndNothingInCache) {
    write ("other/cover.jpg", std::string (1000, 'x'));
    Request request (track ("other/a.mp3"));
    onFullDisk ([&] {
        load (request);
        return 0;
    });
    EXPECT_EQ (request.error, 0);
    EXPECT_EQ (request.filename, path ("other/cover.jpg"));
    EXPECT_EQ (files ("cache/covers2"), Strings ());
}

static Event *_gate;
static Event *_isQueued;
static DB_playItem_t *_watchedTrack;
static int _watchedCount;

// A change of the settings cancels the queries which wait, and the covers are requested again. The plugin loads 5 at a time:
// these are held in fopen, so the 6th one waits.
TEST_F (ArtworkPluginTests, test_coverGet_againAfterCancelledQuery_found) {
    Event gate, isQueued;
    _gate = &gate;
    _isQueued = &isQueued;
    _watchedCount = 0;
    _api.fopen = [] (const char *name) {
        if (strstr (name, "held")) {
            _gate->wait ();
        }
        return vfs_fopen (name);
    };
    playItem_t *waitingTrack = trackWithPicture ("other/waiting.mp3");
    _watchedTrack = (DB_playItem_t *)waitingTrack;
    // the second time is the comparison with the other queries, after the check whether this one is cancelled
    _api.pl_find_meta = [] (DB_playItem_t *track, const char *key) {
        if (track == _watchedTrack && !strcmp (key, ":URI") && ++_watchedCount == 2) {
            _isQueued->set ();
        }
        return pl_find_meta ((playItem_t *)track, key);
    };

    _shared = _plugin;
    std::vector<std::unique_ptr<Request>> held;
    for (int i = 0; i < 5; i++) {
        held.emplace_back (new Request (trackWithPicture ("other/held" + std::to_string (i) + ".mp3")));
        start (*held.back ());
    }
    Request waiting (waitingTrack);
    start (waiting);
    isQueued.wait ();
    _plugin->reset ();
    gate.set ();
    waiting.done.wait ();
    for (auto &request : held) {
        request->done.wait ();
    }
    EXPECT_NE (waiting.error, 0);

    Request again (waitingTrack);
    load (again);
    EXPECT_EQ (again.error, 0);
    EXPECT_EQ (again.size, 1000);
}
