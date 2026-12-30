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
#import "EditMultipleValuesWindowController.h"
#import "TrackPropertiesListViewController.h"
#import "TrackPropertiesMultipleFieldsTableData.h"
#import "TrackPropertiesSingleLineFormatter.h"
#include <objc/runtime.h>

@interface TrackPropertiesListViewController (Tests) <NSTableViewDataSource, NSMenuDelegate, EditMultipleValuesWindowControllerDelegate>

@property (nonatomic) NSTableView *tableView;
@property (nonatomic) EditMultipleValuesWindowController *editMultipleValuesWindowController;
@property (nonatomic) TrackPropertiesMultipleFieldsTableData *multipleFieldsTableData;

- (IBAction)editInPlaceAction:(id)sender;
- (IBAction)delete:(id)sender;
- (IBAction)editCropAction:(id)sender;

@end

/// Edits the cells of the table in place, the way the window does it, with values which are not of real tracks
@interface TrackPropertiesListTests : XCTestCase <TrackPropertiesListViewControllerDelegate>

@property (nonatomic) NSWindow *window;
@property (nonatomic) TrackPropertiesListViewController *list;
/// Whether there was something to apply, each time the list told of a change
@property (nonatomic) NSMutableArray<NSNumber *> *toldStates;

@end

@implementation TrackPropertiesListTests

- (void)setUp {
    self.list = [TrackPropertiesListViewController new];
    self.window = [[NSWindow alloc] initWithContentRect:NSMakeRect (0, 0, 500, 200) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
    self.window.releasedWhenClosed = NO;
    self.list.view.frame = self.window.contentView.bounds;
    [self.window.contentView addSubview:self.list.view];
    [self.list loadFromPlaylist:NULL context:DDB_ACTION_CTX_SELECTION flags:TrackPropertiesListFlagMetadata | TrackPropertiesListFlagEditable];

    [self addItemWithKey:@"artist" values:@[@"First", @"Second", @"First"]];
    [self addItemWithKey:@"album" values:@[@"Same", @"Same", @"Same"]];
    [self.list.tableView reloadData];
}

- (void)tearDown {
    [self.window close];
}

- (void)addItemWithKey:(NSString *)key values:(NSArray<NSString *> *)values {
    TrackPropertiesListItem *item = [TrackPropertiesListItem new];
    item.title = key;
    item.key = key;
    item.values = [values mutableCopy];
    [self.list.store addObject:item];
}

- (NSText *)editRow:(NSInteger)row {
    [self.list.tableView selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO];
    [self.list editInPlaceAction:nil];
    NSText *editor = self.list.tableView.currentEditor;
    XCTAssertNotNil (editor);
    return editor;
}

- (void)typeText:(NSString *)text {
    NSTextView *editor = (NSTextView *)self.list.tableView.currentEditor;
    [editor insertText:text replacementRange:NSMakeRange (0, editor.string.length)];
}

- (void)endEditingWithCommand:(SEL)command {
    [(NSTextView *)self.list.tableView.currentEditor doCommandBySelector:command];
}

- (NSString *)shownTextOfRow:(NSInteger)row {
    NSTableView *table = self.list.tableView;
    return [table preparedCellAtColumn:1 row:row].stringValue;
}

- (void)assertDifferingValuesAreKept {
    NSArray *expected = @[@"First", @"Second", @"First"];
    XCTAssertEqualObjects (self.list.store[0].values, expected);
    XCTAssertFalse (self.list.isModified);
    XCTAssertTrue ([[self shownTextOfRow:0] hasSuffix:@"First; Second"]);
    XCTAssertGreaterThan ([self shownTextOfRow:0].length, @"First; Second".length);
}

- (void)test_editDifferingValues_startsEmpty {
    XCTAssertEqualObjects ([self editRow:0].string, @"");
}

- (void)test_editDifferingValues_endedWithReturn_keepsValues {
    [self editRow:0];
    [self endEditingWithCommand:@selector (insertNewline:)];
    [self assertDifferingValuesAreKept];
}

- (void)test_editDifferingValues_endedWithTab_keepsValues {
    [self editRow:0];
    [self endEditingWithCommand:@selector (insertTab:)];
    [self assertDifferingValuesAreKept];
}

- (void)test_editDifferingValues_endedByLosingFocus_keepsValues {
    [self editRow:0];
    [self.window makeFirstResponder:self.list.tableView];
    [self assertDifferingValuesAreKept];
}

- (void)test_editDifferingValues_cancelled_keepsValues {
    [self editRow:0];
    [self typeText:@"Typed"];
    [self endEditingWithCommand:@selector (cancelOperation:)];
    XCTAssertEqual (self.list.tableView.editedRow, -1);
    [self assertDifferingValuesAreKept];
}

- (void)test_editDifferingValues_typedAndDeleted_keepsValues {
    [self editRow:0];
    [self typeText:@"Typed"];
    [self typeText:@""];
    [self endEditingWithCommand:@selector (insertNewline:)];
    [self assertDifferingValuesAreKept];
}

- (void)test_editDifferingValues_typedText_isSetForAllTracks {
    [self editRow:0];
    [self typeText:@"Typed"];
    [self endEditingWithCommand:@selector (insertNewline:)];
    NSArray *expected = @[@"Typed", @"Typed", @"Typed"];
    XCTAssertEqualObjects (self.list.store[0].values, expected);
    XCTAssertTrue (self.list.isModified);
    XCTAssertEqualObjects ([self shownTextOfRow:0], @"Typed");
}

- (void)test_setShownTextOfDifferingValues_keepsValues {
    NSTableView *table = self.list.tableView;
    [self.list tableView:table setObjectValue:[self shownTextOfRow:0] forTableColumn:table.tableColumns[1] row:0];
    [self assertDifferingValuesAreKept];
}

- (void)test_editSameValue_startsWithValue_unchangedIsNotModified {
    XCTAssertEqualObjects ([self editRow:1].string, @"Same");
    [self endEditingWithCommand:@selector (insertNewline:)];
    NSArray *expected = @[@"Same", @"Same", @"Same"];
    XCTAssertEqualObjects (self.list.store[1].values, expected);
    XCTAssertFalse (self.list.isModified);
}

- (void)test_editSameValue_cleared_isEmptyForAllTracks {
    [self editRow:1];
    [self typeText:@""];
    [self endEditingWithCommand:@selector (insertNewline:)];
    NSArray *expected = @[@"", @"", @""];
    XCTAssertEqualObjects (self.list.store[1].values, expected);
    XCTAssertTrue (self.list.isModified);
}

#pragma mark - What the window is told, for its Apply button

- (void)trackPropertiesListViewControllerDidChangeModified:(TrackPropertiesListViewController *)viewController {
    [self.toldStates addObject:@(viewController.isModified || viewController.hasTypedText)];
}

/// Types a text and ends the edit, as a click on the Apply button does on Windows
- (void)typeTextAndLoseFocus:(NSString *)text {
    [self editRow:1];
    [self typeText:text];
    self.toldStates = [NSMutableArray new];
    self.list.delegate = self;
    [self.window makeFirstResponder:self.list.tableView];
}

// A button which is disabled for a moment loses the click which has ended the edit
- (void)test_typedText_editEnds_thereIsAlwaysSomethingToApply {
    [self typeTextAndLoseFocus:@"Typed"];
    XCTAssertGreaterThan (self.toldStates.count, 0);
    XCTAssertFalse ([self.toldStates containsObject:@NO]);
    XCTAssertTrue (self.list.isModified);
}

- (void)test_typedTextIsTheOldValue_editEnds_nothingToApplyAfterwards {
    [self typeTextAndLoseFocus:@"Same"];
    NSDate *end = [NSDate dateWithTimeIntervalSinceNow:5];
    while (self.toldStates.count == 0 && end.timeIntervalSinceNow > 0) {
        [NSRunLoop.currentRunLoop runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.01]];
    }
    XCTAssertEqualObjects (self.toldStates.lastObject, @NO);
}

