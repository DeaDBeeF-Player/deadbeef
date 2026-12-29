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
#import "DdbPlatformKeys.h"
#import "PinnedGroupTitleView.h"
#import "PlaylistContentView.h"
#import "PlaylistGroup.h"
#import "QuickLookViewController.h"
#include <deadbeef/deadbeef.h>

extern DB_functions_t *deadbeef;

ddb_undo_interface_t *ddb_undo;

// The panel isn't opened here
@implementation QuickLookViewController
+ (QuickLookViewController *)shared {
    return nil;
}
- (BOOL)isVisible {
    return NO;
}
- (void)toggleForTrack:(DB_playItem_t *)track zoomOrigin:(NSPoint)origin {
}
- (void)updateWithTrack:(DB_playItem_t *)track zoomOrigin:(NSPoint)origin {
}
@end

@interface PlaylistContentView (Tests)
- (int)rowPosForIndex:(int)row;
- (int)dragInsertPointForYPos:(CGFloat)y;
- (void)drawListView:(NSRect)rect;
@property (nonatomic, readonly) NSTextField *toolTipField;
@end

static void
_lock (void) {
}

/// A playlist which only has the selected rows and the cursor. Row references are the indexes plus one.
@interface PlaylistSelectionTestModel : NSObject <DdbListviewDataModelProtocol>
@property (nonatomic, readwrite) int rowCount;
@property (nonatomic) int cursor;
@property (nonatomic) NSMutableIndexSet *selection;
@end

@implementation PlaylistSelectionTestModel

- (instancetype)initWithRowCount:(int)rowCount cursor:(int)cursor {
    self = [super init];
    _rowCount = rowCount;
    _cursor = cursor;
    _selection = [NSMutableIndexSet new];
    if (cursor != -1) {
        [_selection addIndex:(NSUInteger)cursor];
    }
    return self;
}

- (DdbListviewRow_t)firstRow {
    return [self rowForIndex:0];
}
- (DdbListviewRow_t)nextRow:(DdbListviewRow_t)row {
    return [self rowForIndex:(int)row];
}
- (DdbListviewRow_t)invalidRow {
    return 0;
}
- (int)modificationIdx {
    return 1;
}
- (int)selectedCount {
    return (int)self.selection.count;
}
- (void)lock {
}
- (void)unlock {
}
- (void)activate:(int)idx {
}
- (DdbListviewRow_t)rowForIndex:(int)idx {
    return idx >= 0 && idx < self.rowCount ? idx + 1 : 0;
}
- (void)refRow:(DdbListviewRow_t)row {
}
- (void)unrefRow:(DdbListviewRow_t)row {
}
- (void)selectRow:(DdbListviewRow_t)row withState:(BOOL)state {
    if (state) {
        [self.selection addIndex:(NSUInteger)row - 1];
    }
    else {
        [self.selection removeIndex:(NSUInteger)row - 1];
    }
}
- (BOOL)rowSelected:(DdbListviewRow_t)row {
    return [self.selection containsIndex:(NSUInteger)row - 1];
}
- (void)deselectAll {
    [self.selection removeAllIndexes];
}

@end

/// What the view asks of its delegate here
@interface PlaylistSelectionTestDelegate : NSObject
@property (nonatomic) int contextMenuCount;
@property (nonatomic) NSArray<NSArray<NSString *> *> *groupTitles; // of each level, for each row; nil: no grouping
@property (nonatomic) BOOL pinGroups;
@property (nonatomic) int groupArtworkLevel;
@property (nonatomic) int coverColumnWidth; // 0: there are no columns
@property (nonatomic) BOOL coverColumnIsLast;
@property (nonatomic) NSDictionary<NSNumber *, NSString *> *truncatedTexts; // of the rows, in the column without covers
@property (nonatomic) NSMutableArray<NSString *> *drawnTitles;
@property (nonatomic) NSMutableArray<NSString *> *drawnCovers;
@end

@implementation PlaylistSelectionTestDelegate
- (instancetype)init {
    self = [super init];
    _drawnTitles = [NSMutableArray new];
    _drawnCovers = [NSMutableArray new];
    return self;
}
- (int)groupLevelCount {
    return (int)self.groupTitles.count;
}
- (int)subgroupTitlePadding {
    return 10;
}
- (NSString *)rowGroupStr:(DdbListviewRow_t)row level:(int)level {
    return self.groupTitles[level][row - 1];
}
- (DdbListviewCol_t)nextColumn:(DdbListviewCol_t)column {
    return column == 0 ? 1 : -1;
}
- (int)columnWidth:(DdbListviewCol_t)column {
    return [self isAlbumArtColumn:column] ? self.coverColumnWidth : 200;
}
- (BOOL)isAlbumArtColumn:(DdbListviewCol_t)column {
    return column == (self.coverColumnIsLast ? 1 : 0);
}
- (int)columnMinHeight:(DdbListviewCol_t)column {
    return [self isAlbumArtColumn:column];
}
- (int)columnGroupHeight:(DdbListviewCol_t)column {
    return [self columnWidth:column];
}
- (void)drawCell:(NSUInteger)index forRow:(DdbListviewRow_t)row forColumn:(DdbListviewCol_t)column inRect:(NSRect)rect focused:(BOOL)focused {
}
- (NSAttributedString *)truncatedTextOfCell:(NSUInteger)index forRow:(DdbListviewRow_t)row forColumn:(DdbListviewCol_t)column inRect:(NSRect *)rect {
    NSString *text = [self isAlbumArtColumn:column] ? nil : self.truncatedTexts[@(index)];
    return text != nil ? [[NSAttributedString alloc] initWithString:text] : nil;
}
- (void)drawGroupTitle:(DdbListviewRow_t)row level:(int)level inRect:(NSRect)rect {
    [self.drawnTitles addObject:[NSString stringWithFormat:@"%@ x %g...%g y %g", self.groupTitles[level][row - 1], NSMinX (rect), NSMaxX (rect), NSMinY (rect)]];
}
- (void)drawAlbumArtForGroup:(PlaylistGroup *)group inColumn:(DdbListviewCol_t)column isPinnedGroup:(BOOL)pinned nextGroupCoord:(int)nextY xPos:(int)x yPos:(int)y pinnedYPos:(CGFloat)pinnedY width:(int)width height:(int)height {
    [self.drawnCovers addObject:[NSString stringWithFormat:@"row %d %@ y %g height %d", group->head_idx, pinned ? @"pinned" : @"normal", pinned ? pinnedY : y, height]];
}
- (NSMenu *)contextMenuForEvent:(NSEvent *)event forView:(NSView *)view {
    self.contextMenuCount++;
    return nil; // nothing opens
}
- (DdbListviewCol_t)firstColumn {
    return self.coverColumnWidth > 0 ? 0 : -1;
}
- (DdbListviewCol_t)invalidColumn {
    return -1;
}
- (BOOL)hasDND {
    return YES;
}
- (void)selectionChanged:(DdbListviewRow_t)row {
}
- (void)scrollChanged:(CGFloat)position {
}
@end

