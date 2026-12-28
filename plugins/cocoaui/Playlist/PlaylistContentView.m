//
//  PlaylistContentView.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/1/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "Localization.h"
#import "PinnedGroupTitleView.h"
#import "PlaylistContentView.h"
#import "PlaylistGroup.h"
#import "PlaylistView.h"
#import "QuickLookViewController.h"
#import "DdbPlatformKeys.h"
#import "DdbShared.h"
#import "DdbPlayItemPasteboardSerializer.h"
#import "PlaylistLocalDragDropHolder.h"
#include <deadbeef/deadbeef.h>
#import "UndoIntegration.h"
#import "Weakify.h"

extern DB_functions_t *deadbeef;

//#define DEBUG_DRAW_GROUP_TITLES 1

#define BLANK_GROUP_SUBDIVISION 100

static int rowheight = 19;
static int grouptitleheight = 22;

@interface PlaylistContentView () <NSDraggingSource, NSViewContentSelectionInfo>

@property (nonatomic) NSPoint lastDragLocation;
@property (nonatomic) BOOL draggingInView;
@property (nonatomic) BOOL dragwait;
@property (nonatomic) NSPoint lastpos;

@property (nonatomic) BOOL areaselect;
@property (nonatomic) CGFloat areaselect_y;
@property (nonatomic) int area_selection_start;
@property (nonatomic) int area_selection_end;

// The row from which Shift selects a range, with the mouse and with the arrow keys: the row of the last click (or arrow
// key) without Shift. -1: the row which has the cursor when Shift is used.
@property (nonatomic) int shift_sel_anchor;
// The same for the playlists which were shown before, by their identity
@property (nonatomic) NSMutableDictionary<NSNumber *, NSNumber *> *anchorsOfOtherPlaylists;

@property (nonatomic) NSMutableArray<PlaylistGroup *> *groups;
@property (nonatomic,readwrite) int grouptitle_height;
@property (nonatomic) int groups_build_idx;
@property (nonatomic) CGSize contentSize;
@property (nonatomic) int scroll_direction;
@property (nonatomic) int scroll_pointer_y;

@property (nonatomic) PinnedGroupTitleView *pinnedGroupTitleView;

@property (nonatomic) NSLayoutConstraint *widthConstraint;
@property (nonatomic) NSLayoutConstraint *heightConstraint;

@property (nonatomic,readwrite) BOOL isRestoringVerticalPosition;
@property (nonatomic) CGFloat verticalPositionToRestore;
@property (nonatomic) int rowToShowWhenRestored; // -1: none

@end

// Every this many tracks the view keeps a reference to the track, to reach a track by its index without walking the
// linked list of the playlist from the first track (or from the first track of a group, which may be the whole list)
#define PLAYLIST_ROW_ANCHOR_STEP 256

@implementation PlaylistContentView {
    DdbListviewRow_t *_rowAnchors; // referenced
    NSUInteger _rowAnchorCount;
}

- (instancetype)initWithFrame:(NSRect)rect {
    self = [super initWithFrame:rect];

    self.groups = [NSMutableArray new];

    self.groups_build_idx = -1;
    self.shift_sel_anchor = -1;
    self.anchorsOfOtherPlaylists = [NSMutableDictionary new];

    [self registerForDraggedTypes:@[ddbPlaylistItemsUTIType, ddbPlaylistDataUTIType, NSFilenamesPboardType]];

    _pinnedGroupTitleView = [PinnedGroupTitleView new];
    _pinnedGroupTitleView.hidden = YES;
    [self addSubview:_pinnedGroupTitleView];

    // A bit of a hack: we can't control view/menu lifecycle,
    // but here we hold references to some low level objects which we'd like to cleanup before quitting.
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(applicationWillQuit:) name:@"ApplicationWillQuit" object:nil];

    return self;
}

- (void)applicationWillQuit:(NSNotification *)notification {
    [self freeGroups];
}

- (void)setDelegate:(id<DdbListviewDelegate>)delegate {
    _delegate = delegate;
    self.pinnedGroupTitleView.delegate = delegate;
}

- (void)cleanup
{
    [self freeGroups];
    [NSNotificationCenter.defaultCenter removeObserver:self];
}

- (void)coverManagerDidReset {
    for (PlaylistGroup *group in self.groups) {
        group->cachedImage = nil;
    }
    self.needsDisplay = YES;
}

- (void)dealloc
{
    [self cleanup];
}

#pragma mark - Drag and drop

- (void)drawLineIndicator:(NSRect)dirtyRect yy:(int)yy  {

    int yyline = yy;
    float indicatorLineWith = 1.f;
    if ( yyline > 0 ) {
        yyline -= (indicatorLineWith / 2.f );
    }
    [[NSGraphicsContext currentContext] saveGraphicsState];
    NSBezierPath.defaultLineWidth =  indicatorLineWith;
    [NSColor.alternateSelectedControlColor set];
    [NSBezierPath strokeLineFromPoint: NSMakePoint(dirtyRect.origin.x, yyline) toPoint: NSMakePoint( dirtyRect.origin.x + dirtyRect.size.width, yyline ) ];
    [[NSGraphicsContext currentContext] restoreGraphicsState];
}

#pragma mark NSDraggingDestination

- (NSDragOperation)draggingEntered:(id <NSDraggingInfo>)sender {

    _draggingInView = YES;
    // show the insertion line at once, not only after the pointer moves
    _lastDragLocation = [self convertPoint:sender.draggingLocation fromView:nil];
    self.needsDisplay = YES;

    NSUInteger modifiers = NSEvent.modifierFlags & DdbModifierFlagsMask;

    if (modifiers == NSEventModifierFlagOption)   {
        return NSDragOperationCopy;
    }

    return NSDragOperationMove;
}

- (BOOL)wantsPeriodicDraggingUpdates {

    return NO;
}

- (NSDragOperation)draggingUpdated:(id<NSDraggingInfo>)sender {

    _lastDragLocation = [self convertPoint:sender.draggingLocation fromView:nil];
    self.needsDisplay = YES;

    NSUInteger modifiers = NSEvent.modifierFlags & DdbModifierFlagsMask;

    if (modifiers == NSEventModifierFlagOption)   {
        return NSDragOperationCopy;
    }

    return NSDragOperationMove;
}

- (void)draggingExited:(id<NSDraggingInfo>)sender {

    _draggingInView = NO;
    self.needsDisplay = YES;
}

- (BOOL)performDragOperation:(id<NSDraggingInfo>)sender {

    NSPasteboard *pboard = sender.draggingPasteboard;

    int sel;

    NSPoint draggingLocation = [self convertPoint:sender.draggingLocation fromView:nil];

    DdbListviewRow_t row = (self.dataModel).invalidRow;
    sel = [self dragInsertPointForYPos:draggingLocation.y];
    if (-1 != sel && sel < [self dragEndInsertPoint]) {
        // (the end position stays the invalid row: append)
        row = [self.dataModel rowForIndex:sel];
    }


    ddb_undo->set_action_name (_("Drag & Drop"));

    if ([pboard.types containsObject:ddbPlaylistItemsUTIType]) {
        NSArray *classes = @[[PlaylistLocalDragDropHolder class]];
        NSDictionary *options = @{};
        NSArray<PlaylistLocalDragDropHolder *> *draggedItems = [pboard readObjectsForClasses:classes options:options];

        for (PlaylistLocalDragDropHolder *holder in draggedItems) {
            NSInteger from_playlist = holder.playlistIdx;
            uint32_t *indices = calloc (holder.itemsIndices.count, sizeof (uint32_t));
            int i = 0;
            for (NSNumber * number in holder.itemsIndices) {
                indices[i] = (uint32_t)number.unsignedIntValue;
                ++i;
            }

            NSUInteger length = holder.itemsIndices.count;

            NSDragOperation op = sender.draggingSourceOperationMask;
            [self.delegate dropItems:(int)from_playlist before:row indices:indices count:(int)length copy:op==NSDragOperationCopy];
            free(indices);
        }
    }
    else if ([pboard.types containsObject:ddbPlaylistDataUTIType]) {
        NSArray *classes = @[[DdbPlayItemPasteboardSerializer class]];
        NSDictionary *options = @{};
        NSArray<DdbPlayItemPasteboardSerializer *> *draggedItems = [pboard readObjectsForClasses:classes options:options];

        // One writer per dragged outline row: insert all of them with a single call, since each call saves the
        // playlists and posts a change event (thousands of rows made that quadratic).
        NSInteger total = 0;
        for (DdbPlayItemPasteboardSerializer *holder in draggedItems) {
            total += holder.count;
        }
        if (total > 0) {
            DdbListviewRow_t *all = calloc ((size_t)total, sizeof (DdbListviewRow_t));
            NSInteger n = 0;
            for (DdbPlayItemPasteboardSerializer *holder in draggedItems) {
                for (NSInteger i = 0; i < holder.count; i++) {
                    all[n++] = (DdbListviewRow_t)holder.items[i];
                }
            }
            [self.delegate dropPlayItems:all before:row count:(int)total];
            free (all);
        }
    }
    else if ([pboard.types containsObject:NSFilenamesPboardType]) {

        NSArray *paths = [pboard propertyListForType:NSFilenamesPboardType];
        if (row != (self.dataModel).invalidRow) {
            // add before selected row
            [self.delegate externalDropItems:paths after:[self.dataModel rowForIndex:sel-1]];
        }
        else {
            // no selected row, add to end
            DdbListviewRow_t lastRow = (self.dataModel).rowCount > 0 ? [self.dataModel rowForIndex:((self.dataModel).rowCount-1)] : (self.dataModel).invalidRow;
            [self.delegate externalDropItems:paths after:lastRow];
        }
    }

    if (row != (self.dataModel).invalidRow) {
        [self.dataModel unrefRow:row];
    }
    _draggingInView = NO;
    return YES;
}

