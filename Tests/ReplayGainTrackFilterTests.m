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
#import "ReplayGainTrackFilter.h"
#include "conf.h"
#include "playlist.h"
#include "plmeta.h"

/// Tests which of the selected tracks the ReplayGain commands work on.
@interface ReplayGainTrackFilterTests : XCTestCase

@property (nonatomic) playItem_t *scanned1;
@property (nonatomic) playItem_t *notScanned1;
@property (nonatomic) playItem_t *scanned2;
@property (nonatomic) playItem_t *notScanned2;

@end

@implementation ReplayGainTrackFilterTests

- (void)setUp {
    conf_init ();
    conf_enable_saving (0);
    conf_set_int ("replaygain.processing_flags", DDB_RG_PROCESSING_GAIN);
    self.scanned1 = [self trackWithGain:"-6.50 dB"];
    self.notScanned1 = [self trackWithGain:NULL];
    self.scanned2 = [self trackWithGain:"-3.20 dB"];
    self.notScanned2 = [self trackWithGain:NULL];
}

- (void)tearDown {
    pl_item_unref (self.scanned1);
    pl_item_unref (self.notScanned1);
    pl_item_unref (self.scanned2);
    pl_item_unref (self.notScanned2);
    conf_free ();
}

- (playItem_t *)trackWithGain:(const char *)gain {
    playItem_t *track = pl_item_alloc_init ("test.fake", "stdmpg");
    if (gain != NULL) {
        pl_replace_meta (track, ":REPLAYGAIN_TRACKGAIN", gain);
    }
    return track;
}

/// The tracks which pass the filter, from: scanned, not scanned, scanned, not scanned
- (NSArray<NSValue *> *)tracksWithFilter:(DdbReplayGainTrackFilter)filter startAt:(int)start count:(int)count {
    ddb_playItem_t *tracks[] = {
        (ddb_playItem_t *)self.scanned1,
        (ddb_playItem_t *)self.notScanned1,
        (ddb_playItem_t *)self.scanned2,
        (ddb_playItem_t *)self.notScanned2,
    };
    int resultCount = -1;
    ddb_playItem_t **result = DdbCopyTracksForReplayGain (tracks + start, count, filter, &resultCount);
    XCTAssertEqual (result == NULL, resultCount == 0);

    NSMutableArray<NSValue *> *values = [NSMutableArray new];
    for (int i = 0; i < resultCount; i++) {
        [values addObject:[NSValue valueWithPointer:result[i]]];
        pl_item_unref ((playItem_t *)result[i]);
    }
    free (result);
    return values;
}

- (NSArray<NSValue *> *)values:(playItem_t *)first :(playItem_t *)second {
    return @[[NSValue valueWithPointer:first], [NSValue valueWithPointer:second]];
}

- (void)test_withoutTrackGain_firstIsScanned_theOthersAreTaken {
    XCTAssertEqualObjects ([self tracksWithFilter:DdbReplayGainTrackFilterWithoutTrackGain startAt:0 count:4],
                           ([self values:self.notScanned1 :self.notScanned2]));
}

- (void)test_withGain_firstIsNotScanned_theOthersAreTaken {
    XCTAssertEqualObjects ([self tracksWithFilter:DdbReplayGainTrackFilterWithGain startAt:1 count:3],
                           (@[[NSValue valueWithPointer:self.scanned2]]));
}

- (void)test_withGain_oneInTheMiddleIsNotScanned_theOthersAreTaken {
    XCTAssertEqualObjects ([self tracksWithFilter:DdbReplayGainTrackFilterWithGain startAt:0 count:4],
                           ([self values:self.scanned1 :self.scanned2]));
}

- (void)test_all_everyTrackIsTaken {
    XCTAssertEqual ([self tracksWithFilter:DdbReplayGainTrackFilterAll startAt:0 count:4].count, 4);
}

- (void)test_noTrackPasses_resultIsNull {
    XCTAssertEqual ([self tracksWithFilter:DdbReplayGainTrackFilterWithGain startAt:1 count:1].count, 0);
}

#pragma mark - ReplayGain is off in the playback

- (void)test_withoutTrackGain_processingIsOff_scannedAreLeftOut {
    conf_set_int ("replaygain.processing_flags", 0);
    XCTAssertEqualObjects ([self tracksWithFilter:DdbReplayGainTrackFilterWithoutTrackGain startAt:0 count:4],
                           ([self values:self.notScanned1 :self.notScanned2]));
}

- (void)test_withGain_processingIsOff_scannedAreTaken {
    conf_set_int ("replaygain.processing_flags", 0);
    XCTAssertEqualObjects ([self tracksWithFilter:DdbReplayGainTrackFilterWithGain startAt:0 count:4],
                           ([self values:self.scanned1 :self.scanned2]));
}

#pragma mark - Only an album gain

- (void)test_onlyAlbumGain_hasGainButNoTrackGain {
    pl_replace_meta (self.notScanned1, ":REPLAYGAIN_ALBUMGAIN", "-5.00 dB");
    XCTAssertEqualObjects ([self tracksWithFilter:DdbReplayGainTrackFilterWithoutTrackGain startAt:0 count:4],
                           ([self values:self.notScanned1 :self.notScanned2]));
    XCTAssertEqualObjects ([self tracksWithFilter:DdbReplayGainTrackFilterWithGain startAt:1 count:1],
                           (@[[NSValue valueWithPointer:self.notScanned1]]));
}

@end