/// Remembers which parts are to be drawn again
@interface PlaylistRedrawTestView : PlaylistContentView
@property (nonatomic) NSMutableArray<NSValue *> *invalidRects;
@end

@implementation PlaylistRedrawTestView
- (void)setNeedsDisplayInRect:(NSRect)rect {
    [self.invalidRects addObject:[NSValue valueWithRect:rect]];
    [super setNeedsDisplayInRect:rect];
}
- (void)setNeedsDisplay:(BOOL)needsDisplay {
    if (needsDisplay) {
        [self.invalidRects addObject:[NSValue valueWithRect:self.bounds]];
    }
    [super setNeedsDisplay:needsDisplay];
}
@end

/// Tests which rows the mouse and the arrow keys select when Shift is held, and which are drawn again.
@interface PlaylistSelectionTests : XCTestCase

@property (nonatomic) DB_functions_t *originalApi;
@property (nonatomic) PlaylistSelectionTestModel *model;
@property (nonatomic) PlaylistSelectionTestDelegate *delegate;
@property (nonatomic) PlaylistRedrawTestView *view;
@property (nonatomic) NSWindow *window;

@end

@implementation PlaylistSelectionTests

- (void)setUp {
    static DB_functions_t api;
    api.pl_lock = _lock;
    api.pl_unlock = _lock;
    self.originalApi = deadbeef;
    deadbeef = &api;

    self.delegate = [PlaylistSelectionTestDelegate new];
    self.view = [[PlaylistRedrawTestView alloc] initWithFrame:NSMakeRect (0, 0, 300, 400)];
    self.view.delegate = (id<DdbListviewDelegate>)self.delegate;

    // never shown
    self.window = [[NSWindow alloc] initWithContentRect:NSMakeRect (0, 0, 300, 400)
                                              styleMask:NSWindowStyleMaskTitled
                                                backing:NSBackingStoreBuffered
                                                  defer:YES];
    self.window.releasedWhenClosed = NO;
    NSScrollView *scrollView = [[NSScrollView alloc] initWithFrame:NSMakeRect (0, 0, 300, 400)];
    scrollView.documentView = self.view;
    self.window.contentView = scrollView;
    [self showPlaylistWithRowCount:12 cursor:-1];
}

- (void)tearDown {
    [self.view cleanup];
    self.window.contentView = nil;
    self.window = nil;
    self.view = nil;
    self.model = nil;
    deadbeef = self.originalApi;
}

- (void)showPlaylistWithRowCount:(int)rowCount cursor:(int)cursor {
    self.model = [[PlaylistSelectionTestModel alloc] initWithRowCount:rowCount cursor:cursor];
    self.view.dataModel = self.model;
    [self.view reloadData];
}

- (NSEvent *)mouseEvent:(NSEventType)type row:(int)row modifiers:(NSEventModifierFlags)modifiers {
    NSPoint point = NSMakePoint (50, [self.view rowPosForIndex:row] + 5);
    return [NSEvent mouseEventWithType:type
                              location:[self.view convertPoint:point toView:nil]
                         modifierFlags:modifiers
                             timestamp:0
                          windowNumber:self.window.windowNumber
                               context:nil
                           eventNumber:0
                            clickCount:1
                              pressure:1];
}

- (void)click:(int)row modifiers:(NSEventModifierFlags)modifiers {
    [self.view mouseDown:[self mouseEvent:NSEventTypeLeftMouseDown row:row modifiers:modifiers]];
    [self.view mouseUp:[self mouseEvent:NSEventTypeLeftMouseUp row:row modifiers:modifiers]];
}

- (void)click:(int)row {
    [self click:row modifiers:0];
}

- (void)shiftClick:(int)row {
    [self click:row modifiers:NSEventModifierFlagShift];
}

