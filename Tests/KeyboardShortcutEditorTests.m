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
#import "KeyboardShortcutEditorViewController.h"
#import "KeyboardShortcutManager.h"
#import "KeyboardShortcutManager+ViewController.h"

static int
_do_nothing (DB_plugin_action_t *action, ddb_action_context_t context) {
    return 0;
}

static DB_plugin_action_t _muteAction = { .name = "toggle_mute", .title = "Playback/Toggle Mute", .flags = DB_ACTION_COMMON, .callback2 = _do_nothing };

static DB_plugin_action_t *
_get_actions (DB_playItem_t *it) {
    return &_muteAction;
}

static DB_plugin_t _core = { .id = "deadbeef", .name = "DeaDBeeF", .get_actions = _get_actions };
static DB_plugin_t *_plugins[] = { &_core, NULL };

@interface EditorTestManager : KeyboardShortcutManager
@end

@implementation EditorTestManager

- (NSString *)storedShortcuts {
    return @"{\"shortcuts\":[{\"action\":\"toggle_mute\",\"context\":\"main\",\"character\":\"m\",\"modifiers\":[\"super\"]}]}";
}

- (void)setStoredShortcuts:(NSString *)storedShortcuts {
}

@end

@interface KeyboardShortcutEditorViewController (Tests)

@property (weak) NSOutlineView *outlineView;
@property (weak) NSSearchField *searchField;
@property (weak) NSSegmentedControl *addRemoveControl;
@property (weak) NSTextField *conflictTextField;
@property (weak) NSButton *showConflictButton;

- (void)showConflictAction:(id)sender;
- (void)resetToDefaultsAction:(id)sender;
- (void)showAlert:(NSAlert *)alert completionHandler:(void (^)(NSModalResponse returnCode))handler;

@end

/// Answers the alerts without showing them
@interface AnsweringEditorViewController : KeyboardShortcutEditorViewController

@property (nonatomic) NSString *answer;
@property (nonatomic) NSAlert *shownAlert;

@end

@implementation AnsweringEditorViewController

- (void)showAlert:(NSAlert *)alert completionHandler:(void (^)(NSModalResponse returnCode))handler {
    self.shownAlert = alert;
    NSUInteger index = [[alert.buttons valueForKey:@"title"] indexOfObject:self.answer];
    XCTAssertNotEqual (index, (NSUInteger)NSNotFound);
    handler (NSAlertFirstButtonReturn + (NSInteger)index);
}

@end

@interface KeyboardShortcutEditorTests : XCTestCase

@property (nonatomic) EditorTestManager *manager;
@property (nonatomic) AnsweringEditorViewController *editor;

@end

@implementation KeyboardShortcutEditorTests

- (void)setUp {
    NSMenu *menu = [NSMenu new];
    for (NSArray<NSString *> *texts in @[@[@"Playback", @"Play", @"x"], @[@"Window", @"Minimize", @"m"]]) {
        NSMenuItem *item = [menu addItemWithTitle:texts[0] action:nil keyEquivalent:@""];
        item.submenu = [NSMenu new];
        [item.submenu addItemWithTitle:texts[1] action:NSSelectorFromString ([texts[1] stringByAppendingString:@":"]) keyEquivalent:texts[2]];
    }
    self.manager = [[EditorTestManager alloc] initWithActions:[[KeyboardShortcutActions alloc] initWithPlugins:_plugins]];
    [self.manager updateWithMenu:menu];

    self.editor = [AnsweringEditorViewController new];
    (void)self.editor.view;
    self.editor.model = self.manager;
    [self.editor updateWithViewItem:[self.manager createViewItems]];
}

- (NSArray<NSString *> *)rows {
    NSMutableArray<NSString *> *rows = [NSMutableArray new];
    for (NSInteger row = 0; row < self.editor.outlineView.numberOfRows; row++) {
        [rows addObject:((KeyboardShortcutViewItem *)[self.editor.outlineView itemAtRow:row]).displayText];
    }
    return rows;
}

- (void)selectRow:(NSInteger)row {
    [self.editor.outlineView selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO];
}

- (void)search:(NSString *)text {
    self.editor.searchField.stringValue = text;
    [(id<NSSearchFieldDelegate>)self.editor controlTextDidChange:[NSNotification notificationWithName:NSControlTextDidChangeNotification object:self.editor.searchField]];
}

