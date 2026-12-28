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
#import "PlaylistGroupFormat.h"
#import "PlaylistGroupTree.h"

@interface PlaylistGroupFormatTests : XCTestCase
@end

@implementation PlaylistGroupFormatTests

- (NSArray<NSString *> *)formatsOf:(NSString *)string {
    return [[PlaylistGroupFormat alloc] initWithString:string].formats;
}

- (void)test_oneFormat_isOneLevel {
    XCTAssertEqualObjects ([self formatsOf:@"%artist% | %album%"], (@[@"%artist% | %album%"]));
}

- (void)test_separatedFormats_areLevels {
    XCTAssertEqualObjects ([self formatsOf:@"%artist%|||%year%|||%album%"], (@[@"%artist%", @"%year%", @"%album%"]));
}

- (void)test_emptyFormats_areLeftOut {
    XCTAssertEqualObjects ([self formatsOf:@"|||%artist%||||||%album%|||"], (@[@"%artist%", @"%album%"]));
}

- (void)test_onlyEmptyFormats_isOneEmptyLevel {
    XCTAssertEqualObjects ([self formatsOf:@""], (@[@""]));
    XCTAssertEqualObjects ([self formatsOf:@"|||"], (@[@""]));
}

- (void)test_everyLevel_isCompiled {
    PlaylistGroupFormat *format = [[PlaylistGroupFormat alloc] initWithString:@"%artist%|||%album%"];
    XCTAssertTrue ([format bytecodeAtLevel:0] != NULL);
    XCTAssertTrue ([format bytecodeAtLevel:1] != NULL);
    XCTAssertTrue ([format bytecodeAtLevel:0] != [format bytecodeAtLevel:1]);
}

@end

/// The rows are 10 high, the titles 20, the covers 50. Row references are the indexes plus one.
@interface PlaylistGroupTreeTests : XCTestCase
@end

@implementation PlaylistGroupTreeTests

- (PlaylistGroupTree *)treeWithTitles:(NSArray<NSArray<NSString *> *> *)titles artworkLevel:(int)artworkLevel {
    PlaylistGroupTree *tree = [[PlaylistGroupTree alloc] initWithLevelCount:(int)titles.firstObject.count titleHeight:20 rowHeight:10];
    DdbListviewRow_t row = 1;
    for (NSArray<NSString *> *rowTitles in titles) {
        [tree addRow:row++ titles:rowTitles];
    }
    [tree finishWithArtworkLevel:artworkLevel minimumArtworkHeight:50];
    return tree;
}

/// y          0   artist A
///           20     album a1:  rows 0, 1
///           60     album a2:  row 2
///           90   artist B
///          110     no title:  rows 3, 4
///          130     album b1:  row 5
///          160   artist C
///          180     no title:  row 6
///          190     empty space, for a cover of the artist
///          230
- (PlaylistGroupTree *)nestedTree {
    return [self treeWithTitles:@[
        @[@"A", @"a1"], @[@"A", @"a1"], @[@"A", @"a2"],
        @[@"B", @""], @[@"B", @""], @[@"B", @"b1"],
        @[@"C", @""],
    ] artworkLevel:0];
}

/// "head row+rows@top+height" of each group
- (NSString *)describe:(NSArray<PlaylistGroup *> *)groups {
    NSMutableArray<NSString *> *descriptions = [NSMutableArray new];
    for (PlaylistGroup *group in groups) {
        XCTAssertEqual (group->head, group->head_idx + 1);
        [descriptions addObject:[NSString stringWithFormat:@"%d+%d@%d+%d%@", group->head_idx, group->num_items, group->y, group->height, group->title_height ? @"" : @" no title"]];
    }
    return [descriptions componentsJoinedByString:@", "];
}

- (NSString *)describe:(PlaylistGroupTree *)tree atY:(CGFloat)y {
    int indexInGroup = -5;
    int row = -5;
    PlaylistGroup *group = [tree groupAtY:y indexInGroup:&indexInGroup row:&row];
    if (group == nil) {
        return @"nothing";
    }
    NSString *what = indexInGroup == -1 ? @"title" : row == -1 ? @"space" : @"row";
    XCTAssertTrue (row != -1 || indexInGroup >= group->num_items);
    return [NSString stringWithFormat:@"%@ %d of level %d from %d", what, row, group->level, group->head_idx];
}