- (void)pressArrow:(unichar)arrow modifiers:(NSEventModifierFlags)modifiers {
    NSString *characters = [NSString stringWithCharacters:&arrow length:1];
    [self.view keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown
                                        location:NSZeroPoint
                                   modifierFlags:modifiers
                                       timestamp:0
                                    windowNumber:self.window.windowNumber
                                         context:nil
                                      characters:characters
                     charactersIgnoringModifiers:characters
                                       isARepeat:NO
                                         keyCode:0]];
}

- (void)assertSelectedFrom:(NSUInteger)first to:(NSUInteger)last cursor:(int)cursor line:(NSUInteger)line {
    NSIndexSet *expected = [NSIndexSet indexSetWithIndexesInRange:NSMakeRange (first, last - first + 1)];
    if (![self.model.selection isEqualToIndexSet:expected]) {
        XCTFail (@"line %d: selected %@", (int)line, self.model.selection);
    }
    if (self.model.cursor != cursor) {
        XCTFail (@"line %d: cursor %d", (int)line, self.model.cursor);
    }
}

#define ASSERT_SELECTED(first, last, cursorRow) [self assertSelectedFrom:first to:last cursor:cursorRow line:__LINE__]

- (void)test_shiftClick_afterClick_selectsFromTheClick {
    [self click:3];
    ASSERT_SELECTED (3, 3, 3);
    [self shiftClick:6];
    ASSERT_SELECTED (3, 6, 6);
}

- (void)test_shiftClick_severalTimes_selectsFromTheClickEachTime {
    [self click:3];
    [self shiftClick:6];
    [self shiftClick:4];
    ASSERT_SELECTED (3, 4, 4);
    [self shiftClick:4];
    ASSERT_SELECTED (3, 4, 4);
    [self shiftClick:1];
    ASSERT_SELECTED (1, 3, 1);
}

- (void)test_shiftArrow_afterShiftClick_selectsFromTheClick {
    [self click:3];
    [self shiftClick:6];
    [self pressArrow:NSDownArrowFunctionKey modifiers:NSEventModifierFlagShift];
    ASSERT_SELECTED (3, 7, 7);
}

- (void)test_shiftClick_afterArrow_selectsFromTheRowOfTheArrow {
    [self click:3];
    [self pressArrow:NSDownArrowFunctionKey modifiers:0];
    ASSERT_SELECTED (4, 4, 4);
    [self pressArrow:NSDownArrowFunctionKey modifiers:NSEventModifierFlagShift];
    [self shiftClick:7];
    ASSERT_SELECTED (4, 7, 7);
}

- (void)test_shiftClick_afterToggle_selectsFromTheToggledRow {
    [self click:1];
    [self click:5 modifiers:DdbCommandModifierFlag];
    [self shiftClick:7];
    ASSERT_SELECTED (5, 7, 7);
}

- (void)test_shiftClick_withoutCursor_selectsFromTheFirstRow {
    [self shiftClick:2];
    ASSERT_SELECTED (0, 2, 2);
    [self shiftClick:4];
    ASSERT_SELECTED (0, 4, 4);
}

- (void)test_shiftClick_inAnotherPlaylist_selectsFromItsCursor {
    [self click:3];
    [self showPlaylistWithRowCount:12 cursor:8];
    [self shiftClick:10];
    ASSERT_SELECTED (8, 10, 10);
    [self shiftClick:7];
    ASSERT_SELECTED (7, 8, 7);
}

- (void)test_shiftArrow_inAnotherPlaylist_selectsFromItsCursor {
    [self click:3];
    [self showPlaylistWithRowCount:12 cursor:8];
    [self pressArrow:NSDownArrowFunctionKey modifiers:NSEventModifierFlagShift];
    ASSERT_SELECTED (8, 9, 9);
}

- (void)test_shiftClick_afterRowsWereRemoved_selectsFromTheCursor {
    [self click:9];
    [self showPlaylistWithRowCount:5 cursor:2];
    [self shiftClick:3];
    ASSERT_SELECTED (2, 3, 3);
}

- (void)test_shiftClick_afterTheProgramMovedTheCursor_selectsFromTheCursor {
    [self click:3];
    [self.view setCursor:8 noscroll:YES];
    [self shiftClick:10];
    ASSERT_SELECTED (8, 10, 10);
}

- (void)test_drag_afterShiftClick_changesNothing {
    [self click:3];
    [self shiftClick:6];
    [self.view mouseDown:[self mouseEvent:NSEventTypeLeftMouseDown row:7 modifiers:NSEventModifierFlagShift]];
    [self.view mouseDragged:[self mouseEvent:NSEventTypeLeftMouseDragged row:9 modifiers:NSEventModifierFlagShift]];
    [self.view mouseUp:[self mouseEvent:NSEventTypeLeftMouseUp row:9 modifiers:NSEventModifierFlagShift]];
    ASSERT_SELECTED (3, 7, 7);
}

- (void)test_drag_afterClick_selectsFromTheClick {
    [self click:3];
    [self shiftClick:6];
    [self.view mouseDown:[self mouseEvent:NSEventTypeLeftMouseDown row:8 modifiers:0]];
    [self.view mouseDragged:[self mouseEvent:NSEventTypeLeftMouseDragged row:10 modifiers:0]];
    [self.view mouseUp:[self mouseEvent:NSEventTypeLeftMouseUp row:10 modifiers:0]];
    ASSERT_SELECTED (8, 10, 10);
    [self shiftClick:9];
    ASSERT_SELECTED (8, 9, 9);
}

// The menu takes the release of the right button, so the view only gets the press
- (void)rightClick:(int)row {
    NSEvent *event = [self mouseEvent:NSEventTypeRightMouseDown row:row modifiers:0];
    [self.view mouseDown:event];
}

