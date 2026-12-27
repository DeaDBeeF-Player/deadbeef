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
#import "TrackPropertiesListItem.h"

extern DB_functions_t *deadbeef;

/// The values of a field of two tracks, without the window
@interface TrackPropertiesListItemTests : XCTestCase
@end

@implementation TrackPropertiesListItemTests {
    DB_playItem_t *_tracks[2];
}

- (void)setUp {
    for (int i = 0; i < 2; i++) {
        _tracks[i] = deadbeef->pl_item_alloc ();
    }
}

- (void)tearDown {
    for (int i = 0; i < 2; i++) {
        deadbeef->pl_item_unref (_tracks[i]);
    }
}

- (void)addValues:(NSArray<NSString *> *)values forKey:(NSString *)key toTrack:(int)index {
    // Added at once, because pl_append_meta leaves out equal values
    NSMutableData *data = [NSMutableData new];
    for (NSString *value in values) {
        [data appendBytes:value.UTF8String length:strlen (value.UTF8String) + 1];
    }
    deadbeef->pl_delete_meta (_tracks[index], key.UTF8String);
    deadbeef->pl_append_meta_full (_tracks[index], key.UTF8String, data.bytes, (int)data.length);
}

- (NSArray<NSString *> *)valuesForKey:(NSString *)key ofTrack:(int)index {
    NSMutableArray<NSString *> *values = [NSMutableArray new];
    DB_metaInfo_t *meta = deadbeef->pl_meta_for_key (_tracks[index], key.UTF8String);
    if (meta != NULL) {
        for (const char *p = meta->value; p < meta->value + meta->valuesize; p += strlen (p) + 1) {
            [values addObject:@(p)];
        }
    }
    return values;
}

- (TrackPropertiesListItem *)itemForKey:(NSString *)key {
    TrackPropertiesListItem *item = [TrackPropertiesListItem new];
    item.key = key;
    [item loadFromTracks:_tracks count:2];
    return item;
}

/// The values after the first track had them, and the second one was edited
- (NSArray<NSString *> *)valuesAfterEditOfOtherTrack:(NSArray<NSString *> *)values forKey:(NSString *)key {
    [self addValues:values forKey:key toTrack:0];
    TrackPropertiesListItem *item = [self itemForKey:key];
    item.values[1] = @"Edited";
    [item storeInTracks:_tracks];
    XCTAssertEqualObjects ([self valuesForKey:key ofTrack:1], @[@"Edited"]);
    return [self valuesForKey:key ofTrack:0];
}

/// The values of a track after this text was entered for it
- (NSArray<NSString *> *)valuesAfterEntering:(NSString *)text forKey:(NSString *)key {
    [self addValues:@[@"Old"] forKey:key toTrack:0];
    TrackPropertiesListItem *item = [self itemForKey:key];
    item.values[0] = text;
    [item storeInTracks:_tracks];
    return [self valuesForKey:key ofTrack:0];
}

#pragma mark - Values which were not edited

- (void)test_notEdited_semicolonInValue_isNotSplit {
    XCTAssertEqualObjects ([self valuesAfterEditOfOtherTrack:@[@"Rock; Pop"] forKey:@"genre"], @[@"Rock; Pop"]);
}

- (void)test_notEdited_spacesAtStart_areKept {
    XCTAssertEqualObjects ([self valuesAfterEditOfOtherTrack:@[@"  Title"] forKey:@"title"], @[@"  Title"]);
    XCTAssertEqualObjects ([self valuesAfterEditOfOtherTrack:@[@"  Line"] forKey:@"lyrics"], @[@"  Line"]);
}

- (void)test_notEdited_equalValues_areKept {
    NSArray *values = @[@"A", @"A", @"B"];
    XCTAssertEqualObjects ([self valuesAfterEditOfOtherTrack:values forKey:@"artist"], values);
}