- (void)test_noGrouping_groupsOfLimitedLengthWithoutTitles {
    PlaylistGroupTree *tree = [[PlaylistGroupTree alloc] initWithLevelCount:0 titleHeight:20 rowHeight:10];
    for (int i = 0; i < 250; i++) {
        [tree addRow:i + 1 titles:@[]];
    }
    [tree finishWithArtworkLevel:0 minimumArtworkHeight:0];
    XCTAssertEqual (tree.titleHeight, 0);
    XCTAssertEqualObjects ([self describe:tree.rowGroups], @"0+100@0+1000 no title, 100+100@1000+1000 no title, 200+50@2000+500 no title");
    XCTAssertEqual (tree.height, 2500);
    XCTAssertEqual ([tree positionOfRow:201], 2010);
}

- (void)test_oneLevel_emptyTitleAndCoverHeight {
    PlaylistGroupTree *tree = [self treeWithTitles:@[@[@"A"], @[@"A"], @[@""], @[@"A"]] artworkLevel:0];
    XCTAssertEqualObjects ([self describe:tree.rowGroups], @"0+2@0+70, 2+1@70+70, 3+1@140+70");
    XCTAssertEqual (tree.height, 210);
}

- (void)test_severalLevels_groupsOfEachLevel {
    PlaylistGroupTree *tree = [self nestedTree];
    XCTAssertEqual (tree.levelCount, 2);
    XCTAssertEqualObjects ([self describe:[tree groupsAtLevel:0]], @"0+3@0+90, 3+3@90+70, 6+1@160+70");
    XCTAssertEqualObjects ([self describe:[tree groupsAtLevel:1]], @"0+2@20+40, 2+1@60+30, 3+2@110+20 no title, 5+1@130+30, 6+1@180+10 no title");
    XCTAssertEqual (tree.height, 230);
    PlaylistGroup *second = [tree groupsAtLevel:0][1];
    XCTAssertEqual (second->first_subgroup, 2);
    XCTAssertEqual (second->num_subgroups, 2);
}

- (void)test_severalLevels_sameInnerTitleInAnotherOuterGroup_isAnotherGroup {
    PlaylistGroupTree *tree = [self treeWithTitles:@[@[@"A", @"x", @"1"], @[@"B", @"x", @"1"], @[@"B", @"x", @"2"]] artworkLevel:5];
    XCTAssertEqual ([tree groupsAtLevel:0].count, 2);
    XCTAssertEqual ([tree groupsAtLevel:1].count, 2);
    XCTAssertEqual ([tree groupsAtLevel:2].count, 3);
    // (there is no level 5: the covers are on the deepest one)
    XCTAssertEqual (tree.artworkLevel, 2);
    XCTAssertEqual (tree.rowGroups[0]->height, 70);
    XCTAssertEqual (tree.height, 2 * 40 + 3 * 70);
}

- (void)test_coversOfAnInnerLevel_theirGroupsHaveTheHeight {
    PlaylistGroupTree *tree = [self treeWithTitles:@[@[@"A", @"a1"], @[@"A", @"a2"]] artworkLevel:1];
    XCTAssertEqualObjects ([self describe:[tree groupsAtLevel:0]], @"0+2@0+160");
    XCTAssertEqualObjects ([self describe:[tree groupsAtLevel:1]], @"0+1@20+70, 1+1@90+70");
}

- (void)test_positionOfRow_andTheTitlesAboveIt {
    PlaylistGroupTree *tree = [self nestedTree];
    int positions[] = { 40, 50, 80, 110, 120, 150, 180 };
    int titles[] = { 40, 40, 40, 20, 20, 40, 20 };
    for (int row = 0; row < 7; row++) {
        XCTAssertEqual ([tree positionOfRow:row], positions[row], @"row %d", row);
        XCTAssertEqual ([tree titlesHeightOfRow:row], titles[row], @"row %d", row);
    }
    XCTAssertEqual ([tree positionOfRow:-1], 10);
    XCTAssertEqual ([tree positionOfRow:7], 230);
    XCTAssertEqual ([tree titlesHeightOfRow:7], 0);
    XCTAssertNil ([tree groupOfRow:-1 level:0]);
    XCTAssertNil ([tree groupOfRow:7 level:1]);
    XCTAssertEqual ([tree groupOfRow:4 level:0]->head_idx, 3);
    XCTAssertEqual ([tree groupOfRow:5 level:1]->head_idx, 5);
}