- (void)test_shiftClick_afterRightClickOnSelectedRow_selectsTheRange {
    [self click:3];
    [self rightClick:3];
    [self shiftClick:6];
    ASSERT_SELECTED (3, 6, 6);
}

- (void)test_shiftClick_inAnotherPlaylistAfterRightClick_selectsTheRange {
    [self click:3];
    [self rightClick:3];
    [self showPlaylistWithRowCount:12 cursor:8];
    [self shiftClick:10];
    ASSERT_SELECTED (8, 10, 10);
}

- (void)showPlaylist:(PlaylistSelectionTestModel *)playlist {
    self.model = playlist;
    self.view.dataModel = playlist;
    self.view.playlistIdentity = (uintptr_t)playlist;
    [self.view reloadData];
}

- (void)test_shiftClick_backInThePlaylist_selectsFromTheClickMadeThere {
    PlaylistSelectionTestModel *first = [[PlaylistSelectionTestModel alloc] initWithRowCount:12 cursor:-1];
    PlaylistSelectionTestModel *second = [[PlaylistSelectionTestModel alloc] initWithRowCount:12 cursor:8];
    [self showPlaylist:first];
    [self click:3];
    [self shiftClick:7];
    [self showPlaylist:second];
    [self shiftClick:10];
    ASSERT_SELECTED (8, 10, 10);

    [self showPlaylist:first];
    [self shiftClick:7];
    ASSERT_SELECTED (3, 7, 7);
    [self shiftClick:5];
    ASSERT_SELECTED (3, 5, 5);

    [self showPlaylist:second];
    [self shiftClick:9];
    ASSERT_SELECTED (8, 9, 9);
}

- (void)test_shiftClick_afterReloadOfTheSamePlaylist_selectsFromTheClick {
    [self click:3];
    [self shiftClick:7];
    [self.view reloadData];
    [self shiftClick:5];
    ASSERT_SELECTED (3, 5, 5);
}

- (void)test_shiftClick_backInThePlaylistWithAnotherSelection_selectsFromTheCursor {
    PlaylistSelectionTestModel *first = [[PlaylistSelectionTestModel alloc] initWithRowCount:12 cursor:-1];
    PlaylistSelectionTestModel *second = [[PlaylistSelectionTestModel alloc] initWithRowCount:12 cursor:8];
    [self showPlaylist:first];
    [self click:3];
    [self shiftClick:7];
    [self showPlaylist:second];
    // the cursor followed the playback
    [first deselectAll];
    first.cursor = 9;
    [first.selection addIndex:9];

    [self showPlaylist:first];
    [self shiftClick:10];
    ASSERT_SELECTED (9, 10, 10);
}

/// Which rows the action has drawn again
- (NSIndexSet *)rowsDrawnBy:(void (^)(void))action {
    self.view.invalidRects = [NSMutableArray new];
    action ();
    NSMutableIndexSet *rows = [NSMutableIndexSet new];
    for (int row = 0; row < self.model.rowCount; row++) {
        NSPoint middle = NSMakePoint (50, [self.view rowPosForIndex:row] + 5);
        for (NSValue *rect in self.view.invalidRects) {
            if (NSPointInRect (middle, rect.rectValue)) {
                [rows addIndex:(NSUInteger)row];
            }
        }
    }
    self.view.invalidRects = nil;
    return rows;
}

- (NSIndexSet *)rowsDrawnByShiftArrow:(unichar)arrow modifiers:(NSEventModifierFlags)modifiers {
    return [self rowsDrawnBy:^{
        [self pressArrow:arrow modifiers:NSEventModifierFlagShift | modifiers];
    }];
}

// The frame of the cursor is a part of the row, also when the row stays selected
- (void)test_shiftArrow_awayFromTheAnchor_drawsTheRowsOfBothCursors {
    [self click:3];
    NSIndexSet *rows = [self rowsDrawnByShiftArrow:NSDownArrowFunctionKey modifiers:0];
    XCTAssertEqualObjects (rows, [NSIndexSet indexSetWithIndexesInRange:NSMakeRange (3, 2)]);
    rows = [self rowsDrawnByShiftArrow:NSDownArrowFunctionKey modifiers:0];
    XCTAssertEqualObjects (rows, [NSIndexSet indexSetWithIndexesInRange:NSMakeRange (4, 2)]);

    [self click:8];
    rows = [self rowsDrawnByShiftArrow:NSUpArrowFunctionKey modifiers:0];
    XCTAssertEqualObjects (rows, [NSIndexSet indexSetWithIndexesInRange:NSMakeRange (7, 2)]);
}

- (void)test_shiftArrow_backToTheAnchor_drawsTheRowsOfBothCursors {
    [self click:3];
    [self shiftClick:6];
    NSIndexSet *rows = [self rowsDrawnByShiftArrow:NSUpArrowFunctionKey modifiers:0];
    XCTAssertEqualObjects (rows, [NSIndexSet indexSetWithIndexesInRange:NSMakeRange (5, 2)]);
}

- (void)test_shiftArrow_toTheEnds_drawsTheRowOfTheOldCursor {
    [self click:3];
    NSIndexSet *rows = [self rowsDrawnByShiftArrow:NSDownArrowFunctionKey modifiers:DdbCommandModifierFlag];
    XCTAssertEqualObjects (rows, [NSIndexSet indexSetWithIndexesInRange:NSMakeRange (3, 9)]);

    [self click:3];
    rows = [self rowsDrawnByShiftArrow:NSUpArrowFunctionKey modifiers:DdbCommandModifierFlag];
    XCTAssertEqualObjects (rows, [NSIndexSet indexSetWithIndexesInRange:NSMakeRange (0, 4)]);
}