#pragma mark NSDraggingSource

- (NSDragOperation)draggingSession:(NSDraggingSession *)session sourceOperationMaskForDraggingContext:(NSDraggingContext)context {
    switch(context) {
        case NSDraggingContextWithinApplication:
            // generic is what remains when Command is held, used to move tracks onto a playlist tab
            return NSDragOperationCopy | NSDragOperationMove | NSDragOperationGeneric;
        case NSDraggingContextOutsideApplication:
            return NSDragOperationCopy; // file URLs of local tracks
    }
    return NSDragOperationNone;
}


#pragma mark - Album art

- (void)renderAlbumArtForGroup:(PlaylistGroup *)grp
                    groupIndex:(NSInteger)groupIndex
                 isPinnedGroup:(BOOL)isPinnedGroup
                nextGroupCoord:(int)grp_next_y
                          yPos:(int)y
                     viewportY:(CGFloat)viewportY
                    clipRegion:(NSRect)clip {
    int x = 0;

    int title_height = self.grouptitle_height;
    for (DdbListviewCol_t col = (self.delegate).firstColumn;
         col != (self.delegate).invalidColumn;
         col = [self.delegate nextColumn:col]) {

        int w = [self.delegate columnWidth:col];

        if ([self.delegate isAlbumArtColumn:col] && x + w > clip.origin.x) {
            NSColor *clr = (NSColor.controlAlternatingRowBackgroundColors)[0];
            [clr set];
            [NSBezierPath fillRect:NSMakeRect (x, y, w, grp_next_y - y)];
            if (title_height > 0) {
                [self.delegate drawAlbumArtForGroup:grp inColumn:col isPinnedGroup:isPinnedGroup nextGroupCoord:grp_next_y xPos:x yPos:y viewportY:viewportY width:w height:grp->height];
            }
        }
        x += w;
    }
}

#pragma mark - Drawing

- (void)drawGroupTitle:(PlaylistGroup *)grp grp_y:(int)grp_y title_height:(int)title_height {
    NSRect groupRect = NSMakeRect(0, grp_y, self.frame.size.width, title_height);
    NSColor *clr = (NSColor.controlAlternatingRowBackgroundColors)[0];
    [clr set];
#if DEBUG_DRAW_GROUP_TITLES
    [NSColor.greenColor set];
#endif
    [NSBezierPath fillRect:groupRect];
    [self.delegate drawGroupTitle:grp->head inRect:groupRect];
}

#pragma mark - Looking up groups and rows

// The groups lie one below another, in order of their tracks: a lookup by the position or by the track index is a
// binary search, not a walk over all groups (a playlist of 100,000 tracks has some 20,000 groups).

/// The index of the first group which ends at or below y (the group which shows at y, or the one above a gap),
/// the number of groups if y is below the last one.
- (NSUInteger)groupIndexEndingAtOrBelow:(CGFloat)y {
    NSUInteger lo = 0;
    NSUInteger hi = self.groups.count;
    while (lo < hi) {
        NSUInteger mid = lo + (hi - lo) / 2;
        PlaylistGroup *grp = self.groups[mid];
        if (grp->y + grp->height >= y) {
            hi = mid;
        }
        else {
            lo = mid + 1;
        }
    }
    return lo;
}

/// The index of the group which holds the track with this index, NSNotFound if there is none.
- (NSUInteger)groupIndexForTrackIndex:(int)trackIndex {
    NSUInteger lo = 0;
    NSUInteger hi = self.groups.count;
    // the first group which starts after the track
    while (lo < hi) {
        NSUInteger mid = lo + (hi - lo) / 2;
        PlaylistGroup *grp = self.groups[mid];
        if (grp->head_idx > trackIndex) {
            hi = mid;
        }
        else {
            lo = mid + 1;
        }
    }
    if (lo == 0) {
        return NSNotFound;
    }
    PlaylistGroup *grp = self.groups[lo - 1];
    return trackIndex < grp->head_idx + grp->num_items ? lo - 1 : NSNotFound;
}

/// The index of the first group which ends after y (the group which holds the point y), NSNotFound if y is outside.
- (NSUInteger)groupIndexContainingY:(CGFloat)y {
    NSUInteger lo = 0;
    NSUInteger hi = self.groups.count;
    while (lo < hi) {
        NSUInteger mid = lo + (hi - lo) / 2;
        PlaylistGroup *grp = self.groups[mid];
        if (grp->y + grp->height > y) {
            hi = mid;
        }
        else {
            lo = mid + 1;
        }
    }
    if (lo == self.groups.count || y < self.groups[lo]->y) {
        return NSNotFound;
    }
    return lo;
}

/// The row with this index, referenced (the caller releases it with unrefRow:), invalidRow if there is none.
/// The list of the tracks is a linked list; a row is reached from the nearest anchor, which is kept for every
/// PLAYLIST_ROW_ANCHOR_STEP-th track, not from the first track.
- (DdbListviewRow_t)referencedRowAtIndex:(int)index {
    if (index < 0) {
        return self.dataModel.invalidRow;
    }
    NSUInteger anchor = (NSUInteger)index / PLAYLIST_ROW_ANCHOR_STEP;
    if (anchor >= _rowAnchorCount) {
        return [self.dataModel rowForIndex:index];
    }
    DdbListviewRow_t it = _rowAnchors[anchor];
    [self.dataModel refRow:it];
    for (int steps = index % PLAYLIST_ROW_ANCHOR_STEP; steps > 0 && it != self.dataModel.invalidRow; steps--) {
        DdbListviewRow_t next = [self.dataModel nextRow:it];
        [self.dataModel unrefRow:it];
        it = next;
    }
    return it;
}

- (PlaylistGroup *)firstVisibleGroupWithScrollPos:(CGFloat)y groupPosition:(CGFloat *)groupPosition groupIndex:(NSUInteger *)groupIndex trackCount:(NSUInteger *)trackCount {
    NSUInteger idx = 0;
    int grp_y = 0;
    PlaylistGroup *grp = NULL;
    NSUInteger count = self.groups.count;
    NSUInteger index = [self groupIndexEndingAtOrBelow:y];
    if (index < count) {
        grp = self.groups[index];
        grp_y = grp->y;
        idx = grp->head_idx;
    }
    else if (count > 0) {
        // below the last group: the position and the track count after it
        grp = self.groups[count - 1];
        grp_y = grp->y + grp->height;
        idx = grp->head_idx + grp->num_items;
    }

    if (groupPosition != NULL) {
        *groupPosition = grp_y;
    }

    if (groupIndex != NULL) {
        *groupIndex = index;
    }

    if (trackCount != NULL) {
        *trackCount = idx;
    }
    return grp;
}

- (void)updatePinnedGroupTitle {
    NSScrollView *scrollView = self.enclosingScrollView;
    NSRect visibleRect = scrollView.documentVisibleRect;

    CGFloat scrollPos = visibleRect.origin.y;

    CGFloat grp_y = 0;
    NSUInteger groupIndex = 0;
    PlaylistGroup *grp = [self firstVisibleGroupWithScrollPos:scrollPos groupPosition:&grp_y groupIndex:&groupIndex trackCount:NULL];

    if (self.delegate.pinGroups && grp != nil && grp_y < scrollPos && grp_y + grp->height >= scrollPos) {
        self.pinnedGroupTitleView.hidden = NO;
        self.pinnedGroupTitleView.group = grp;
        CGFloat pos = scrollPos;
        int grp_next_y = grp_y + grp->height;
        if (groupIndex != self.groups.count-1 && pos + self.grouptitle_height > grp_next_y) {
            pos = grp_next_y - self.grouptitle_height;
        }
        self.pinnedGroupTitleView.frame = NSMakeRect(0, pos, NSWidth(self.frame), self.grouptitle_height);
    }
    else {
        self.pinnedGroupTitleView.hidden = YES;
        // else its group keeps drawing its album art as a pinned one, at the top of the view
        self.pinnedGroupTitleView.group = nil;
    }

    // (the position is an intermediate one until the saved one is restored)
    if (!self.isRestoringVerticalPosition && [self.delegate respondsToSelector:@selector(scrollChanged:)]) {
        [self.delegate scrollChanged:scrollPos];
    }
}

