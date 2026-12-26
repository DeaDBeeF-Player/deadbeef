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
#import "TrackPropertiesListViewController.h"
#import "TrackPropertiesWindowController.h"

extern DB_functions_t *deadbeef;

@interface TrackPropertiesWindowController (Tests)

@property (nonatomic) TrackPropertiesListViewController *metadataListViewController;

- (void)setMetadataForSelectedTracks:(TrackPropertiesListItem *)dict;

@end

/// The window with tracks of a playlist, which have no files
@interface TrackPropertiesWindowTests : XCTestCase

@property (nonatomic) TrackPropertiesWindowController *controller;

@end

@implementation TrackPropertiesWindowTests

- (void)setUp {
    [NSApplication sharedApplication];
    self.controller = [TrackPropertiesWindowController new];
}

- (void)tearDown {
    [self.controller.window orderOut:nil];
    [self.controller setPlaylist:NULL context:DDB_ACTION_CTX_PLAYLIST];
    self.controller = nil;
}

/// Shows new tracks with these titles in the window
- (void)showTracksWithTitles:(NSArray<NSString *> *)titles {
    ddb_playlist_t *plt = deadbeef->plt_alloc ("test");
    ddb_playItem_t *after = NULL;
    for (NSString *title in titles) {
        ddb_playItem_t *track = deadbeef->pl_item_alloc_init ([NSString stringWithFormat:@"/nonexistent/%@.fake", title].UTF8String, "tagtest");
        deadbeef->pl_add_meta (track, "title", title.UTF8String);
        deadbeef->plt_insert_item (plt, after, track);
        deadbeef->pl_item_unref (track); // the playlist has a reference
        after = track;
    }
    [self.controller setPlaylist:plt context:DDB_ACTION_CTX_PLAYLIST];
    deadbeef->plt_unref (plt); // the window has a reference
}

- (NSArray<NSString *> *)valuesOfTrack:(int)index key:(const char *)key {
    NSMutableArray *values = [NSMutableArray new];
    deadbeef->pl_lock ();
    DB_metaInfo_t *meta = deadbeef->pl_meta_for_key (self.controller.metadataListViewController.tracks[index], key);
    if (meta != NULL) {
        for (const char *p = meta->value; p < meta->value + meta->valuesize; p += strlen (p) + 1) {
            [values addObject:@(p)];
        }
    }
    deadbeef->pl_unlock ();
    return values;
}

- (NSArray<NSString *> *)storedValuesForText:(NSString *)text {
    [self showTracksWithTitles:@[@"Title"]];
    TrackPropertiesListItem *item = [TrackPropertiesListItem new];
    item.key = @"artist";
    item.values = [@[text] mutableCopy];
    [self.controller setMetadataForSelectedTracks:item];
    return [self valuesOfTrack:0 key:"artist"];
}

#pragma mark - Splitting at ";"

- (void)test_storeValues_oneCharacterAfterSpace_isKept {
    XCTAssertEqualObjects ([self storedValuesForText:@"A; B; C"], (@[@"A", @"B", @"C"]));
}

- (void)test_storeValues_oneCharacterAfterSeveralSpaces_isKept {
    XCTAssertEqualObjects ([self storedValuesForText:@"  1;   2"], (@[@"1", @"2"]));
}

- (void)test_storeValues_onlySpaces_areLeftOut {
    XCTAssertEqualObjects ([self storedValuesForText:@"First; ;  ;Second"], (@[@"First", @"Second"]));
}

@end