- (void)assertContextMenuBelowRow:(int)row line:(NSUInteger)line {
    NSRect rect = self.view.contextMenuAnchorRect;
    if (NSMinY (rect) != [self.view rowPosForIndex:row] || NSMaxY (rect) != [self.view rowPosForIndex:row + 1]
        || NSWidth (rect) != NSWidth (self.view.bounds))
    {
        XCTFail (@"line %d: %@", (int)line, NSStringFromRect (rect));
    }
}

#define ASSERT_CONTEXT_MENU_BELOW(row) [self assertContextMenuBelowRow:row line:__LINE__]

- (void)test_contextMenuAnchor_severalSelectedRows_isTheRowOfTheCursor {
    [self click:3];
    [self shiftClick:6];
    ASSERT_CONTEXT_MENU_BELOW (6);
    ASSERT_SELECTED (3, 6, 6);
}

- (void)test_contextMenuAnchor_cursorNotSelected_isTheFirstSelectedRow {
    [self click:3];
    [self click:5 modifiers:DdbCommandModifierFlag];
    [self click:8 modifiers:DdbCommandModifierFlag];
    [self click:8 modifiers:DdbCommandModifierFlag];
    XCTAssertEqual (self.model.cursor, 8);
    ASSERT_CONTEXT_MENU_BELOW (3);
}

- (void)test_contextMenuAnchor_nothingSelected_isTheRowOfTheCursor {
    [self click:4];
    [self.model deselectAll];
    ASSERT_CONTEXT_MENU_BELOW (4);
}

- (void)test_contextMenuAnchor_scrolledOut_isStillTheRow {
    [self showPlaylistWithRowCount:500 cursor:2];
    self.view.frame = NSMakeRect (0, 0, 300, 20000);
    [self.view scrollPoint:NSMakePoint (0, 5000)];
    XCTAssertGreaterThan (NSMinY (self.view.visibleRect), [self.view rowPosForIndex:3]);
    ASSERT_CONTEXT_MENU_BELOW (2);
}

- (void)test_contextMenuAnchor_noRows_isTheTopEdge {
    [self showPlaylistWithRowCount:0 cursor:-1];
    NSRect rect = self.view.contextMenuAnchorRect;
    XCTAssertEqual (NSMinY (rect), NSMinY (self.view.visibleRect));
    XCTAssertEqual (NSHeight (rect), 0);
    XCTAssertGreaterThan (NSWidth (rect), 0);
}

// What AppKit does for the system's key for context menus, Control+Return
- (void)test_contextMenuKey_severalSelectedRows_opensTheMenuAndKeepsTheSelection {
    if (@available (macOS 15.0, *)) {
        [self click:3];
        [self shiftClick:6];
        [self.view showContextMenuForSelection:nil];
        XCTAssertEqual (self.delegate.contextMenuCount, 1);
        ASSERT_SELECTED (3, 6, 6);
    }
}

- (void)test_contextMenu_mouseButtons_opensForRightClickAndControlClick {
    [self.view menuForEvent:[self mouseEvent:NSEventTypeLeftMouseDown row:3 modifiers:0]];
    XCTAssertEqual (self.delegate.contextMenuCount, 0);
    [self.view menuForEvent:[self mouseEvent:NSEventTypeRightMouseDown row:3 modifiers:0]];
    XCTAssertEqual (self.delegate.contextMenuCount, 1);
    [self.view menuForEvent:[self mouseEvent:NSEventTypeLeftMouseDown row:3 modifiers:NSEventModifierFlagControl]];
    XCTAssertEqual (self.delegate.contextMenuCount, DdbControlClickOpensContextMenu ? 2 : 1);
}

- (void)test_selectionAnchor_isTheRowOrTheEdgeOfTheList {
    if (@available (macOS 15.0, *)) {
        id<NSViewContentSelectionInfo> view = (id<NSViewContentSelectionInfo>)self.view;
        [self showPlaylistWithRowCount:500 cursor:2];
        XCTAssertTrue (NSEqualRects (view.selectionAnchorRect, self.view.contextMenuAnchorRect));

        self.view.frame = NSMakeRect (0, 0, 300, 20000);
        [self.view scrollPoint:NSMakePoint (0, 5000)];
        NSRect visibleRect = self.view.visibleRect;
        XCTAssertGreaterThan (NSMinY (visibleRect), [self.view rowPosForIndex:3]);
        XCTAssertEqual (NSMinY (view.selectionAnchorRect), NSMinY (visibleRect));
        XCTAssertEqual (NSHeight (view.selectionAnchorRect), 0);

        self.model.cursor = 499;
        [self.model deselectAll];
        XCTAssertLessThan (NSMaxY (visibleRect), [self.view rowPosForIndex:499]);
        XCTAssertEqual (NSMinY (view.selectionAnchorRect), NSMaxY (visibleRect));
        XCTAssertEqual (NSHeight (view.selectionAnchorRect), 0);
    }
}

- (void)test_shiftArrow_withoutCursor_drawsTheFirstRow {
    NSIndexSet *rows = [self rowsDrawnByShiftArrow:NSDownArrowFunctionKey modifiers:0];
    XCTAssertEqualObjects (rows, [NSIndexSet indexSetWithIndex:0]);
}

#pragma mark - Groups on two levels

