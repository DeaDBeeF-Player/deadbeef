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

#import <XCTest/XCTest.h>
#import "ReplayGainScannerController.h"
#include "playlist.h"
#include "rg_scanner.h"

extern DB_functions_t *deadbeef;

static int _backgroundJobs;

static void
_background_job_increment (void) {
    _backgroundJobs++;
}

static void
_background_job_decrement (void) {
    _backgroundJobs--;
}

static DB_plugin_t *
_no_plugin (const char *id) {
    return NULL;
}

/// The log of the player doesn't exist any more when other tests have run before
static void
_no_log (const char *fmt, ...) {
}

/// Tests what is left behind when the plugin which scans is missing.
@interface ReplayGainScannerControllerTests : XCTestCase

@property (nonatomic) playItem_t *track;

@end

@implementation ReplayGainScannerControllerTests {
    DB_functions_t *_savedApi;
    DB_functions_t _api;
}

- (void)setUp {
    _savedApi = deadbeef;
    _api = *deadbeef;
    _api.plug_get_for_id = _no_plugin;
    _api.background_job_increment = _background_job_increment;
    _api.background_job_decrement = _background_job_decrement;
    _api.log = _no_log;
    deadbeef = &_api;
    _backgroundJobs = 0;
    self.track = pl_item_alloc_init ("/nonexistent-deadbeef-test/a.fake", "stdmpg");
}

- (void)tearDown {
    [ReplayGainScannerController cleanup];
    pl_item_unref (self.track);
    deadbeef = _savedApi;
}

/// As the scanner gets them: an allocated array, with a reference to each track
- (ddb_playItem_t **)tracks {
    ddb_playItem_t **tracks = calloc (1, sizeof (ddb_playItem_t *));
    pl_item_ref (self.track);
    tracks[0] = (ddb_playItem_t *)self.track;
    return tracks;
}

- (void)test_scan_pluginIsMissing_releasesTracksAndLeavesNoBackgroundJob {
    int refc = self.track->_refc;
    XCTAssertNil([ReplayGainScannerController runScanner:DDB_RG_SCAN_MODE_TRACK forTracks:[self tracks] count:1]);
    XCTAssertEqual(_backgroundJobs, 0);
    XCTAssertEqual(self.track->_refc, refc);
}

- (void)test_remove_pluginIsMissing_releasesTracksAndLeavesNoBackgroundJob {
    int refc = self.track->_refc;
    XCTAssertNil([ReplayGainScannerController removeRgTagsFromTracks:[self tracks] count:1]);
    XCTAssertEqual(_backgroundJobs, 0);
    XCTAssertEqual(self.track->_refc, refc);
}

@end
