//
//  PinnedGroupTitleView.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/28/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "PinnedGroupTitleView.h"
#import "PlaylistGroup.h"

@implementation PinnedGroupTitleView

- (instancetype)init
{
    self = [super init];
    if (!self) {
        return nil;
    }

    self.wantsLayer = YES;
    self.clipsToBounds = YES; // the title may begin above

    return self;
}

- (void)drawRect:(NSRect)dirtyRect {
    if (!self.group) {
        return;
    }

    id<DdbListviewDelegate> delegate = self.delegate;
    NSColor *clr = [NSColor.windowBackgroundColor colorWithAlphaComponent:0.9];
    [clr set];
#if DEBUG_DRAW_GROUP_TITLES
    [NSColor.greenColor set];
#endif
    CGFloat left = 0;
    if (self.isBesideCovers) {
        CGFloat x = 0;
        for (DdbListviewCol_t col = delegate.firstColumn; col != delegate.invalidColumn; col = [delegate nextColumn:col]) {
            int w = [delegate columnWidth:col];
            if ([delegate isAlbumArtColumn:col]) {
                [NSBezierPath fillRect:NSMakeRect(left, 0, x - left, NSHeight(self.bounds))];
                left = x + w;
            }
            x += w;
        }
    }
    [NSBezierPath fillRect:NSMakeRect(left, 0, NSWidth(self.bounds) - left, NSHeight(self.bounds))];
    [delegate drawGroupTitle:self.group->head level:self.group->level inRect:self.titleRect];
}

- (void)setTitleRect:(NSRect)titleRect {
    if (!NSEqualRects(titleRect, _titleRect)) {
        _titleRect = titleRect;
        self.needsDisplay = YES;
    }
}

- (void)setIsBesideCovers:(BOOL)isBesideCovers {
    if (isBesideCovers != _isBesideCovers) {
        _isBesideCovers = isBesideCovers;
        self.needsDisplay = YES;
    }
}

- (void)setGroup:(PlaylistGroup *)group {
    if (group != _group) {
        _group = group;
        self.needsDisplay = YES;
    }
}

@end