/// Draws the album art of the group again: that of the pinned group moves with its title, but never leaves the group.
- (void)redrawAlbumArtOfGroup:(PlaylistGroup *)group {
    if (group == nil) {
        return;
    }
    int x = 0;
    for (DdbListviewCol_t col = (self.delegate).firstColumn;
         col != (self.delegate).invalidColumn;
         col = [self.delegate nextColumn:col]) {
        int w = [self.delegate columnWidth:col];
        if ([self.delegate isAlbumArtColumn:col]) {
            [self setNeedsDisplayInRect:NSMakeRect (x, group->y, w, group->height)];
        }
        x += w;
    }
}

- (void)updatePinnedGroup {
    [self updatePinnedGroupTitle];

    if (self.delegate.pinGroups) {
        for (DdbListviewCol_t col = (self.delegate).firstColumn;
             col != (self.delegate).invalidColumn;
             col = [self.delegate nextColumn:col]) {

            if ([self.delegate isAlbumArtColumn:col]) {
                // Trigger full redraw, because the pinned album art may be of a group which is not there any more
                self.needsDisplay = YES;
                break;
            }
        }
    }
}

- (void)setFrameSize:(NSSize)newSize {
    [super setFrameSize:newSize];
    [self updatePinnedGroup];
}

- (void)scrollChanged:(NSRect)visibleRect {
    PlaylistGroup *previousGroup = self.pinnedGroupTitleView.group;
    [self updatePinnedGroupTitle];

    // Only the album art moves in the view when it scrolls: the rest of the list is not drawn again
    PlaylistGroup *group = self.pinnedGroupTitleView.group;
    [self redrawAlbumArtOfGroup:group];
    if (previousGroup != group) {
        [self redrawAlbumArtOfGroup:previousGroup];
    }
}

- (BOOL)becomeFirstResponder {
    self.needsDisplay = YES;
    return YES;
}

- (BOOL)resignFirstResponder {
    self.needsDisplay = YES;
    return YES;
}

- (void)drawListView:(NSRect)dirtyRect {
    CGFloat clip_y = dirtyRect.origin.y;
    CGFloat clip_h = dirtyRect.size.height;

    CGFloat grp_y = 0;
    NSUInteger groupIndex = 0;
    NSUInteger idx = 0;
    PlaylistGroup *grp = [self firstVisibleGroupWithScrollPos:dirtyRect.origin.y groupPosition:&grp_y groupIndex:&groupIndex trackCount:&idx];

    int cursor = (self.dataModel).cursor;
    DdbListviewRow_t cursor_it = (self.dataModel).invalidRow;
    if (cursor != -1) {
        cursor_it = [self referencedRowAtIndex:cursor];
    }

    int title_height = self.grouptitle_height;

    BOOL focused = self == self.window.firstResponder;

    NSInteger dragIdx = -1;
    if (_draggingInView) {
        dragIdx = [self dragInsertPointForYPos:_lastDragLocation.y];
    }

    while (groupIndex < self.groups.count && grp_y < clip_y + clip_h) {
        grp = self.groups[groupIndex];
        // the rows above the dirty rect are not walked over: start at the first row which shows
        int firstRow = 0;
        double skipRows = (clip_y - (grp_y + title_height)) / rowheight - 1;
        if (skipRows > 0) {
            firstRow = (int)MIN (ceil (skipRows), (double)grp->num_items);
        }
        DdbListviewRow_t it;
        if (firstRow > 0) {
            it = [self referencedRowAtIndex:grp->head_idx + firstRow];
        }
        else {
            it = grp->head;
            [self.dataModel refRow:it];
        }

        if (clip_y <= grp_y + title_height) {
            // draw group title
            if (title_height > 0) {
                [self drawGroupTitle:grp grp_y:grp_y title_height:title_height];
            }
        }


        int ii = firstRow;
        for (int i = firstRow, yy = grp_y + title_height + firstRow * rowheight; it && i < grp->num_items && yy < clip_y + clip_h; i++, yy += rowheight) {
            ii++;

            if (yy + rowheight >= clip_y) {
                // draw row
                NSColor *clr = (NSColor.controlAlternatingRowBackgroundColors)[ii % 2];
                [clr set];
                [NSBezierPath fillRect:NSMakeRect(dirtyRect.origin.x, yy, dirtyRect.size.width, rowheight)];

                int x = 0;
                for (DdbListviewCol_t col = (self.delegate).firstColumn; col != (self.delegate).invalidColumn; col = [self.delegate nextColumn:col]) {
                    int w = [self.delegate columnWidth:col];
                    if (CGRectIntersectsRect(dirtyRect, NSMakeRect(x, yy, w, rowheight))) {
                        [self.delegate drawCell:idx+i forRow: it forColumn:col inRect:NSMakeRect(x, yy, w, rowheight-1) focused:focused];
                    }
                    x += w;
                }

                // (the dirty rect may start right of the left edge: its right edge, not its width, is where to stop)
                if (x < NSMaxX(dirtyRect)) {
                    [self.delegate drawCell:idx+i forRow:it forColumn:(self.delegate).invalidColumn inRect:NSMakeRect(x, yy, NSMaxX(dirtyRect)-x, rowheight-1) focused:focused];
                }

                if (it == cursor_it) {
                    [[NSGraphicsContext currentContext] saveGraphicsState];
                    NSRect rect = NSMakeRect(self.frame.origin.x+0.5, yy+0.5, self.frame.size.width-1, rowheight-1);
                    NSBezierPath.defaultLineWidth = 1.f;
                    [NSColor.textColor set];
                    [NSBezierPath strokeRect:rect];
                    [[NSGraphicsContext currentContext] restoreGraphicsState];
                }

                // draw dnd line
                if (dragIdx != -1 && dragIdx == (NSInteger)(idx + i)) {
                    [self drawLineIndicator:dirtyRect yy:yy];
                }

            }
            DdbListviewRow_t next = [self.dataModel nextRow:it];
            [self.dataModel unrefRow:it];
            it = next;
            if (it == (self.dataModel).invalidRow) {
                break; // sanity check, in case groups were not rebuilt yet
            }
        }
        if (it != (self.dataModel).invalidRow) {
            [self.dataModel unrefRow:it];
        }

        // draw album art
        int grp_next_y = grp_y + grp->height;
        [self renderAlbumArtForGroup:grp groupIndex:groupIndex isPinnedGroup:(self.pinnedGroupTitleView.group == grp) nextGroupCoord:grp_next_y yPos:grp_y + title_height viewportY:self.enclosingScrollView.documentVisibleRect.origin.y clipRegion:dirtyRect];

        idx += grp->num_items;
        grp_y += grp->height;
        groupIndex += 1;
    }

    if (cursor_it != (self.dataModel).invalidRow) {
        [self.dataModel unrefRow:cursor_it];
    }

    // dnd line at the end of the list: below the last row, or at the top of an empty list
    if (dragIdx != -1 && dragIdx == [self dragEndInsertPoint]) {
        PlaylistGroup *last = self.groups.lastObject;
        int endY = last ? (int)(last->y + last->height) : 0;
        if (endY >= clip_y - 1 && endY <= clip_y + clip_h + 1) {
            [self drawLineIndicator:dirtyRect yy:endY];
        }
    }
}

- (void)drawRect:(NSRect)dirtyRect {
    [super drawRect:dirtyRect];

    // we always need to draw the list in the entire visible area,
    // so we get the full size from scrollview, and patch the clip rect
    [NSGraphicsContext saveGraphicsState];

    [self drawListView:dirtyRect];

    // draw rows below the real list
    if (_contentSize.height < dirtyRect.origin.y + dirtyRect.size.height) {
        int y = _contentSize.height;
        int ii = (self.dataModel).rowCount+1;
        while (y < dirtyRect.origin.y + dirtyRect.size.height) {
            if (y + rowheight >= dirtyRect.origin.y) {
                NSColor *clr = (NSColor.controlAlternatingRowBackgroundColors)[ii % 2];
                [clr set];
                [NSBezierPath fillRect:NSMakeRect(dirtyRect.origin.x, y, dirtyRect.size.width, rowheight)];
            }
            y += rowheight;
            ii++;
        }
    }

#if 0 // draw random colored overlay, to see what's been repainted
    NSColor *clr = [NSColor colorWithDeviceRed:rand()/(float)RAND_MAX green:rand()/(float)RAND_MAX blue:rand()/(float)RAND_MAX alpha:0.5f];
    [clr set];
    [NSBezierPath fillRect:NSMakeRect(dirtyRect.origin.x, dirtyRect.origin.y, dirtyRect.size.width, dirtyRect.size.height)];
#endif

    [NSGraphicsContext restoreGraphicsState];
}

- (BOOL)isFlipped {
    return YES;
}

#pragma mark - Context menu