- (void)test_notEdited_severalComments_areNotJoined {
    NSArray *values = @[@"One", @"Two"];
    XCTAssertEqualObjects ([self valuesAfterEditOfOtherTrack:values forKey:@"comment"], values);
}

- (void)test_notEdited_valueOfSpaces_isKept {
    XCTAssertEqualObjects ([self valuesAfterEditOfOtherTrack:@[@" "] forKey:@"title"], @[@" "]);
}

- (void)test_editTakenBack_valueIsKept {
    [self addValues:@[@"Rock; Pop"] forKey:@"genre" toTrack:0];
    TrackPropertiesListItem *item = [self itemForKey:@"genre"];
    item.values[0] = @"Other";
    item.values[0] = @"Rock; Pop";
    [item storeInTracks:_tracks];
    XCTAssertEqualObjects ([self valuesForKey:@"genre" ofTrack:0], @[@"Rock; Pop"]);
}

#pragma mark - Edited values

- (void)test_edited_text_isSplitAtSemicolons {
    XCTAssertEqualObjects ([self valuesAfterEntering:@"  A;B; C; ;" forKey:@"artist"], (@[@"A", @"B", @"C"]));
}

- (void)test_edited_comment_isOneValue {
    XCTAssertEqualObjects ([self valuesAfterEntering:@"A; B" forKey:@"comment"], @[@"A; B"]);
}

- (void)test_edited_lyrics_areOneValue {
    NSString *text = @"One; two\nThree;four";
    XCTAssertEqualObjects ([self valuesAfterEntering:text forKey:@"lyrics"], @[text]);
    XCTAssertEqualObjects ([self valuesAfterEntering:text forKey:@"unsynced lyrics"], @[text]);
    XCTAssertEqualObjects ([self valuesAfterEntering:text forKey:@"UNSYNCED LYRICS"], @[text]);
}

- (void)test_edited_lyricsAndComment_keepSpacesAtStart {
    XCTAssertEqualObjects ([self valuesAfterEntering:@"  Indented\nLine" forKey:@"lyrics"], @[@"  Indented\nLine"]);
    XCTAssertEqualObjects ([self valuesAfterEntering:@" Text" forKey:@"comment"], @[@" Text"]);
}

- (void)test_edited_emptyText_removesField {
    XCTAssertEqualObjects ([self valuesAfterEntering:@"" forKey:@"title"], @[]);
    XCTAssertEqualObjects ([self valuesAfterEntering:@"  " forKey:@"comment"], @[]);
}

- (void)test_edited_internalField_isNotChanged {
    XCTAssertEqualObjects ([self valuesAfterEntering:@"New" forKey:@":URI"], @[@"Old"]);
}

- (void)test_neverLoaded_isStoredToAllTracks {
    TrackPropertiesListItem *item = [TrackPropertiesListItem new];
    item.key = @"artist";
    item.values = [@[@"A; B", @"C"] mutableCopy];
    [item storeInTracks:_tracks];
    XCTAssertEqualObjects ([self valuesForKey:@"artist" ofTrack:0], (@[@"A", @"B"]));
    XCTAssertEqualObjects ([self valuesForKey:@"artist" ofTrack:1], @[@"C"]);
}

#pragma mark - After one of the files was written

- (void)test_loadFromTrack_oldTextEnteredAgain_isStored {
    [self addValues:@[@"Old"] forKey:@"title" toTrack:0];
    TrackPropertiesListItem *item = [self itemForKey:@"title"];
    item.values[0] = @"New";
    item.values[1] = @"New";
    [item storeInTracks:_tracks];
    [item loadFromTrack:_tracks[0] atIndex:0];
    XCTAssertEqualObjects (item.values, (@[@"New", @"New"]));
    item.values[0] = @"Old";
    [item storeInTracks:_tracks];
    XCTAssertEqualObjects ([self valuesForKey:@"title" ofTrack:0], @[@"Old"]);
}

@end