#pragma mark - The "Edit" dialog

/// Ends the "Edit" dialog with OK. The dialog isn't opened with the menu action, because that needs real tracks.
- (void)endDialogForRow:(NSInteger)row tab:(NSString *)tab text:(NSString *)text fields:(NSArray<NSString *> *)fields {
    [self.list.tableView selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO];
    EditMultipleValuesWindowController *dialog = [EditMultipleValuesWindowController new];
    (void)dialog.window;
    dialog.multiValueSingle.string = text;
    [dialog.multiValueTabView selectTabViewItemWithIdentifier:tab];
    self.list.editMultipleValuesWindowController = dialog;
    self.list.multipleFieldsTableData = [TrackPropertiesMultipleFieldsTableData new];
    self.list.multipleFieldsTableData.fields = [fields mutableCopy];
    [self.list editMultipleValuedDidEndWithResponse:NSModalResponseOK];
}

- (void)test_dialogForDifferingValues_nothingTyped_keepsValues {
    [self endDialogForRow:0 tab:@"singleValue" text:@"" fields:@[@"First", @"Second", @"First"]];
    [self assertDifferingValuesAreKept];
}

- (void)test_dialogForDifferingValues_typedText_isSetForAllTracks {
    [self endDialogForRow:0 tab:@"singleValue" text:@"Typed" fields:@[@"First", @"Second", @"First"]];
    NSArray *expected = @[@"Typed", @"Typed", @"Typed"];
    XCTAssertEqualObjects (self.list.store[0].values, expected);
    XCTAssertTrue (self.list.isModified);
}

- (void)test_dialogForSameValue_cleared_isEmptyForAllTracks {
    [self endDialogForRow:1 tab:@"singleValue" text:@"" fields:@[@"Same", @"Same", @"Same"]];
    NSArray *expected = @[@"", @"", @""];
    XCTAssertEqualObjects (self.list.store[1].values, expected);
    XCTAssertTrue (self.list.isModified);
}