- (void)test_groupAtY_titlesRowsAndEmptySpace {
    PlaylistGroupTree *tree = [self nestedTree];
    XCTAssertEqualObjects ([self describe:tree atY:-1], @"nothing");
    XCTAssertEqualObjects ([self describe:tree atY:0], @"title 0 of level 0 from 0");
    XCTAssertEqualObjects ([self describe:tree atY:19.5], @"title 0 of level 0 from 0");
    XCTAssertEqualObjects ([self describe:tree atY:20], @"title 0 of level 1 from 0");
    XCTAssertEqualObjects ([self describe:tree atY:40], @"row 0 of level 1 from 0");
    XCTAssertEqualObjects ([self describe:tree atY:59], @"row 1 of level 1 from 0");
    XCTAssertEqualObjects ([self describe:tree atY:60], @"title 2 of level 1 from 2");
    XCTAssertEqualObjects ([self describe:tree atY:90], @"title 3 of level 0 from 3");
    XCTAssertEqualObjects ([self describe:tree atY:110], @"row 3 of level 1 from 3");
    XCTAssertEqualObjects ([self describe:tree atY:189], @"row 6 of level 1 from 6");
    XCTAssertEqualObjects ([self describe:tree atY:190], @"space -1 of level 0 from 6");
    XCTAssertEqualObjects ([self describe:tree atY:229], @"space -1 of level 0 from 6");
    XCTAssertEqualObjects ([self describe:tree atY:230], @"nothing");
}

- (void)test_groupCrossingY_betweenItsTopAndItsEnd {
    PlaylistGroupTree *tree = [self nestedTree];
    XCTAssertNil ([tree groupCrossingY:0 level:0]);
    XCTAssertEqual ([tree groupCrossingY:1 level:0]->head_idx, 0);
    XCTAssertEqual ([tree groupCrossingY:90 level:0]->head_idx, 0);
    XCTAssertEqual ([tree groupCrossingY:91 level:0]->head_idx, 3);
    XCTAssertNil ([tree groupCrossingY:20 level:1]);
    XCTAssertEqual ([tree groupCrossingY:60 level:1]->head_idx, 0);
    // the title of the next artist
    XCTAssertNil ([tree groupCrossingY:100 level:1]);
    // the empty space below the last group
    XCTAssertNil ([tree groupCrossingY:200 level:1]);
    XCTAssertEqual ([tree groupCrossingY:200 level:0]->head_idx, 6);
}

- (void)test_insertionRow_overRowsTitlesAndEmptySpace {
    PlaylistGroupTree *tree = [self nestedTree];
    XCTAssertEqual ([tree insertionRowForY:-11], -1);
    XCTAssertEqual ([tree insertionRowForY:5], 0);
    XCTAssertEqual ([tree insertionRowForY:30], 0);
    XCTAssertEqual ([tree insertionRowForY:44], 0);
    XCTAssertEqual ([tree insertionRowForY:46], 1);
    // from the middle of the last row on: before the next group
    XCTAssertEqual ([tree insertionRowForY:56], 2);
    XCTAssertEqual ([tree insertionRowForY:86], 3);
    // over the titles of the artist and of the first album
    XCTAssertEqual ([tree insertionRowForY:100], 3);
    XCTAssertEqual ([tree insertionRowForY:116], 4);
    XCTAssertEqual ([tree insertionRowForY:170], 6);
    XCTAssertEqual ([tree insertionRowForY:200], 7);
    XCTAssertEqual ([tree insertionRowForY:500], 7);
}

- (void)test_insertionRow_emptySpaceBetweenGroups_isTheNextGroup {
    PlaylistGroupTree *tree = [self treeWithTitles:@[@[@"A", @"a1"], @[@"B", @"b1"]] artworkLevel:0];
    // A: 0...70, its only row ends at 50
    XCTAssertEqual ([tree insertionRowForY:42], 0);
    XCTAssertEqual ([tree insertionRowForY:60], 1);
}

- (void)test_noRows_nothingIsFound {
    PlaylistGroupTree *tree = [[PlaylistGroupTree alloc] initWithLevelCount:2 titleHeight:20 rowHeight:10];
    [tree finishWithArtworkLevel:0 minimumArtworkHeight:50];
    XCTAssertEqual (tree.height, 0);
    XCTAssertEqual ([tree positionOfRow:0], 0);
    XCTAssertEqual ([tree positionOfRow:-1], 0);
    XCTAssertEqual ([tree insertionRowForY:10], 0);
    XCTAssertEqualObjects ([self describe:tree atY:0], @"nothing");
    XCTAssertNil ([tree groupCrossingY:10 level:0]);
}

@end