/// Two artists with two albums each, 12 tracks on every album. A title is 22 high, a row 19:
/// A 0...522 (a1 22...272, a2 272...522), B 522...1044 (b1 544...794, b2 794...1044)
- (void)showNestedPlaylist {
    NSMutableArray<NSString *> *artists = [NSMutableArray new];
    NSMutableArray<NSString *> *albums = [NSMutableArray new];
    for (int row = 0; row < 48; row++) {
        [artists addObject:@[@"A", @"B"][row / 24]];
        [albums addObject:@[@"a1", @"a2", @"b1", @"b2"][row / 12]];
    }
    self.delegate.groupTitles = @[artists, albums];
    [self showPlaylistWithRowCount:48 cursor:-1];
    self.view.frame = NSMakeRect (0, 0, 300, 1044);
}

- (void)scrollTo:(CGFloat)y {
    [self.view scrollPoint:NSMakePoint (0, y)];
    XCTAssertEqual (NSMinY (self.view.visibleRect), y);
    [self.view scrollChanged:self.view.visibleRect];
}

- (void)clickAtY:(CGFloat)y {
    for (NSNumber *type in @[@(NSEventTypeLeftMouseDown), @(NSEventTypeLeftMouseUp)]) {
        NSEvent *event = [NSEvent mouseEventWithType:type.unsignedIntegerValue
                                            location:[self.view convertPoint:NSMakePoint (150, y) toView:nil]
                                       modifierFlags:0
                                           timestamp:0
                                        windowNumber:self.window.windowNumber
                                             context:nil
                                         eventNumber:0
                                          clickCount:1
                                            pressure:1];
        if (type.unsignedIntegerValue == NSEventTypeLeftMouseDown) {
            [self.view mouseDown:event];
        }
        else {
            [self.view mouseUp:event];
        }
    }
}

- (void)assertClickAtY:(CGFloat)y selectsFrom:(NSUInteger)first to:(NSUInteger)last line:(NSUInteger)line {
    [self clickAtY:y];
    NSIndexSet *expected = [NSIndexSet indexSetWithIndexesInRange:NSMakeRange (first, last - first + 1)];
    if (![self.model.selection isEqualToIndexSet:expected]) {
        XCTFail (@"line %d: selected %@", (int)line, self.model.selection);
    }
}

#define ASSERT_CLICK_SELECTS(y, first, last) [self assertClickAtY:y selectsFrom:first to:last line:__LINE__]

/// "first row top...bottom" of each pinned title which shows
- (NSString *)pinnedTitles {
    NSMutableArray<NSString *> *titles = [NSMutableArray new];
    for (PinnedGroupTitleView *view in self.view.subviews) {
        if ([view isKindOfClass:[PinnedGroupTitleView class]] && !view.hidden) {
            [titles addObject:[NSString stringWithFormat:@"%d %g...%g", view.group->head_idx, NSMinY (view.frame), NSMaxY (view.frame)]];
        }
    }
    return [titles componentsJoinedByString:@", "];
}

- (void)drawList:(NSRect)rect {
    [self.delegate.drawnTitles removeAllObjects];
    [self.delegate.drawnCovers removeAllObjects];
    NSImage *image = [[NSImage alloc] initWithSize:NSMakeSize (10, 10)];
    [image lockFocus];
    [self.view drawListView:rect];
    [image unlockFocus];
}

- (void)test_nestedGroups_clickOnATitle_selectsTheGroupOfItsLevel {
    [self showNestedPlaylist];
    ASSERT_CLICK_SELECTS (5, 0, 23);
    ASSERT_CLICK_SELECTS (30, 0, 11);
    ASSERT_CLICK_SELECTS (280, 12, 23);
    ASSERT_CLICK_SELECTS (45, 0, 0);
    [self scrollTo:500];
    ASSERT_CLICK_SELECTS (530, 24, 47);
    ASSERT_CLICK_SELECTS (550, 24, 35);
}

- (void)test_nestedGroups_reloadWithOtherTags_hasTheNewGroups {
    [self showNestedPlaylist];
    NSMutableArray<NSString *> *albums = [self.delegate.groupTitles[1] mutableCopy];
    albums[11] = @"a2";
    self.delegate.groupTitles = @[self.delegate.groupTitles[0], albums];
    [self.view reloadData];
    ASSERT_CLICK_SELECTS (30, 0, 10);
    ASSERT_CLICK_SELECTS (260, 11, 23);
}

- (void)test_nestedGroups_drop_overTitlesIsBeforeTheFirstRow {
    [self showNestedPlaylist];
    XCTAssertEqual ([self.view dragInsertPointForYPos:5], 0);
    XCTAssertEqual ([self.view dragInsertPointForYPos:530], 24);
    XCTAssertEqual ([self.view dragInsertPointForYPos:550], 24);
    XCTAssertEqual ([self.view dragInsertPointForYPos:1040], 48);
}

- (void)test_nestedGroups_pinnedTitles_areBelowEachOtherAndPushedUp {
    self.delegate.pinGroups = YES;
    [self showNestedPlaylist];
    XCTAssertEqualObjects (self.pinnedTitles, @"");
    [self scrollTo:300];
    XCTAssertEqualObjects (self.pinnedTitles, @"0 300...322, 12 322...344");
    // the title of a2 has pushed that of a1 half under that of A
    [self scrollTo:240];
    XCTAssertEqualObjects (self.pinnedTitles, @"0 240...262, 0 262...272");
    // the next artist
    [self scrollTo:510];
    XCTAssertEqualObjects (self.pinnedTitles, @"0 500...522");
    self.delegate.pinGroups = NO;
    [self.view updatePinnedGroup];
    XCTAssertEqualObjects (self.pinnedTitles, @"");
}

