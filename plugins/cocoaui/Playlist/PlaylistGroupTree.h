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

#import <Foundation/Foundation.h>
#import "PlaylistDataModel.h"
#import "PlaylistGroup.h"

NS_ASSUME_NONNULL_BEGIN

/// The groups of a playlist on one or more levels, and where they are in the view.
///
/// The groups of each level are in an array of their own, in the order of the tracks, so they also lie one below another.
/// All lookups are binary searches: a playlist of 100,000 tracks has some 20,000 groups.
///
/// To build it, add the rows from the first to the last, then call finishWithArtworkLevel:minimumArtworkHeight:.
/// The tree doesn't reference the rows.
@interface PlaylistGroupTree : NSObject

/// @param levelCount 0: no grouping. Then there is one level, whose groups have no titles and a limited number of rows.
- (instancetype)initWithLevelCount:(int)levelCount titleHeight:(int)titleHeight rowHeight:(int)rowHeight NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;

/// @param titles The title of the row's group on each level, empty without grouping
- (void)addRow:(DdbListviewRow_t)row titles:(NSArray<NSString *> *)titles;

/// @param artworkLevel The level which has the covers; the nearest one if there is no such level
/// @param height The height which the groups of that level have at least, without their title
- (void)finishWithArtworkLevel:(int)artworkLevel minimumArtworkHeight:(int)height;

/// The number of levels, at least 1
@property (nonatomic, readonly) int levelCount;
@property (nonatomic, readonly) int artworkLevel;
/// The height of a title, 0 without grouping
@property (nonatomic, readonly) int titleHeight;
@property (nonatomic, readonly) int rowCount;
@property (nonatomic, readonly) int height;

- (NSArray<PlaylistGroup *> *)groupsAtLevel:(int)level;
/// The groups of the deepest level, which have the rows
@property (nonatomic, readonly) NSArray<PlaylistGroup *> *rowGroups;

/// The index of the first group of the level which ends at or below y, the number of groups if there is none
- (NSUInteger)indexOfGroupEndingAtOrBelow:(CGFloat)y level:(int)level;

/// The group which holds the row, nil if there is none
- (nullable PlaylistGroup *)groupOfRow:(int)row level:(int)level;

/// The group of the level which has begun above y, and has not ended there: its title is the pinned one if y is where
/// the pinned title of this level belongs
- (nullable PlaylistGroup *)groupCrossingY:(CGFloat)y level:(int)level;

/// What is at y: the title of a group, a row, or the empty space which a group has below its rows for its cover.
/// @param indexInGroup -1 for a title, not less than the number of the group's rows for empty space
/// @param row The row, the first row of the group for a title, -1 for empty space
/// @return The group, nil outside of all groups
- (nullable PlaylistGroup *)groupAtY:(CGFloat)y indexInGroup:(int *)indexInGroup row:(int *)row;

/// The top of the row. The end of the list for a row after the last one.
- (int)positionOfRow:(int)row;

/// The height of the titles of all groups which hold the row
- (int)titlesHeightOfRow:(int)row;

/// Before which row something is inserted which is dropped at y. The number of rows: at the end. -1: above the list.
- (int)insertionRowForY:(CGFloat)y;

@end

NS_ASSUME_NONNULL_END