- (NSMenu *)menuForEvent:(NSEvent *)event {
    // (not by the button number: it is 0 in the right click which AppKit makes up for the key for context menus)
    BOOL isRightClick = event.type == NSEventTypeRightMouseDown;
    BOOL isControlClick = DdbControlClickOpensContextMenu && event.type == NSEventTypeLeftMouseDown
                          && (event.modifierFlags & NSEventModifierFlagControl);
    if (!isRightClick && !isControlClick) {
        return nil;
    }
    if (isControlClick) {
        // ctrl+click blocks the mouseDown handler, do it now
        [self mouseDown:event];
    }
    return [self.delegate contextMenuForEvent:event forView:self];
}

// The key for context menus opens the menu here: Control+Return on macOS 15 and later, Shift+F10 and the Menu key on Linux
// and Windows. AppKit would open it outside of the list for a row which is scrolled out of view.
- (NSRect)selectionAnchorRect {
    NSRect rect = self.contextMenuAnchorRect;
    NSRect visibleRect = self.visibleRect;
    CGFloat left = fmin (fmax (NSMinX (rect), NSMinX (visibleRect)), NSMaxX (visibleRect));
    CGFloat right = fmin (fmax (NSMaxX (rect), NSMinX (visibleRect)), NSMaxX (visibleRect));
    CGFloat top = fmin (fmax (NSMinY (rect), NSMinY (visibleRect)), NSMaxY (visibleRect));
    CGFloat bottom = fmin (fmax (NSMaxY (rect), NSMinY (visibleRect)), NSMaxY (visibleRect));
    return NSMakeRect (left, top, right - left, bottom - top);
}

- (NSRect)contextMenuAnchorRect {
    [self.dataModel lock];
    int row = self.dataModel.cursor;
    DdbListviewRow_t it = [self.dataModel rowForIndex:row];
    BOOL cursorIsSelected = it != self.dataModel.invalidRow && [self.dataModel rowSelected:it];
    if (it != self.dataModel.invalidRow) {
        [self.dataModel unrefRow:it];
    }
    if (!cursorIsSelected) {
        int idx = 0;
        it = [self.dataModel firstRow];
        while (it != self.dataModel.invalidRow) {
            BOOL selected = [self.dataModel rowSelected:it];
            DdbListviewRow_t next = selected ? self.dataModel.invalidRow : [self.dataModel nextRow:it];
            [self.dataModel unrefRow:it];
            if (selected) {
                row = idx;
            }
            it = next;
            idx++;
        }
    }
    BOOL hasRow = row >= 0 && row < self.dataModel.rowCount;
    [self.dataModel unlock];

    if (!hasRow) {
        NSRect visibleRect = self.visibleRect;
        return NSMakeRect (NSMinX (visibleRect), NSMinY (visibleRect), NSWidth (visibleRect), 0);
    }
    return NSMakeRect (0, [self rowPosForIndex:row], NSWidth (self.bounds), rowheight);
}

#pragma mark - Event handling

- (void)rightMouseDown:(NSEvent *)theEvent {
    [self mouseDown:theEvent];
    [super rightMouseDown:theEvent];
}

- (void)mouseDown:(NSEvent *)event {
    [self.window makeFirstResponder:self];

    // The press before may have had no release here: the context menu takes it. What it left would turn this click into
    // one without Shift when the button is released.
    _dragwait = NO;
    _areaselect = NO;

    [self groupCheck];

    if (!(self.dataModel).rowCount) {
        return;
    }

    PlaylistGroup *grp;
    int grp_index;
    int sel;
    NSPoint convPt = [self convertPoint:event.locationInWindow fromView:nil];
    self.lastpos = convPt;

    if (-1 == [self pickPoint:convPt.y group:&grp groupIndex:&grp_index index:&sel]) {
        [self deselectAll];
        return;
    }

    int cursor = (self.dataModel).cursor;

    if (event.clickCount == 2 && event.buttonNumber == 0) {
        if (sel != -1 && cursor != -1) {
            [self.dataModel activate:cursor];
        }
        return;
    }

    int prev = cursor;
    if (sel != -1) {
        self.dataModel.cursor = sel;
        DdbListviewRow_t it = [self.dataModel rowForIndex:sel];
        if (it) {
            [self drawRow:sel];
            [self.dataModel unrefRow:it];
        }
        if (event.buttonNumber != 0 || !(event.modifierFlags & NSEventModifierFlagShift)) {
            self.shift_sel_anchor = sel;
        }
    }

    // single selection
    if (event.buttonNumber != 0 || !(event.modifierFlags & (DdbCommandModifierFlag|NSEventModifierFlagShift))) {
        [self clickSelection:convPt grp:grp grp_index:grp_index sel:sel dnd:YES button:1];
    }
    else if (event.buttonNumber == 0 && (event.modifierFlags & DdbCommandModifierFlag)) {
        // toggle selection
        if (sel != -1) {
            DdbListviewRow_t it = [self.dataModel rowForIndex:sel];
            if (it != (self.dataModel).invalidRow) {
                [self.dataModel selectRow:it withState:![self.dataModel rowSelected:it]];
                [self drawRow:sel];
                [self.delegate selectionChanged:it];
                [self.dataModel unrefRow:it];
            }
        }
    }
    else if (event.buttonNumber == 0 && (event.modifierFlags & NSEventModifierFlagShift)) {
        // select range
        int sel_cursor = sel;
        if (sel_cursor == -1) {
            int idx = 0;
            for (PlaylistGroup *group in self.groups) {
                if (group == grp) {
                    sel_cursor = idx - 1;
                    break;
                }
                idx += group->num_items;
            }
        }
        int anchor = [self rangeAnchorWithCursor:prev];
        int start = MIN (anchor, sel_cursor);
        int end = MAX (anchor, sel_cursor);
        int idx = 0;
        BOOL selectionDidChange = NO;
        for (DdbListviewRow_t it = (self.dataModel).firstRow; it != (self.dataModel).invalidRow; idx++) {
            if (idx >= start && idx <= end) {
                if (![self.dataModel rowSelected:it]) {
                    [self.dataModel selectRow:it withState:YES];
                    [self drawRow:idx];
                    selectionDidChange = YES;
                }
            }
            else {
                if ([self.dataModel rowSelected:it]) {
                    [self.dataModel selectRow:it withState:NO];
                    [self drawRow:idx];
                    selectionDidChange = YES;
                }
            }
            DdbListviewRow_t next = [self.dataModel nextRow:it];
            [self.dataModel unrefRow:it];
            it = next;
        }
        if (selectionDidChange) {
            // once, not for every row (the delegate posts an event for each call)
            [self.delegate selectionChanged:(self.dataModel).invalidRow];
        }
    }
    cursor = (self.dataModel).cursor;
    if (cursor != -1 && sel == -1) {
        [self drawRow:cursor];
    }
    if (prev != -1 && prev != cursor) {
        [self drawRow:prev];
    }
}

/// Where the range starts which is selected now; the next ranges start there too. Without a cursor it is the first row.
- (int)rangeAnchorWithCursor:(int)cursor {
    if (_shift_sel_anchor == -1) {
        _shift_sel_anchor = MAX (cursor, 0);
    }
    return _shift_sel_anchor;
}

- (void)setPlaylistIdentity:(uintptr_t)playlistIdentity {
    if (_playlistIdentity == playlistIdentity) {
        return;
    }
    self.anchorsOfOtherPlaylists[@(_playlistIdentity)] = @(self.shift_sel_anchor);
    _playlistIdentity = playlistIdentity;
    NSNumber *anchor = self.anchorsOfOtherPlaylists[@(playlistIdentity)];
    self.shift_sel_anchor = anchor != nil ? anchor.intValue : -1;
}

/// The rows may be others after a reload, or the program selected something else meanwhile. The range still starts at the
/// same row if everything from there to the cursor is selected, otherwise the next one starts at the cursor.
- (void)validateRangeAnchor {
    if (_shift_sel_anchor == -1) {
        return;
    }
    int cursor = (self.dataModel).cursor;
    int start = MIN (_shift_sel_anchor, cursor);
    int end = MAX (_shift_sel_anchor, cursor);
    BOOL isSelected = start >= 0 && end < (self.dataModel).rowCount;
    if (isSelected) {
        DdbListviewRow_t it = [self.dataModel rowForIndex:start];
        for (int idx = start; idx <= end; idx++) {
            if (it == (self.dataModel).invalidRow || ![self.dataModel rowSelected:it]) {
                isSelected = NO;
                break;
            }
            DdbListviewRow_t next = [self.dataModel nextRow:it];
            [self.dataModel unrefRow:it];
            it = next;
        }
        if (it != (self.dataModel).invalidRow) {
            [self.dataModel unrefRow:it];
        }
    }
    if (!isSelected) {
        _shift_sel_anchor = -1;
    }
}