- (void)test_nestedGroups_fewerLevelsThanBefore_noPinnedTitleStays {
    self.delegate.pinGroups = YES;
    [self showNestedPlaylist];
    [self scrollTo:300];
    self.delegate.groupTitles = @[self.delegate.groupTitles[0]];
    [self.view reloadData];
    XCTAssertEqualObjects (self.pinnedTitles, @"0 300...322");
    self.delegate.groupTitles = nil;
    [self.view reloadData];
    XCTAssertEqualObjects (self.pinnedTitles, @"");
}

- (void)test_nestedGroups_clickOnAPinnedTitle_selectsTheGroupOfItsLevel {
    self.delegate.pinGroups = YES;
    [self showNestedPlaylist];
    [self scrollTo:300];
    ASSERT_CLICK_SELECTS (305, 0, 23);
    ASSERT_CLICK_SELECTS (330, 12, 23);
    ASSERT_CLICK_SELECTS (350, 14, 14);
}

- (void)test_nestedGroups_cursorAboveTheVisiblePart_showsBelowThePinnedTitles {
    self.delegate.pinGroups = YES;
    [self showNestedPlaylist];
    [self scrollTo:644];
    [self.view setCursor:25 noscroll:NO];
    XCTAssertEqual ([self.view rowPosForIndex:25], 585);
    XCTAssertEqual (NSMinY (self.view.visibleRect), 585 - 44);
}

- (void)test_nestedGroups_pageKeys_leaveNoRowUnderThePinnedTitles {
    CGFloat page = NSHeight (self.view.visibleRect) - 19;
    [self showNestedPlaylist];
    [self pressArrow:NSPageDownFunctionKey modifiers:0];
    XCTAssertEqual (NSMinY (self.view.visibleRect), page);
    [self scrollTo:0];
    self.delegate.pinGroups = YES;
    [self pressArrow:NSPageDownFunctionKey modifiers:0];
    XCTAssertEqual (NSMinY (self.view.visibleRect), page - 22);
}

- (void)test_nestedGroups_withoutCovers_titlesAreIndented {
    [self showNestedPlaylist];
    [self drawList:NSMakeRect (0, 0, 300, 300)];
    XCTAssertEqualObjects (self.delegate.drawnTitles, (@[@"A x 0...300 y 0", @"a1 x 10...300 y 22", @"a2 x 10...300 y 272"]));
    // only what shows
    [self drawList:NSMakeRect (0, 560, 300, 100)];
    XCTAssertEqualObjects (self.delegate.drawnTitles, (@[@"b1 x 10...300 y 544"]));
}

- (void)test_nestedGroups_coversOfTheOuterLevel_titlesAreBesideThem {
    self.delegate.coverColumnWidth = 80;
    [self showNestedPlaylist];
    [self drawList:NSMakeRect (0, 0, 300, 100)];
    XCTAssertEqualObjects (self.delegate.drawnTitles, (@[@"A x 0...300 y 0", @"a1 x 80...300 y 22"]));
    XCTAssertEqualObjects (self.delegate.drawnCovers, (@[@"row 0 normal y 22 height 500"]));

    self.delegate.coverColumnIsLast = YES;
    [self.view reloadData];
    [self drawList:NSMakeRect (0, 0, 300, 100)];
    XCTAssertEqualObjects (self.delegate.drawnTitles, (@[@"A x 0...300 y 0", @"a1 x 10...200 y 22"]));
}

- (void)test_nestedGroups_coversOfTheInnerLevel_titlesAreAboveThem {
    self.delegate.coverColumnWidth = 80;
    self.delegate.groupArtworkLevel = 1;
    [self showNestedPlaylist];
    [self drawList:NSMakeRect (0, 0, 300, 300)];
    XCTAssertEqualObjects (self.delegate.drawnTitles, (@[@"A x 0...300 y 0", @"a1 x 10...300 y 22", @"a2 x 10...300 y 272"]));
    XCTAssertEqualObjects (self.delegate.drawnCovers, (@[@"row 0 normal y 44 height 228", @"row 12 normal y 294 height 228"]));
}

- (void)test_nestedGroups_pinnedCover_isBelowTheTitlesDownToItsLevel {
    self.delegate.coverColumnWidth = 80;
    self.delegate.pinGroups = YES;
    [self showNestedPlaylist];
    [self scrollTo:300];
    [self drawList:NSMakeRect (0, 300, 300, 100)];
    XCTAssertEqualObjects (self.delegate.drawnCovers, (@[@"row 0 pinned y 322 height 500"]));

    self.delegate.groupArtworkLevel = 1;
    [self.view reloadData];
    [self drawList:NSMakeRect (0, 300, 300, 100)];
    XCTAssertEqualObjects (self.delegate.drawnCovers, (@[@"row 12 pinned y 344 height 228"]));
}

- (void)test_nestedGroups_showRowUnderThePinnedTitles_scrolls {
    self.delegate.pinGroups = YES;
    [self showNestedPlaylist];
    [self scrollTo:300];
    XCTAssertEqual ([self.view rowPosForIndex:13], 313);
    [self.view scrollToRowWithIndex:13];
    XCTAssertEqual (NSMinY (self.view.visibleRect), round (313 - NSHeight (self.view.visibleRect) / 2));
    // below the titles it shows already
    [self scrollTo:300];
    [self.view scrollToRowWithIndex:16];
    XCTAssertEqual (NSMinY (self.view.visibleRect), 300);
}

