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
#import "PlaylistContentView.h"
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

/// What the view asks of its delegate here (it isn't drawn)
@interface PlaylistSelectionTestDelegate : NSObject
@property (nonatomic) int contextMenuCount;
@end

@implementation PlaylistSelectionTestDelegate
- (NSMenu *)contextMenuForEvent:(NSEvent *)event forView:(NSView *)view {
    self.contextMenuCount++;
    return nil; // nothing opens
}
- (DdbListviewCol_t)firstColumn {
    return -1;
}
- (DdbListviewCol_t)invalidColumn {
    return -1;
}
- (BOOL)pinGroups {
    return NO;
}
- (BOOL)hasDND {
    return YES;
}
- (NSString *)rowGroupStr:(DdbListviewRow_t)row {
    return nil;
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

@end