- (void)mouseUp:(NSEvent *)event
{
    if (_dragwait) {
        _dragwait = NO;
        PlaylistGroup *grp;
        int grp_index;
        int sel;
        NSPoint convPt = [self convertPoint:event.locationInWindow fromView:nil];
        if (![self pickPoint:convPt.y group:&grp groupIndex:&grp_index index:&sel]) {
            [self selectSingle:sel];
            self.needsDisplay = YES;
        }
        else {
            self.dataModel.cursor = -1;
            DdbListviewRow_t it = (self.dataModel).firstRow;
            int idx = 0;
            BOOL selectionDidChange = NO;
            while (it != (self.dataModel).invalidRow) {
                if ([self.dataModel rowSelected:it]) {
                    [self.dataModel selectRow:it withState:NO];
                    [self drawRow:idx];
                    selectionDidChange = YES;
                }
                DdbListviewRow_t next = [self.dataModel nextRow:it];
                [self.dataModel unrefRow:it];
                it = next;
                idx++;
            }
            if (selectionDidChange) {
                [self.delegate selectionChanged:(self.dataModel).invalidRow];
            }
        }
    }
    else if (_areaselect) {
        _scroll_direction = 0;
        _scroll_pointer_y = -1;
        _areaselect = 0;
    }
}

- (void)mouseDragged:(NSEvent *)event
{
    [self listMouseDragged:event];

    // support automatic scrolling during a drag
    // by calling NSView's autoscroll: method
    [self autoscroll:event];

    // act on the drag as appropriate to the application
}

- (void)listMouseDragged:(NSEvent *)event {
    NSPoint pt = [self convertPoint:event.locationInWindow fromView:nil];
    if (_dragwait) {
        if (fabs (_lastpos.x - pt.x) > 3 || fabs (_lastpos.y - pt.y) > 3) {
            // begin dnd

            // Need playlist identifier and all playlist items when dragging internally,
            // this is represented with the DdbListviewLocalDragDropHolder interface

            ddb_playlist_t *plt = deadbeef->plt_get_curr ();
            PlaylistLocalDragDropHolder *data = [[PlaylistLocalDragDropHolder alloc] initWithSelectedItemsOfPlaylist:plt];

            // Also provide file URLs of local tracks, so that they can be dropped into other apps
            NSArray<NSURL *> *urls = @[];
            ddb_playItem_t **items = NULL;
            ssize_t count = deadbeef->plt_get_selected_items (plt, &items);
            if (count > 0) {
                urls = [DdbPlayItemPasteboardSerializer fileURLsForItems:items count:count];
                for (ssize_t index = 0; index < count; index++) {
                    deadbeef->pl_item_unref (items[index]);
                }
            }
            free (items);
            deadbeef->plt_unref (plt);

            // The drag badge shows the number of pasteboard items,
            // so the playlist items are put into the same pasteboard item as the first URL
            NSMutableArray<id<NSPasteboardWriting>> *objects = [NSMutableArray new];
            if (urls.count > 0) {
                NSPasteboardItem *firstItem = [NSPasteboardItem new];
                [firstItem setData:[data pasteboardPropertyListForType:ddbPlaylistItemsUTIType] forType:ddbPlaylistItemsUTIType];
                [firstItem setString:urls.firstObject.absoluteString forType:NSPasteboardTypeFileURL];
                [objects addObject:firstItem];
                [objects addObjectsFromArray:[urls subarrayWithRange:NSMakeRange(1, urls.count - 1)]];
            }
            else {
                [objects addObject:data];
            }

            NSImage *img = [NSImage imageNamed:NSImageNameMultipleDocuments];
            NSRect frame = NSMakeRect(pt.x - img.size.width/2, pt.y - img.size.height/2, img.size.width, img.size.height);

            // One dragging item per pasteboard item, only the first one has an image
            NSMutableArray<NSDraggingItem *> *draggingItems = [NSMutableArray arrayWithCapacity:objects.count];
            for (id<NSPasteboardWriting> object in objects) {
                NSDraggingItem *draggingItem = [[NSDraggingItem alloc] initWithPasteboardWriter:object];
                [draggingItem setDraggingFrame:frame contents:draggingItems.count == 0 ? img : nil];
                [draggingItems addObject:draggingItem];
            }

            NSDraggingSession *session = [self beginDraggingSessionWithItems:draggingItems event:event source:self];
            session.animatesToStartingPositionsOnCancelOrFail = YES;
            session.draggingFormation = NSDraggingFormationNone;
            _dragwait = NO;

        }
    }
    else if (_areaselect) {
        PlaylistGroup *grp = NULL;
        int grp_index;
        int sel;
        if ([self pickPoint:pt.y group:&grp groupIndex:&grp_index index:&sel] == -1) {
            // past playlist bounds -> set to last track
            if (pt.y < 0) {
                sel = 0;
            }
            else {
                sel = (self.dataModel).rowCount - 1;
            }
        }
        else if (sel == -1) {
            if (grp_index == -1) {
                if (_areaselect_y < pt.y) {
                    // below anchor, take last track in prev group
                    sel = grp->head_idx - 1;
                }
                else if (_areaselect_y > pt.y) {
                    // above, select 1st track in group
                    sel = grp->head_idx;
                }
                else {
                    sel = _shift_sel_anchor;
                }
            }
            else {
                if (_areaselect_y < pt.y) {
                    // below anchor, take last track in group
                    sel = grp->head_idx + grp->num_items - 1;
                }
                else if (_areaselect_y > pt.y) {
                    // above, select 1st track in next group
                    if (grp_index < (int)(self.groups.count-1)) {
                        sel = self.groups[grp_index+1]->head_idx;
                    }
                }
                else {
                    sel = _shift_sel_anchor;
                }
            }
        }
        int prev = (self.dataModel).cursor;
        int anchor = [self rangeAnchorWithCursor:prev];
        if (sel != -1) {
            self.dataModel.cursor = sel;
        }
        {
            // select range of items
            int y = sel;
            int idx = 0;
            if (y == -1) {
                // find group
                [self groupCheck];
                for (PlaylistGroup *group in self.groups) {
                    if (group == grp) {
                        y = idx - 1;
                        break;
                    }
                    idx += group->num_items;
                }
            }
            int start = MIN (y, anchor);
            int end = MAX (y, anchor);

            int nchanged = 0;

            // don't touch anything in process_start/end range
            int process_start = MIN (start, _area_selection_start);
            int process_end = MAX (end, _area_selection_end);
#define NUM_CHANGED_ROWS_BEFORE_FULL_REDRAW 10
            idx=process_start;
            DdbListviewRow_t it = [self.dataModel rowForIndex:idx];
            for (; it && idx <= process_end; idx++) {
                int selected = [self.dataModel rowSelected:it];
                if (idx >= start && idx <= end) {
                    if (!selected) {
                        [self.dataModel selectRow:it withState:YES];
                        nchanged++;
                        if (nchanged < NUM_CHANGED_ROWS_BEFORE_FULL_REDRAW) {
                            [self drawRow:idx];
                            [self.delegate selectionChanged:it];
                        }
                    }
                }
                else if (selected) {
                    [self.dataModel selectRow:it withState:NO];
                    nchanged++;
                    if (nchanged < NUM_CHANGED_ROWS_BEFORE_FULL_REDRAW) {
                        [self drawRow:idx];
                        [self.delegate selectionChanged:it];
                    }
                }
                DdbListviewRow_t next = [self.dataModel nextRow:it];
                [self.dataModel unrefRow:it];
                it = next;
            }
            if (it != (self.dataModel).invalidRow) {
                [self.dataModel unrefRow:it];
            }
            if (nchanged >= NUM_CHANGED_ROWS_BEFORE_FULL_REDRAW) {
                self.needsDisplay = YES;
                [self.delegate selectionChanged:it]; // that means "selection changed a lot, redraw everything
            }
            _area_selection_start = start;
            _area_selection_end = end;
        }
        if (sel != -1 && sel != prev) {
            if (prev != -1) {
                DdbListviewRow_t it = [self.dataModel rowForIndex:prev];
                if (it != (self.dataModel).invalidRow) {
                    [self drawRow:prev];
                    [self.dataModel unrefRow:it];
                }
            }
            DdbListviewRow_t it = [self.dataModel rowForIndex:sel];
            if (it != (self.dataModel).invalidRow) {
                [self drawRow:sel];
                [self.dataModel unrefRow:it];
            }
        }
    }
}

