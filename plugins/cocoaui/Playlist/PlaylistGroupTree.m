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

#import "PlaylistGroupTree.h"

#define BLANK_GROUP_SUBDIVISION 100

/// The index of the first group for which the condition is true, the number of groups if there is none. It has to stay
/// true for all groups after that.
static NSUInteger
_first_group (NSArray<PlaylistGroup *> *groups, BOOL (^condition) (PlaylistGroup *group)) {
    NSUInteger lo = 0;
    NSUInteger hi = groups.count;
    while (lo < hi) {
        NSUInteger mid = lo + (hi - lo) / 2;
        if (condition (groups[mid])) {
            hi = mid;
        }
        else {
            lo = mid + 1;
        }
    }
    return lo;
}

@implementation PlaylistGroupTree {
    BOOL _isGrouped;
    int _rowHeight;
    NSMutableArray<NSMutableArray<PlaylistGroup *> *> *_levels;
    // the groups which the next row may belong to, and their titles
    NSMutableArray<PlaylistGroup *> *_lastGroups;
    NSMutableArray<NSString *> *_lastTitles;
}

- (instancetype)initWithLevelCount:(int)levelCount titleHeight:(int)titleHeight rowHeight:(int)rowHeight {
    self = [super init];
    if (self == nil) {
        return nil;
    }
    _isGrouped = levelCount > 0;
    _levelCount = MAX (levelCount, 1);
    _titleHeight = _isGrouped ? titleHeight : 0;
    _rowHeight = rowHeight;
    _levels = [NSMutableArray new];
    for (int level = 0; level < _levelCount; level++) {
        [_levels addObject:[NSMutableArray new]];
    }
    _lastGroups = [NSMutableArray new];
    _lastTitles = [NSMutableArray new];
    return self;
}

- (NSArray<PlaylistGroup *> *)groupsAtLevel:(int)level {
    return _levels[level];
}

- (NSArray<PlaylistGroup *> *)rowGroups {
    return _levels[_levelCount - 1];
}

#pragma mark - Building

/// The first level on which the next row starts a new group, the number of levels if there is none
- (int)firstLevelWithNewGroupForTitles:(NSArray<NSString *> *)titles {
    if (_rowCount == 0) {
        return 0;
    }
    if (!_isGrouped) {
        return _rowCount - _lastGroups[0]->head_idx >= BLANK_GROUP_SUBDIVISION ? 0 : 1;
    }
    for (int level = 0; level < _levelCount; level++) {
        if (![_lastTitles[level] isEqualToString:titles[level]]) {
            return level;
        }
    }
    return _levelCount;
}

- (void)addRow:(DdbListviewRow_t)row titles:(NSArray<NSString *> *)titles {
    for (int level = [self firstLevelWithNewGroupForTitles:titles]; level < _levelCount; level++) {
        PlaylistGroup *group = [PlaylistGroup new];
        group->head = row;
        group->head_idx = _rowCount;
        group->level = level;
        // the title of the first level always shows, also an empty one
        if (level == 0 || titles[level].length > 0) {
            group->title_height = _titleHeight;
        }
        if (level > 0) {
            PlaylistGroup *parent = _lastGroups[level - 1];
            if (parent->num_subgroups == 0) {
                parent->first_subgroup = (int)_levels[level].count;
            }
            parent->num_subgroups++;
        }
        [_levels[level] addObject:group];
        _lastGroups[level] = group;
        if (_isGrouped) {
            _lastTitles[level] = titles[level];
        }
    }
    _rowCount++;
}

- (void)finishWithArtworkLevel:(int)artworkLevel minimumArtworkHeight:(int)height {
    _artworkLevel = MAX (MIN (artworkLevel, _levelCount - 1), 0);

    for (NSArray<PlaylistGroup *> *groups in _levels) {
        PlaylistGroup *previous = nil;
        for (PlaylistGroup *group in groups) {
            if (previous != nil) {
                previous->num_items = group->head_idx - previous->head_idx;
            }
            previous = group;
        }
        if (previous != nil) {
            previous->num_items = _rowCount - previous->head_idx;
        }
    }

    for (int level = _levelCount - 1; level >= 0; level--) {
        for (PlaylistGroup *group in _levels[level]) {
            int contentHeight = 0;
            if (level == _levelCount - 1) {
                contentHeight = group->num_items * _rowHeight;
            }
            for (int i = 0; i < group->num_subgroups; i++) {
                contentHeight += _levels[level + 1][group->first_subgroup + i]->height;
            }
            if (level == _artworkLevel) {
                contentHeight = MAX (contentHeight, height);
            }
            group->height = group->title_height + contentHeight;
        }
    }

    _height = 0;
    for (PlaylistGroup *group in _levels[0]) {
        group->y = _height;
        _height += group->height;
    }
    for (int level = 0; level < _levelCount - 1; level++) {
        for (PlaylistGroup *group in _levels[level]) {
            int y = group->y + group->title_height;
            for (int i = 0; i < group->num_subgroups; i++) {
                PlaylistGroup *subgroup = _levels[level + 1][group->first_subgroup + i];
                subgroup->y = y;
                y += subgroup->height;
            }
        }
    }
}