- (void)test_dialogForSameValue_unchanged_isNotModified {
    NSArray *values = @[@"Same", @"Same", @"Same"];
    [self endDialogForRow:1 tab:@"singleValue" text:@"Same" fields:values];
    XCTAssertEqualObjects (self.list.store[1].values, values);
    XCTAssertFalse (self.list.isModified);
}

- (void)test_dialogWithIndividualValues_unchanged_isNotModified {
    [self endDialogForRow:0 tab:@"individualValues" text:@"" fields:@[@"First", @"Second", @"First"]];
    [self assertDifferingValuesAreKept];
}

- (void)test_dialog_unchanged_keepsEarlierModification {
    self.list.isModified = YES;
    [self endDialogForRow:0 tab:@"individualValues" text:@"" fields:@[@"First", @"Second", @"First"]];
    XCTAssertTrue (self.list.isModified);
}

- (void)test_dialogWithIndividualValues_setsThem {
    NSArray *fields = @[@"First", @"", @"Third"];
    [self endDialogForRow:0 tab:@"individualValues" text:@"" fields:fields];
    XCTAssertEqualObjects (self.list.store[0].values, fields);
    XCTAssertTrue (self.list.isModified);
}

#pragma mark - Shown text

- (NSString *)shownTextForValue:(NSString *)value {
    return [[TrackPropertiesSingleLineFormatter new] stringForObjectValue:value];
}

- (void)test_shownText_startsWithLineBreak_isOnlyTheMark {
    XCTAssertEqualObjects ([self shownTextForValue:@"\nSecond line"], @" (…)");
}

- (void)test_shownText_severalLines_isTheWholeFirstLine {
    XCTAssertEqualObjects ([self shownTextForValue:@"line 1\nline 2"], @"line 1 (…)");
    XCTAssertEqualObjects ([self shownTextForValue:@"line 1\r\nline 2"], @"line 1 (…)");
}

- (void)test_shownText_longValue_has500Characters {
    NSString *text = [@"" stringByPaddingToLength:500 withString:@"0123456789" startingAtIndex:0];
    XCTAssertEqualObjects ([self shownTextForValue:text], text);
    XCTAssertEqualObjects ([self shownTextForValue:[text stringByAppendingString:@"0"]], [text stringByAppendingString:@" (…)"]);
}

- (void)test_shownText_longValue_isNotCutInsideOfComposedCharacter {
    NSString *text = [@"" stringByPaddingToLength:498 withString:@"0123456789" startingAtIndex:0];
    NSString *value = [text stringByAppendingString:@"👩‍🚀 and more"];
    XCTAssertEqualObjects ([self shownTextForValue:value], [text stringByAppendingString:@" (…)"]);
}

#pragma mark -

- (void)test_removeDifferingValues_isEmptyForAllTracks {
    [self.list.tableView selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];
    [self.list delete:nil];
    NSArray *expected = @[@"", @"", @""];
    XCTAssertEqualObjects (self.list.store[0].values, expected);
    XCTAssertTrue (self.list.isModified);
}

#pragma mark - Crop

/// The "Crop" item of the context menu, as it is when the menu opens
- (NSMenuItem *)updatedCropItem {
    NSMenu *menu = self.list.tableView.menu;
    [self.list menuNeedsUpdate:menu];
    for (NSMenuItem *item in menu.itemArray) {
        // (sel_isEqual, not ==: see TrackPropertiesListViewController.m)
        if (item.action != NULL && sel_isEqual (item.action, @selector (editCropAction:))) {
            return item;
        }
    }
    XCTFail (@"no Crop item");
    return nil;
}

- (void)test_cropItem_noSelection_isDisabled {
    XCTAssertFalse ([self updatedCropItem].enabled);
}

- (void)test_cropItem_selection_isEnabled {
    [self.list.tableView selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];
    XCTAssertTrue ([self updatedCropItem].enabled);
}

- (void)test_crop_noSelection_keepsAllValues {
    [self.list editCropAction:nil];
    NSArray *expected = @[@"Same", @"Same", @"Same"];
    XCTAssertEqualObjects (self.list.store[1].values, expected);
    [self assertDifferingValuesAreKept];
}

- (void)test_crop_selection_emptiesTheOtherFields {
    [self.list.tableView selectRowIndexes:[NSIndexSet indexSetWithIndex:1] byExtendingSelection:NO];
    [self.list editCropAction:nil];
    NSArray *emptied = @[@"", @"", @""];
    NSArray *kept = @[@"Same", @"Same", @"Same"];
    XCTAssertEqualObjects (self.list.store[0].values, emptied);
    XCTAssertEqualObjects (self.list.store[1].values, kept);
    XCTAssertTrue (self.list.isModified);
}

@end