- (void)clickSelection:(NSPoint)pt grp:(PlaylistGroup *)grp grp_index:(int)grp_index sel:(int)sel dnd:(BOOL)dnd button:(int)button {

    _areaselect = 0;
    [self groupCheck];

    // clicked album art column?
    int album_art_column = 0; // FIXME

    NSScrollView *sv = self.enclosingScrollView;
    NSRect vis = sv.documentVisibleRect;

    if (sel == -1 && !album_art_column && (!grp || (pt.y > _grouptitle_height && grp_index >= grp->num_items))) {
        // clicked empty space, deselect everything
        [self deselectAll];
    }
    else if ((sel != -1 && grp && grp_index == -1) || (pt.y <= _grouptitle_height + vis.origin.y && (self.delegate).pinGroups) || album_art_column) {
        // clicked group title, select group
        DdbListviewRow_t it;
        int idx = 0;
        int cnt = -1;
        BOOL selectionDidChange = NO;
        for (it = (self.dataModel).firstRow; it != (self.dataModel).invalidRow; idx++) {
            if (it == grp->head) {
                cnt = grp->num_items;
                cnt = grp->num_items;
            }
            if (cnt > 0) {
                if (![self.dataModel rowSelected:it]) {
                    [self.dataModel selectRow:it withState:YES];
                    [self drawRow:idx];
                    selectionDidChange = YES;
                }
                cnt--;
            }
            else {
                if ([self.dataModel rowSelected:it]) {
                    [self.dataModel selectRow:it withState:NO];
                    [self drawRow:idx];
                    selectionDidChange = YES;
                }
            }
            DdbListviewRow_t next = [self.dataModel nextRow:it];
            [self.dataModel unrefRow:it];
            it = next;
        }
        if (selectionDidChange) {
            [self.delegate selectionChanged:(self.dataModel).invalidRow];
        }
    }
    else {
        // clicked specific item - select, or start drag-n-drop
        DdbListviewRow_t it = [self.dataModel rowForIndex:sel];
        if (it == (self.dataModel).invalidRow || ![self.dataModel rowSelected:it]
            || (!(self.delegate).hasDND && button == 1)) // HACK: don't reset selection by right click in search window
        {
            // reset selection, and set it to single item
            [self selectSingle:sel];
            self.needsDisplay = YES;
            if (dnd) {
                _areaselect = 1;
                _areaselect_y = pt.y;
                _shift_sel_anchor = (self.dataModel).cursor;
            }
        }
        else if (dnd) {
            _dragwait = YES;
        }
        [self.dataModel unrefRow:it];
    }
}

- (void)selectSingle:(int)sel {

    DdbListviewRow_t sel_it = [self.dataModel rowForIndex:sel];
    if (sel_it == (self.dataModel).invalidRow) {
        return;
    }

    [self.dataModel deselectAll];
    [self.dataModel selectRow:sel_it withState:YES];
    [self.dataModel unrefRow:sel_it];

    [self.delegate selectionChanged:(self.dataModel).invalidRow];

    _area_selection_start = sel;
    _area_selection_end = sel;
}

// The insert position after the last item: the number of items, 0 for an empty list.
- (int)dragEndInsertPoint {
    PlaylistGroup *last = self.groups.lastObject;
    if (last == nil) {
        return 0;
    }
    return last->head_idx + last->num_items;
}

- (int)dragInsertPointForYPos:(CGFloat)y {
    [self groupCheck];
    // the first group which has not ended yet at y (the groups do not overlap the way the first match is the same)
    NSUInteger lo = 0;
    NSUInteger hi = self.groups.count;
    while (lo < hi) {
        NSUInteger mid = lo + (hi - lo) / 2;
        PlaylistGroup *g = self.groups[mid];
        if (y < g->y + g->height - rowheight/2) {
            hi = mid;
        }
        else {
            lo = mid + 1;
        }
    }
    if (lo == self.groups.count) {
        // past the last row (or the list is empty): insert at the end
        return [self dragEndInsertPoint];
    }
    PlaylistGroup *grp = self.groups[lo];
    int idx = grp->head_idx;
    int grp_y = grp->y;
    if (y >= grp_y - _grouptitle_height/2) {
        y -= grp_y;
        // over title
        if (y < _grouptitle_height) {
            return idx;
        }
        // within group
        else if (y < _grouptitle_height + grp->num_items * rowheight - rowheight/2) {
            return idx + (int)((y - _grouptitle_height + rowheight/2) / rowheight);
        }
        // just before the next group
        else {
            return idx + grp->num_items;
        }
    }
    return -1;
}

- (int)pickPoint:(CGFloat)y group:(PlaylistGroup **)group groupIndex:(int *)group_idx index:(int *)global_idx {
    [self groupCheck];
    NSUInteger groupIndex = [self groupIndexContainingY:y];
    if (groupIndex == NSNotFound) {
        return -1;
    }
    PlaylistGroup *grp = self.groups[groupIndex];
    int idx = grp->head_idx;
    *group = grp;
    y -= grp->y;
    if (y < _grouptitle_height) {
        *group_idx = -1;
        *global_idx = idx;
    }
    else if (y >= _grouptitle_height + grp->num_items * rowheight) {
        *group_idx = (int)((y - _grouptitle_height) / rowheight);
        *global_idx = -1;
    }
    else {
        *group_idx = (int)((y - _grouptitle_height) / rowheight);
        *global_idx = idx + *group_idx;
    }
    return 0;
}

- (BOOL)acceptsFirstResponder {
    return YES;
}

- (void)keyDown:(NSEvent *)theEvent {
    NSString *eventCharacters = theEvent.charactersIgnoringModifiers;
    unichar keyChar = 0;
    if (eventCharacters.length == 0 )
        return;            // reject dead keys
    if (eventCharacters.length == 1 ) {
        int prev = (self.dataModel).cursor;
        int cursor = prev;

        NSScrollView *sv = self.enclosingScrollView;
        NSRect vis = sv.documentVisibleRect;
        keyChar = [eventCharacters characterAtIndex:0];

        // Caps Lock is a state of the keyboard, not a modifier of the key
        NSEventModifierFlags modifiers = theEvent.modifierFlags & NSEventModifierFlagDeviceIndependentFlagsMask & ~NSEventModifierFlagCapsLock;

        // Enter on the keypad (or fn+Return) has the NumericPad and Function flags, which are not modifiers
        NSEventModifierFlags enterFlags = modifiers;
        if (keyChar == 0x03) {
            enterFlags &= ~(NSEventModifierFlagNumericPad | NSEventModifierFlagFunction);
        }
        if (0 == enterFlags
            && (keyChar == 0x0d || keyChar == 0x03)) { // return or enter key without mods
            [self.dataModel activate:cursor];
            return;
        }

        if (0 == modifiers
            && keyChar == ' ') { // space key without mods
            [self toggleQuickLook];
            return;
        }

        switch (keyChar) {
        case NSDownArrowFunctionKey:
            if (theEvent.modifierFlags & DdbCommandModifierFlag) {
                cursor = self.dataModel.rowCount-1;
            }
            else {
                if (cursor < self.dataModel.rowCount-1) {
                    cursor++;
                }
            }
            break;
        case NSUpArrowFunctionKey:
            if (theEvent.modifierFlags & DdbCommandModifierFlag) {
                cursor = 0;
            }
            else {
                if (cursor > 0) {
                    cursor--;
                }
                else if (cursor < 0 && self.dataModel.rowCount > 0) {
                    cursor = 0;
                }
            }
            break;
        case NSPageDownFunctionKey: {
            [self scrollPoint:NSMakePoint(vis.origin.x, vis.origin.y + vis.size.height - rowheight)];
            break;
        }
        case NSPageUpFunctionKey:
            [self scrollPoint:NSMakePoint(vis.origin.x, vis.origin.y - vis.size.height + rowheight)];
            break;
        case NSHomeFunctionKey:
            [self scrollPoint:NSMakePoint(vis.origin.x, 0)];
            break;
        case NSEndFunctionKey:
            [self scrollPoint:NSMakePoint(vis.origin.x, (self.frame.size.height - sv.contentSize.height))];
            break;
        default:
            [super keyDown:theEvent];
            return;
        }

        if (theEvent.modifierFlags & NSEventModifierFlagShift) {
            if (cursor != prev) {
                self.dataModel.cursor = cursor;
                self.scrollForPos = [self rowPosForIndex:cursor];
                // select all between shift_sel_anchor and deadbeef->pl_get_cursor (ps->iterator)
                int anchor = [self rangeAnchorWithCursor:prev];
                int start = MIN (cursor, anchor);
                int end = MAX (cursor, anchor);

                int nchanged = 0;
                int idx = 0;
                DdbListviewRow_t it;
                for (it = (self.dataModel).firstRow; it != (self.dataModel).invalidRow; idx++) {
                    if (idx >= start && idx <= end) {
                        if (![self.dataModel rowSelected:it]) {
                            [self.dataModel selectRow:it withState:YES];
                            nchanged++;
                            [self drawRow:idx];
                        }
                    }
                    else if ([self.dataModel rowSelected:it]) {
                        [self.dataModel selectRow:it withState:NO];
                        nchanged++;
                        [self drawRow:idx];
                    }
                    DdbListviewRow_t next = [self.dataModel nextRow:it];
                    [self.dataModel unrefRow:it];
                    it = next;
                }
                // the frame of the cursor has moved, also between rows which stay selected
                if (prev != -1) {
                    [self drawRow:prev];
                }
                [self drawRow:cursor];
                if (nchanged > 0) {
                    // once, not for every row (the delegate posts an event for each call)
                    [self.delegate selectionChanged:(self.dataModel).invalidRow];
                }
            }
        }
        else if (prev != cursor) {
            [self setCursor:cursor noscroll:NO];
            _shift_sel_anchor = cursor;
        }
    }
}