#pragma mark - Empty space below short groups

/// A and B have one track, and a cover which is higher; C has 20 tracks.
/// A 0...102 (its row 22...41), B 102...204 (its row 124...143), C 204...606
- (void)showPlaylistWithShortGroups {
    NSMutableArray<NSString *> *titles = [@[@"A", @"B"] mutableCopy];
    while (titles.count < 22) {
        [titles addObject:@"C"];
    }
    self.delegate.groupTitles = @[titles];
    self.delegate.coverColumnWidth = 80;
    [self showPlaylistWithRowCount:22 cursor:-1];
    self.view.frame = NSMakeRect (0, 0, 300, 606);
}

- (void)test_dragSelectionUpToTheEmptySpaceOfAGroup_selectsFromTheNextGroup {
    [self showPlaylistWithShortGroups];
    NSEvent *(^event) (NSEventType, CGFloat) = ^(NSEventType type, CGFloat y) {
        return [NSEvent mouseEventWithType:type
                                  location:[self.view convertPoint:NSMakePoint (150, y) toView:nil]
                             modifierFlags:0
                                 timestamp:0
                              windowNumber:self.window.windowNumber
                                   context:nil
                               eventNumber:0
                                clickCount:1
                                  pressure:1];
    };
    [self.view mouseDown:event (NSEventTypeLeftMouseDown, 230)];
    [self.view mouseDragged:event (NSEventTypeLeftMouseDragged, 60)];
    XCTAssertEqualObjects (self.model.selection, [NSIndexSet indexSetWithIndexesInRange:NSMakeRange (1, 2)]);
    [self.view mouseUp:event (NSEventTypeLeftMouseUp, 60)];
}

- (void)test_clickOnAPinnedTitleOverEmptySpace_selectsTheGroup {
    self.delegate.pinGroups = YES;
    [self showPlaylistWithShortGroups];
    [self scrollTo:50];
    ASSERT_CLICK_SELECTS (60, 0, 0);
}

- (void)movePointerToX:(CGFloat)x y:(CGFloat)y {
    [self.view mouseMoved:[NSEvent mouseEventWithType:NSEventTypeMouseMoved
                                             location:[self.view convertPoint:NSMakePoint (x, y) toView:nil]
                                        modifierFlags:0
                                            timestamp:0
                                         windowNumber:self.window.windowNumber
                                              context:nil
                                          eventNumber:0
                                           clickCount:0
                                             pressure:0]];
}

- (NSString *)toolTipText {
    NSTextField *field = self.view.toolTipField;
    return field == nil || field.hidden ? nil : field.stringValue;
}

- (void)test_toolTip_overATruncatedCell_hasItsText {
    self.delegate.coverColumnWidth = 80; // the column with text is from 80 to 280
    self.delegate.truncatedTexts = @{@1: @"Long", @2: @"Longer"};
    [self showPlaylistWithRowCount:3 cursor:-1];

    [self movePointerToX:100 y:[self.view rowPosForIndex:0] + 5];
    XCTAssertNil (self.toolTipText); // its text fits
    [self movePointerToX:100 y:[self.view rowPosForIndex:1] + 5];
    XCTAssertEqualObjects (self.toolTipText, @"Long");
    XCTAssertEqual (NSMidX (self.view.toolTipField.frame), 180); // over the cell
    XCTAssertEqual (NSMinY (self.view.toolTipField.frame), [self.view rowPosForIndex:1]);
    [self movePointerToX:100 y:[self.view rowPosForIndex:2] + 5];
    XCTAssertEqualObjects (self.toolTipText, @"Longer");
    XCTAssertEqual (NSMinY (self.view.toolTipField.frame), [self.view rowPosForIndex:2]);
    [self movePointerToX:79 y:[self.view rowPosForIndex:2] + 5];
    XCTAssertNil (self.toolTipText); // the other column
    [self movePointerToX:279 y:[self.view rowPosForIndex:2] + 5];
    XCTAssertEqualObjects (self.toolTipText, @"Longer");
    [self movePointerToX:281 y:[self.view rowPosForIndex:2] + 5];
    XCTAssertNil (self.toolTipText); // right of the columns
    [self movePointerToX:100 y:[self.view rowPosForIndex:2] + 5];
    [self movePointerToX:100 y:[self.view rowPosForIndex:3] + 5];
    XCTAssertNil (self.toolTipText); // below the last row
}

- (void)test_toolTip_overAGroupTitle_isNotThatOfARow {
    self.delegate.groupTitles = @[@[@"A", @"A"]];
    self.delegate.coverColumnWidth = 80;
    self.delegate.truncatedTexts = @{@0: @"Long", @1: @"Longer"};
    [self showPlaylistWithRowCount:2 cursor:-1];
    CGFloat firstRowY = [self.view rowPosForIndex:0];
    XCTAssertGreaterThan (firstRowY, 0);

    [self movePointerToX:100 y:firstRowY + 5];
    XCTAssertEqualObjects (self.toolTipText, @"Long");
    [self movePointerToX:100 y:firstRowY - 5];
    XCTAssertNil (self.toolTipText);
}

- (void)test_dropWithoutGroups_lowerHalfOfTheHundredthRow_isAfterIt {
    [self showPlaylistWithRowCount:260 cursor:-1];
    XCTAssertEqual ([self.view dragInsertPointForYPos:1885], 99);
    XCTAssertEqual ([self.view dragInsertPointForYPos:1895], 100);
    XCTAssertEqual ([self.view dragInsertPointForYPos:1905], 100);
}

@end