- (void)test_rows_otherActionsComeFirst {
    NSArray *expected = @[@"Other Actions", @"Toggle Mute", @"Playback Menu", @"Play", @"Window Menu", @"Minimize"];
    XCTAssertEqualObjects([self rows], expected);
}

- (void)test_search_hidesTheOtherRowsAndGroups {
    [self search:@"MINI"];
    NSArray *expected = @[@"Window Menu", @"Minimize"];
    XCTAssertEqualObjects([self rows], expected);
    [self search:@"no such action"];
    XCTAssertEqual([self rows].count, 0u);
    [self search:@""];
    XCTAssertEqual([self rows].count, 6u);
}

- (void)test_removeButton_isForAddedActionsOnly {
    XCTAssertFalse([self.editor.addRemoveControl isEnabledForSegment:1]);
    [self selectRow:1];
    XCTAssertTrue([self.editor.addRemoveControl isEnabledForSegment:1]);
    [self selectRow:3];
    XCTAssertFalse([self.editor.addRemoveControl isEnabledForSegment:1]);
}

- (void)test_conflict_isNamedAndShown {
    [self selectRow:3];
    XCTAssertTrue(self.editor.conflictTextField.hidden);
    [self selectRow:1];
    XCTAssertFalse(self.editor.conflictTextField.hidden);
    XCTAssertEqualObjects(self.editor.conflictTextField.stringValue, @"⌘M is also used by Window ▸ Minimize");

    [self.editor showConflictAction:nil];
    XCTAssertEqual(self.editor.outlineView.selectedRow, 5);
    XCTAssertEqualObjects(self.editor.conflictTextField.stringValue, @"⌘M is also used by Toggle Mute");
}

- (void)test_showConflict_hiddenBySearch_clearsTheSearch {
    [self search:@"mute"];
    [self selectRow:1];
    [self.editor showConflictAction:nil];
    XCTAssertEqualObjects(self.editor.searchField.stringValue, @"");
    XCTAssertEqual(self.editor.outlineView.selectedRow, 5);
}

- (void)test_modelChanges_keepTheSelection {
    [self selectRow:5];
    KeyboardShortcutViewItem *mute = [self.editor.outlineView itemAtRow:1];
    [self.manager removeAddedAction:mute.shortcut];
    XCTAssertEqual([self rows].count, 4u);
    XCTAssertEqual(self.editor.outlineView.selectedRow, 3);
    XCTAssertTrue(self.editor.conflictTextField.hidden);
}

- (NSString *)keyOfRow:(NSInteger)row {
    KeyboardShortcutViewItem *item = [self.editor.outlineView itemAtRow:row];
    return @(ddb_keyboard_shortcut_get_key_character (item.shortcut));
}

- (void)changeKeyOfPlay {
    KeyboardShortcutViewItem *play = [self.editor.outlineView itemAtRow:3];
    [self.manager updateShortcut:play.shortcut keyCharacter:@"p" modifiers:NSEventModifierFlagCommand];
    XCTAssertEqualObjects([self keyOfRow:3], @"p");
}

- (void)test_reset_cancelled_changesNothing {
    [self changeKeyOfPlay];
    self.editor.answer = @"Cancel";
    [self.editor resetToDefaultsAction:nil];
    XCTAssertNotNil(self.editor.shownAlert);
    XCTAssertEqual([self rows].count, 6u);
    XCTAssertEqualObjects([self keyOfRow:3], @"p");
}

- (void)test_reset_confirmed_resetsAndRemovesTheAdded {
    [self changeKeyOfPlay];
    self.editor.answer = @"Reset";
    [self.editor resetToDefaultsAction:nil];
    NSArray *expected = @[@"Playback Menu", @"Play", @"Window Menu", @"Minimize"];
    XCTAssertEqualObjects([self rows], expected);
    XCTAssertEqualObjects([self keyOfRow:1], @"x");
}

- (void)test_resetAlert_isAWarning_andReturnDoesNotReset {
    self.editor.answer = @"Cancel";
    [self.editor resetToDefaultsAction:nil];
    NSAlert *alert = self.editor.shownAlert;
    XCTAssertEqual(alert.alertStyle, NSAlertStyleWarning);
    NSArray *titles = @[@"Cancel", @"Reset"];
    XCTAssertEqualObjects([alert.buttons valueForKey:@"title"], titles);
    XCTAssertEqualObjects(alert.buttons[0].keyEquivalent, @"\033");
    XCTAssertEqualObjects(alert.buttons[1].keyEquivalent, @"");
}

@end