- (void)deselectAll {
    DdbListviewRow_t it;
    int idx = 0;
    BOOL selectionDidChange = NO;
    for (it = (self.dataModel).firstRow; it != (self.dataModel).invalidRow; idx++) {
        if ([self.dataModel rowSelected:it]) {
            [self.dataModel selectRow:it withState:NO];
            [self drawRow:idx];
            selectionDidChange = YES;
        }
        DdbListviewRow_t next = [self.dataModel nextRow:it];
        [self.dataModel unrefRow:it];
        it = next;
    }
    if (selectionDidChange) {
        [self.delegate selectionChanged:(self.dataModel).invalidRow];
    }
}

- (BOOL)canPartiallyRedrawWithPrevCursor:(int)prevCursor newCursor:(int)cursor {
    // Special case: if there's only previous and new cursor involved -- redraw only 1 or 2 rows
    int selCount = self.dataModel.selectedCount;
    BOOL result = YES;
    DdbListviewRow_t cursorRow = self.dataModel.invalidRow;

    if (prevCursor != -1) {
        cursorRow = [self.dataModel rowForIndex:prevCursor];
    }

    // More than 1 row to redraw?
    if (selCount > 1
        || (cursorRow != self.dataModel.invalidRow && selCount == 1 && ![self.dataModel rowSelected:cursorRow])) {
        // More than 2 items need to be drawn
        result = NO;
    }

    if (cursorRow != self.dataModel.invalidRow) {
        [self.dataModel unrefRow:cursorRow];
    }

    return result;
}

- (void)setCursor:(int)cursor noscroll:(BOOL)noscroll {
    int prevCursor = self.dataModel.cursor;
    BOOL partialRedraw = [self canPartiallyRedrawWithPrevCursor:prevCursor newCursor:cursor];

    self.dataModel.cursor = cursor;
    self.shift_sel_anchor = -1;

    DdbListviewRow_t row = [self.dataModel rowForIndex:cursor];
    if (row != (self.dataModel).invalidRow && ![self.dataModel rowSelected:row]) {
        [self selectSingle:cursor];
    }
    if (row != (self.dataModel).invalidRow) {
        [self.dataModel unrefRow:row];
    }

    if (!noscroll) {
        self.scrollForPos = [self rowPosForIndex:cursor];
    }

    if (partialRedraw) {
        if (prevCursor != -1) {
            [self drawRow:prevCursor];
        }
        if (cursor != -1) {
            [self drawRow:cursor];
        }
    }
    else {
        self.needsDisplay = YES;
    }

    [self updateQuickLook];
}

/// Center of the cursor row (clamped to the visible area) in screen coordinates
- (NSPoint)quickLookOriginForCursor {
    NSRect vis = self.enclosingScrollView.documentVisibleRect;
    NSPoint point = NSMakePoint (NSMidX (vis), NSMidY (vis));

    PlaylistGroup *grp;
    int even, cursor, group_y;
    NSRect rect;
    if ([self getDrawInfo:self.dataModel.cursor group:&grp isEven:&even cursor:&cursor group_y:&group_y rect:&rect] != -1) {
        point.y = MIN (MAX (NSMidY (rect), NSMinY (vis)), NSMaxY (vis));
    }
    NSRect windowRect = [self convertRect:NSMakeRect (point.x, point.y, 0, 0) toView:nil];
    return [self.window convertRectToScreen:windowRect].origin;
}

- (void)updateQuickLook {
    if (!QuickLookViewController.shared.isVisible) {
        return;
    }
    DdbListviewRow_t row = [self.dataModel rowForIndex:self.dataModel.cursor];
    if (row != self.dataModel.invalidRow) {
        [QuickLookViewController.shared updateWithTrack:(DB_playItem_t *)row zoomOrigin:[self quickLookOriginForCursor]];
        [self.dataModel unrefRow:row];
    }
}

- (void)toggleQuickLook {
    DdbListviewRow_t row = [self.dataModel rowForIndex:self.dataModel.cursor];
    if (row != self.dataModel.invalidRow) {
        [QuickLookViewController.shared toggleForTrack:(DB_playItem_t *)row zoomOrigin:[self quickLookOriginForCursor]];
        [self.dataModel unrefRow:row];
    }
    else if (QuickLookViewController.shared.isVisible) {
        [QuickLookViewController.shared toggleForTrack:NULL zoomOrigin:[self quickLookOriginForCursor]];
    }
}

#pragma mark - Grouping

- (void)freeGroups {
    for (PlaylistGroup *group in self.groups) {
        if (group->head != self.dataModel.invalidRow) {
            [self.dataModel unrefRow:group->head];
        }
    }
    [self.groups removeAllObjects];
    for (NSUInteger i = 0; i < _rowAnchorCount; i++) {
        [self.dataModel unrefRow:_rowAnchors[i]];
    }
    free (_rowAnchors);
    _rowAnchors = NULL;
    _rowAnchorCount = 0;
}

- (void)initGroups {
    self.groups_build_idx = (self.dataModel).modificationIdx;

    [self freeGroups];

    CGSize contentSize = CGSizeZero;

    PlaylistGroup *grp = NULL;

    NSString *str;
    NSString *curr;

    int min_height= 0;
    for (DdbListviewCol_t c = (self.delegate).firstColumn; c != (self.delegate).invalidColumn; c = [self.delegate nextColumn:c]) {
        if ([self.delegate columnMinHeight:c] && [self.delegate columnWidth:c] > min_height) {
            min_height = [self.delegate columnGroupHeight:c];
        }
        contentSize.width += [self.delegate columnWidth:c];
    }

    _grouptitle_height = grouptitleheight;

    deadbeef->pl_lock ();
    NSUInteger anchorCapacity = (NSUInteger)self.dataModel.rowCount / PLAYLIST_ROW_ANCHOR_STEP + 2;
    _rowAnchors = calloc (anchorCapacity, sizeof (DdbListviewRow_t));
    _rowAnchorCount = 0;
    int idx = 0;
    DdbListviewRow_t it = (self.dataModel).firstRow;
    while (it != (self.dataModel).invalidRow) {
        if (idx % PLAYLIST_ROW_ANCHOR_STEP == 0 && _rowAnchorCount < anchorCapacity) {
            [self.dataModel refRow:it];
            _rowAnchors[_rowAnchorCount++] = it;
        }
        curr = [self.delegate rowGroupStr:it];

        if (!curr) {
            _grouptitle_height = 0;
        }

        if (!grp || (!curr && grp->num_items >= BLANK_GROUP_SUBDIVISION) || (curr && [str isNotEqualTo:curr])) {
            str = curr;
            PlaylistGroup *newgroup = [PlaylistGroup new];
            if (grp) {
                if (grp->height - _grouptitle_height < min_height) {
                    grp->height = min_height + _grouptitle_height;
                }
                contentSize.height += grp->height;
            }

            [self.groups addObject:newgroup];

            grp = newgroup;

            grp->head = it;
            grp->head_idx = idx;
            [self.dataModel refRow:it];
            grp->num_items = 0;
            grp->height = _grouptitle_height;
        }
        grp->height += rowheight;
        grp->num_items++;
        DdbListviewRow_t next = [self.dataModel nextRow:it];
        [self.dataModel unrefRow:it];
        it = next;
        idx++;
    }
    deadbeef->pl_unlock ();
    if (it != (self.dataModel).invalidRow) {
        [self.dataModel unrefRow:it];
    }
    if (grp) {
        if (grp->height - _grouptitle_height < min_height) {
            grp->height = min_height + _grouptitle_height;
        }
        contentSize.height += grp->height;
    }

    int32_t groupY = 0;
    for (PlaylistGroup *group in self.groups) {
        group->y = groupY;
        groupY += group->height;
    }

    [self updateContentFrame:contentSize];
}

- (void)groupCheck {
    if ((self.dataModel).modificationIdx != self.groups_build_idx) {
        [self initGroups];
    }
}

- (void)reloadData {
    deadbeef->pl_lock ();
    [self validateRangeAnchor];
    deadbeef->pl_unlock ();
    [self initGroups];
    self.needsDisplay = YES;
}

#pragma mark Group drawing

- (int)getDrawInfo:(int)row group:(PlaylistGroup **)pgrp isEven:(int *)even cursor:(int *)cursor group_y:(int *)group_y rect:(NSRect *)rect {
    [self groupCheck];
    rect->origin.y = 0;

    int totalwidth = 0;
    for (DdbListviewCol_t col = (self.delegate).firstColumn; col != (self.delegate).invalidColumn; col = [self.delegate nextColumn:col]) {
        totalwidth += [self.delegate columnWidth:col];
    }

    NSUInteger groupIndex = [self groupIndexForTrackIndex:row];
    if (groupIndex == NSNotFound) {
        return -1;
    }
    PlaylistGroup *grp = self.groups[groupIndex];
    int idx = grp->head_idx;
    // each group before this one adds its tracks and one more to the stripe counter
    int idx2 = idx + (int)groupIndex;
    int idx_in_group = row - idx;
    *pgrp = grp;
    *even = (idx2 + 1 + idx_in_group) & 1;
    *cursor = (row == (self.dataModel).cursor) ? 1 : 0;
    *group_y = idx_in_group * rowheight;
    rect->origin.x = 0;
    rect->origin.y = grp->y + _grouptitle_height + idx_in_group * rowheight;
    rect->size.width = totalwidth;
    rect->size.height = rowheight;
    return 0;
}

