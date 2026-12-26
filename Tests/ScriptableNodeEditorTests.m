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
#import "FlippedClipView.h"
#import "PropertySheetContentView.h"
#import "PropertySheetViewController.h"
#import "ScriptableNodeEditorViewController.h"
#import "ScriptableTableDataSource.h"
#include "scriptable/scriptable.h"

// The panel with the settings of an item isn't opened here
@implementation FlippedClipView
@end

@implementation PropertySheetContentView
@end

@implementation PropertySheetViewController
- (void)reload {
}
- (void)reset {
}
@end

static int
_isNameAllowed (scriptableItem_t *item, const char *name) {
    return strchr (name, '/') == NULL;
}

static scriptableOverrides_t _callbacks = {
    ._size = sizeof (scriptableOverrides_t),
    .isSubItemNameAllowed = _isNameAllowed,
};

/// Tests what happens to a name which is typed into the list of presets.
@interface ScriptableNodeEditorTests : XCTestCase <ScriptableItemDelegate, ScriptableErrorViewer>

@property (nonatomic) scriptableItem_t *list;
@property (nonatomic) ScriptableTableDataSource *dataSource;
@property (nonatomic) ScriptableNodeEditorViewController *controller;
@property (nonatomic) NSWindow *window;
@property (nonatomic) NSMutableArray<NSString *> *errors; // which error, and the name in the list at this time
@property (nonatomic) NSInteger changes;

@end

@implementation ScriptableNodeEditorTests

- (void)setUp {
    self.list = scriptableItemAlloc ();
    scriptableItemSetOverrides (self.list, &_callbacks);
    scriptableItemFlagsSet (self.list, SCRIPTABLE_FLAG_CAN_RENAME);
    for (NSString *name in @[@"first", @"second"]) {
        scriptableItem_t *item = scriptableItemAlloc ();
        scriptableItemSetPropertyValueForKey (item, name.UTF8String, "name");
        scriptableItemAddSubItem (self.list, item);
    }
    self.errors = [NSMutableArray new];
    self.changes = 0;
    self.dataSource = [ScriptableTableDataSource dataSourceWithScriptable:self.list];
    self.controller = [ScriptableNodeEditorViewController new];
    self.controller.dataSource = self.dataSource;
    self.controller.delegate = self;
    self.controller.errorViewer = self;

    // never shown
    self.window = [[NSWindow alloc] initWithContentRect:NSMakeRect (0, 0, 338, 181)
                                              styleMask:NSWindowStyleMaskTitled
                                                backing:NSBackingStoreBuffered
                                                  defer:YES];
    self.window.releasedWhenClosed = NO;
    self.window.contentView = self.controller.view;
    [self.controller reloadData];
}

- (void)tearDown {
    self.window.contentView = nil;
    self.window = nil;
    self.controller = nil;
    self.dataSource = nil;
    scriptableItemFree (self.list);
    self.list = NULL;
}

- (NSTextField *)fieldOfRow:(NSInteger)row {
    NSTableView *table = [self.controller valueForKey:@"nodeList"];
    NSTableCellView *view = [table viewAtColumn:0 row:row makeIfNecessary:YES];
    return view.textField;
}

- (NSString *)nameOfRow:(NSInteger)row {
    return @(scriptableItemPropertyValueForKey (scriptableItemChildAtIndex (self.list, (unsigned int)row), "name"));
}

/// Types the name and presses Return
- (void)rename:(NSInteger)row to:(NSString *)name {
    NSTableView *table = [self.controller valueForKey:@"nodeList"];
    [table selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO];
    [table editColumn:0 row:row withEvent:nil select:YES];
    NSText *editor = [self fieldOfRow:row].currentEditor;
    XCTAssertNotNil (editor);
    editor.string = name;
    [editor doCommandBySelector:@selector (insertNewline:)];
}

#pragma mark - ScriptableErrorViewer

- (void)addError:(NSString *)error {
    [self.errors addObject:[NSString stringWithFormat:@"%@: %@", error, [self fieldOfRow:0].stringValue]];
    // The window of an alert takes the focus, which ends an editing which goes on
    if (self.errors.count < 5) {
        [self.window makeFirstResponder:nil];
    }
}

- (void)scriptableErrorViewer:(id)sender duplicateNameErrorForItem:(scriptableItem_t *)item {
    [self addError:@"duplicate"];
}

- (void)scriptableErrorViewer:(id)sender invalidNameErrorForItem:(scriptableItem_t *)item {
    [self addError:@"not allowed"];
}

#pragma mark - ScriptableItemDelegate

- (void)scriptableItemDidChange:(scriptableItem_t *)scriptable change:(ScriptableItemChange)change {
    self.changes += 1;
}

#pragma mark -

- (void)test_rename_newName_isSaved {
    [self rename:0 to:@"new"];
    XCTAssertEqualObjects (self.errors, @[]);
    XCTAssertEqualObjects ([self nameOfRow:0], @"new");
    XCTAssertEqual (self.changes, 1);
}

- (void)test_rename_onlyCaseChanged_isSavedWithoutError {
    [self rename:0 to:@"First"];
    XCTAssertEqualObjects (self.errors, @[]);
    XCTAssertEqualObjects ([self nameOfRow:0], @"First");
    XCTAssertEqualObjects ([self fieldOfRow:0].stringValue, @"First");
    XCTAssertEqual (self.changes, 1);
}

- (void)test_rename_nameOfAnotherItem_oneErrorAndOldNameIsShown {
    [self rename:0 to:@"SECOND"];
    XCTAssertEqualObjects (self.errors, @[@"duplicate: first"]);
    XCTAssertEqualObjects ([self nameOfRow:0], @"first");
    XCTAssertEqualObjects ([self fieldOfRow:0].stringValue, @"first");
    XCTAssertEqual (self.changes, 0);
}

- (void)test_rename_nameWhichIsNotAllowed_oneErrorAndOldNameIsShown {
    [self rename:0 to:@"a/b"];
    XCTAssertEqualObjects (self.errors, @[@"not allowed: first"]);
    XCTAssertEqualObjects ([self nameOfRow:0], @"first");
    XCTAssertEqualObjects ([self fieldOfRow:0].stringValue, @"first");
    XCTAssertEqual (self.changes, 0);
}

- (void)test_rename_afterAnError_editingGoesOnWithTheOldName {
    [self rename:0 to:@"second"];
    NSText *editor = [self fieldOfRow:0].currentEditor;
    XCTAssertEqualObjects (editor.string, @"first");
    editor.string = @"third";
    [editor doCommandBySelector:@selector (insertNewline:)];
    XCTAssertEqual (self.errors.count, 1);
    XCTAssertEqualObjects ([self nameOfRow:0], @"third");
}

@end