#pragma mark - Lookups

- (NSUInteger)indexOfGroupEndingAtOrBelow:(CGFloat)y level:(int)level {
    return _first_group (_levels[level], ^BOOL (PlaylistGroup *group) {
        return group->y + group->height >= y;
    });
}

- (PlaylistGroup *)groupOfRow:(int)row level:(int)level {
    if (row < 0 || row >= _rowCount) {
        return nil;
    }
    NSArray<PlaylistGroup *> *groups = _levels[level];
    NSUInteger next = _first_group (groups, ^BOOL (PlaylistGroup *group) {
        return group->head_idx > row;
    });
    return groups[next - 1];
}

- (PlaylistGroup *)groupCrossingY:(CGFloat)y level:(int)level {
    NSUInteger index = [self indexOfGroupEndingAtOrBelow:y level:level];
    if (index == _levels[level].count || _levels[level][index]->y >= y) {
        return nil;
    }
    return _levels[level][index];
}

- (PlaylistGroup *)groupAtY:(CGFloat)y indexInGroup:(int *)indexInGroup row:(int *)row {
    PlaylistGroup *found = nil;
    for (NSArray<PlaylistGroup *> *groups in _levels) {
        NSUInteger index = _first_group (groups, ^BOOL (PlaylistGroup *group) {
            return group->y + group->height > y;
        });
        if (index == groups.count || y < groups[index]->y) {
            // outside of the list, or in the empty space of the group which was found before
            break;
        }
        found = groups[index];
        if (y < found->y + found->title_height) {
            *indexInGroup = -1;
            *row = found->head_idx;
            return found;
        }
    }
    if (found == nil) {
        return nil;
    }
    *indexInGroup = (int)((y - found->y - found->title_height) / _rowHeight);
    BOOL isRow = found->num_subgroups == 0 && *indexInGroup < found->num_items;
    *row = isRow ? found->head_idx + *indexInGroup : -1;
    return found;
}

- (int)positionOfRow:(int)row {
    PlaylistGroup *group = [self groupOfRow:row level:_levelCount - 1];
    if (group != nil) {
        return group->y + group->title_height + (row - group->head_idx) * _rowHeight;
    }
    // before the first row: above it, as if there were more
    if (row < 0 && _rowCount > 0) {
        return _levels[0][0]->title_height + row * _rowHeight;
    }
    return _height;
}

- (int)titlesHeightOfRow:(int)row {
    int height = 0;
    for (int level = 0; level < _levelCount; level++) {
        PlaylistGroup *group = [self groupOfRow:row level:level];
        if (group != nil) {
            height += group->title_height;
        }
    }
    return height;
}

- (int)insertionRowForY:(CGFloat)y {
    // the first group which has not ended yet at the middle of its last row
    int rowHeight = _rowHeight;
    NSArray<PlaylistGroup *> *groups = self.rowGroups;
    NSUInteger index = _first_group (groups, ^BOOL (PlaylistGroup *group) {
        return y < group->y + group->height - rowHeight / 2;
    });
    if (index == groups.count) {
        // past the last row, or the list is empty
        return _rowCount;
    }
    if (y < -_titleHeight / 2) {
        return -1;
    }
    PlaylistGroup *group = groups[index];
    CGFloat yInRows = y - group->y - group->title_height;
    if (yInRows < 0) {
        // over its title, those of the groups which begin with it, or the empty space of the group before
        return group->head_idx;
    }
    if (yInRows < group->num_items * rowHeight - rowHeight / 2) {
        return group->head_idx + (int)((yInRows + rowHeight / 2) / rowHeight);
    }
    // just before the next group
    return group->head_idx + group->num_items;
}

@end