- (void)drawRow:(int)idx {
    PlaylistGroup *grp;
    int even;
    int cursor;
    NSRect rect;
    int group_y;
    if ([self getDrawInfo:idx group:&grp isEven:&even cursor:&cursor group_y:&group_y rect:&rect] == -1) {
        return;
    }

    if (rect.origin.y + rect.size.height <= 0) {
        return;
    }

    if (rect.origin.y > self.bounds.origin.y + self.bounds.size.height) {
        return;
    }

    NSScrollView *sv = self.enclosingScrollView;
    NSRect vis = sv.documentVisibleRect;
    if (NSMaxY (rect) < vis.origin.y || rect.origin.y > NSMaxY (vis)) {
        // the row is not shown: it is painted when it scrolls into view, and invalidating thousands of such
        // rows (selecting or deselecting a long playlist) costs the toolkit time for nothing
        return;
    }
    rect.origin.x = vis.origin.x;
    rect.size.width = vis.size.width;

    self.needsDisplayInRect = rect;
}

- (void)drawGroup:(PlaylistGroup *)group {
    int y = group->y;

    NSScrollView *sv = self.enclosingScrollView;
    NSRect vis = sv.documentVisibleRect;
    NSRect rect = NSMakeRect(vis.origin.x, y, vis.size.width, group->height);
    self.needsDisplayInRect = rect;
}

#pragma mark - Navigation

// returns YES if scroll has occured as result of changing the cursor position
- (BOOL)setScrollForPos:(int)pos {
    NSScrollView *sv = self.enclosingScrollView;
    NSRect vis = sv.documentVisibleRect;
    CGFloat scrollpos = vis.origin.y;
    CGFloat newscroll = scrollpos;

    if (!(self.delegate).pinGroups && pos < scrollpos) {
        newscroll = pos;
    }
    else if ((self.delegate).pinGroups && pos < scrollpos + _grouptitle_height) {
        newscroll = pos - _grouptitle_height;
    }
    else if (pos + rowheight >= scrollpos + vis.size.height) {
        newscroll = pos + rowheight - vis.size.height;
        if (newscroll < 0) {
            newscroll = 0;
        }
    }
    if (scrollpos != newscroll) {
        [self scrollPoint:NSMakePoint(vis.origin.x, newscroll)];
        return YES;
    }
    return NO;
}

- (int)rowPosForIndex:(int)row_idx {
    [self groupCheck];
    NSUInteger groupIndex = [self groupIndexForTrackIndex:row_idx];
    if (groupIndex != NSNotFound) {
        PlaylistGroup *grp = self.groups[groupIndex];
        return grp->y + _grouptitle_height + (row_idx - grp->head_idx) * rowheight;
    }
    // a negative index is before the first group's tracks (the loop of old gave the first group), past the end is the end
    if (row_idx < 0 && self.groups.count > 0) {
        PlaylistGroup *grp = self.groups[0];
        return grp->y + _grouptitle_height + row_idx * rowheight;
    }
    PlaylistGroup *last = self.groups.lastObject;
    return last ? last->y + last->height : 0;
}

- (void)scrollToRowWithIndex:(int)idx {
    if (self.isRestoringVerticalPosition) {
        // the row may be below the end of the view, as high as it is now
        self.rowToShowWhenRestored = idx;
        return;
    }
    int pos = [self rowPosForIndex:idx];
    NSScrollView *sv = self.enclosingScrollView;
    NSRect vis = sv.documentVisibleRect;

    if (pos < vis.origin.y || pos + rowheight >= vis.origin.y + vis.size.height) {
        [self scrollPoint:NSMakePoint(vis.origin.x, pos - vis.size.height/2)];
    }
}

- (void)scrollVerticalPosition:(CGFloat)verticalPosition {
    NSScrollView *sv = self.enclosingScrollView;
    NSRect vis = sv.documentVisibleRect;
    [self scrollPoint:NSMakePoint(vis.origin.x, verticalPosition)];
}

- (void)reloadDataWithVerticalPosition:(CGFloat)verticalPosition {
    self.isRestoringVerticalPosition = YES;
    self.verticalPositionToRestore = verticalPosition;
    self.rowToShowWhenRestored = -1;
    [self reloadData];
    [self restoreVerticalPosition];
}

// The view can't be scrolled beyond the height it has, and it gets the height of new content only from the layout
- (void)restoreVerticalPosition {
    if (!self.isRestoringVerticalPosition) {
        return;
    }
    NSScrollView *sv = self.enclosingScrollView;
    CGFloat visibleHeight = sv.contentSize.height;
    if (visibleHeight <= 1 || NSHeight (self.frame) < _contentSize.height - 1) {
        return;
    }
    // (the playlist may have become shorter)
    CGFloat position = MAX (MIN (self.verticalPositionToRestore, _contentSize.height - visibleHeight), 0);
    [self scrollVerticalPosition:position];
    if (fabs (sv.documentVisibleRect.origin.y - position) > 1) {
        return;
    }
    self.isRestoringVerticalPosition = NO;
    [self updatePinnedGroup];
    if (self.rowToShowWhenRestored != -1) {
        [self scrollToRowWithIndex:self.rowToShowWhenRestored];
    }
}

- (void)layoutChanged {
    if (!self.isRestoringVerticalPosition) {
        return;
    }
    // not from inside of the layout
    weakify(self);
    dispatch_async(dispatch_get_main_queue(), ^{
        strongify(self);
        [self restoreVerticalPosition];
    });
}

- (void)updateContentFrame:(CGSize)size {
    if (!self.widthConstraint) {
        self.widthConstraint = [self.widthAnchor constraintGreaterThanOrEqualToConstant:size.width];
        self.heightConstraint = [self.heightAnchor constraintGreaterThanOrEqualToConstant:size.height];
        self.widthConstraint.priority = NSLayoutPriorityDefaultHigh;
        self.heightConstraint.priority = NSLayoutPriorityDefaultHigh;
        self.widthConstraint.active = YES;
        self.heightConstraint.active = YES;
    }
    else {
        if (_contentSize.width != size.width) {
            self.widthConstraint.constant = size.width;
        }
        if (_contentSize.height != size.height) {
            self.heightConstraint.constant = size.height;
        }
    }

    _contentSize = size;
    [self updatePinnedGroup];
    // (the view may already be high enough for changed content, and keep its size)
    [self layoutChanged];
}

- (void)columnsDidChange {
    CGSize contentSize = _contentSize;
    contentSize.width = 0;
    for (DdbListviewCol_t c = (self.delegate).firstColumn; c != (self.delegate).invalidColumn; c = [self.delegate nextColumn:c]) {
        contentSize.width += [self.delegate columnWidth:c];
    }
}

- (NSInteger)getScrollFocusGroupAndOffset:(CGFloat *)offset {
    if (self.groups.count == 0) {
        *offset = 0;
        return -1;
    }

    NSRect rect = self.enclosingScrollView.documentVisibleRect;
    CGFloat clip_y = rect.origin.y;

    // the first group which starts at or below the top of the visible area, the last group if there is none
    NSUInteger lo = 0;
    NSUInteger hi = self.groups.count;
    while (lo < hi) {
        NSUInteger mid = lo + (hi - lo) / 2;
        if (self.groups[mid]->y >= clip_y) {
            hi = mid;
        }
        else {
            lo = mid + 1;
        }
    }
    NSUInteger groupIndex = lo == self.groups.count ? lo - 1 : lo;
    int grp_y = self.groups[groupIndex]->y;

    *offset = grp_y - clip_y;

    return groupIndex;
}

- (CGFloat)groupPositionAtIndex:(NSInteger)index {
    if (index < 0 || index >= (NSInteger)self.groups.count) {
        return 0;
    }
    return self.groups[index]->y;
}

- (PlaylistGroup *)groupForIndex:(NSInteger)index {
    if (index >= (NSInteger)self.groups.count) {
        return nil;
    }
    return self.groups[index];
}

- (void)invalidateArtworkCacheForRow:(DdbListviewRow_t)row {
    for (PlaylistGroup *group in self.groups) {
        // It's tricky to calculate which group the row belongs to, so reset cache for everything
        // It shouldn't hurt much though
        group->hasCachedImage = NO;
        group->cachedImage = nil;
    }
    self.needsDisplay = YES;
}

- (void)configChanged {
    // TODO: react to events which require to fully rebuild the playlist view data
}

@end

