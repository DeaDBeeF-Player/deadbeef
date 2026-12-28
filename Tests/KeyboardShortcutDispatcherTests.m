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
#import "KeyboardShortcutDispatcher.h"
#import "KeyboardShortcutTextField.h"

@interface KeyboardShortcutTextField (Tests)
- (nullable NSEvent *)handleKeyDownEvent:(nonnull NSEvent *)event;
@end

static int _runCount;

static int
_run (DB_plugin_action_t *action, ddb_action_context_t context) {
    _runCount++;
    return 0;
}

static DB_plugin_action_t _muteAction = { .name = "toggle_mute", .title = "Playback/Toggle Mute", .flags = DB_ACTION_COMMON, .callback2 = _run };
static DB_plugin_action_t _seekAction = { .name = "seek_5s_fwd", .title = "Playback/Seek 5s Forward", .flags = DB_ACTION_COMMON, .callback2 = _run, .next = &_muteAction };

static DB_plugin_action_t *
_get_actions (DB_playItem_t *it) {
    return &_seekAction;
}

static DB_plugin_t _core = { .id = "deadbeef", .name = "DeaDBeeF", .get_actions = _get_actions };
static DB_plugin_t *_plugins[] = { &_core, NULL };

@interface DispatcherTestManager : KeyboardShortcutManager

@property (nonatomic) NSString *setting;

@end

@implementation DispatcherTestManager

- (NSString *)storedShortcuts {
    return self.setting;
}

- (void)setStoredShortcuts:(NSString *)storedShortcuts {
}

@end

/// Rows of two columns, the text of the second one can be editable
@interface DispatcherTestRows : NSObject <NSTableViewDataSource, NSTableViewDelegate>

@property (nonatomic) BOOL isEditable;

@end

@implementation DispatcherTestRows

- (NSInteger)numberOfRowsInTableView:(NSTableView *)tableView {
    return 1;
}

- (NSView *)tableView:(NSTableView *)tableView viewForTableColumn:(NSTableColumn *)tableColumn row:(NSInteger)row {
    NSTableCellView *view = [[NSTableCellView alloc] initWithFrame:NSMakeRect (0, 0, 100, 20)];
    NSTextField *textField = [NSTextField labelWithString:@"Text"];
    textField.editable = self.isEditable && [tableColumn.identifier isEqualToString:@"value"];
    [view addSubview:textField];
    view.textField = textField;
    return view;
}

@end

@interface KeyboardShortcutDispatcher (Tests)

- (nullable ddb_keyboard_shortcut_t *)actionForKey:(NSString *)typedKey modifierFlags:(NSEventModifierFlags)modifierFlags responder:(nullable NSResponder *)responder isInMainWindow:(BOOL)isInMainWindow;
+ (BOOL)canEditSelectedRowOfTable:(NSTableView *)table;

@end

@interface KeyboardShortcutDispatcherTests : XCTestCase

@property (nonatomic) DispatcherTestManager *manager;
@property (nonatomic) KeyboardShortcutDispatcher *dispatcher;
@property (nonatomic) NSWindow *window;
@property (nonatomic) NSTextField *textField;

@end

@implementation KeyboardShortcutDispatcherTests

- (void)setUp {
    _runCount = 0;
    self.manager = [[DispatcherTestManager alloc] initWithActions:[[KeyboardShortcutActions alloc] initWithPlugins:_plugins]];
    self.dispatcher = [[KeyboardShortcutDispatcher alloc] initWithManager:self.manager];

    // (not shown)
    self.window = [[NSWindow alloc] initWithContentRect:NSMakeRect (0, 0, 200, 100) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:YES];
    self.window.releasedWhenClosed = NO;
    self.textField = [[NSTextField alloc] initWithFrame:NSMakeRect (0, 0, 100, 24)];
    [self.window.contentView addSubview:self.textField];
    self.dispatcher.mainWindow = self.window;
}

- (void)setKey:(NSString *)key modifiers:(NSArray<NSString *> *)modifiers ofAction:(NSString *)action {
    NSDictionary *entry = @{ @"action": action, @"context": @"main", @"character": key, @"modifiers": modifiers };
    NSData *data = [NSJSONSerialization dataWithJSONObject:@{ @"shortcuts": @[entry] } options:0 error:nil];
    self.manager.setting = [[NSString alloc] initWithData:data encoding:NSUTF8StringEncoding];

    NSMenu *menu = [NSMenu new];
    NSMenuItem *item = [menu addItemWithTitle:@"Window" action:nil keyEquivalent:@""];
    item.submenu = [NSMenu new];
    [item.submenu addItemWithTitle:@"Minimize" action:NSSelectorFromString (@"performMiniaturize:") keyEquivalent:@"m"];
    [self.manager updateWithMenu:menu];
}

- (NSEvent *)eventWithKey:(NSString *)key characters:(NSString *)characters modifiers:(NSEventModifierFlags)modifiers isARepeat:(BOOL)isARepeat {
    return [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:modifiers timestamp:0 windowNumber:0 context:nil characters:characters charactersIgnoringModifiers:key isARepeat:isARepeat keyCode:0];
}

/// Returns whether the key was for an action
- (BOOL)press:(NSString *)key modifiers:(NSEventModifierFlags)modifiers {
    return [self.dispatcher handleKeyDownEvent:[self eventWithKey:key characters:key modifiers:modifiers isARepeat:NO] window:self.window] == nil;
}

- (void)test_shortcut_runsTheAction {
    [self setKey:@"k" modifiers:@[@"super"] ofAction:@"toggle_mute"];
    XCTAssertFalse([self press:@"k" modifiers:0]);
    XCTAssertFalse([self press:@"j" modifiers:NSEventModifierFlagCommand]);
    XCTAssertEqual(_runCount, 0);
    XCTAssertTrue([self press:@"k" modifiers:NSEventModifierFlagCommand]);
    XCTAssertEqual(_runCount, 1);
}

- (void)test_shiftedLetterAndSymbol_matchAsTheyAreRecorded {
    [self setKey:@"k" modifiers:@[@"shift", @"super"] ofAction:@"toggle_mute"];
    XCTAssertTrue([self press:@"K" modifiers:NSEventModifierFlagCommand | NSEventModifierFlagShift]);
    [self setKey:@"!" modifiers:@[] ofAction:@"toggle_mute"];
    XCTAssertTrue([self press:@"!" modifiers:NSEventModifierFlagShift]);
}

- (void)test_menuItemWithTheSameShortcut_wins {
    [self setKey:@"m" modifiers:@[@"super"] ofAction:@"toggle_mute"];
    XCTAssertFalse([self press:@"m" modifiers:NSEventModifierFlagCommand]);
    XCTAssertEqual(_runCount, 0);
}

- (void)test_missingAction_leavesTheKey {
    [self setKey:@"k" modifiers:@[] ofAction:@"gone"];
    XCTAssertFalse([self press:@"k" modifiers:0]);
}

- (void)test_editingText_keysWithoutModifier_goToTheText {
    [self setKey:@"k" modifiers:@[] ofAction:@"toggle_mute"];
    XCTAssertTrue([self press:@"k" modifiers:0]);
    [self.window makeFirstResponder:self.textField];
    XCTAssertFalse([self press:@"k" modifiers:0]);
    [self.window makeFirstResponder:nil];
    XCTAssertTrue([self press:@"k" modifiers:0]);
}

- (void)test_editingText_keysWithCommand_runTheAction {
    [self setKey:@"k" modifiers:@[@"super"] ofAction:@"toggle_mute"];
    [self.window makeFirstResponder:self.textField];
    XCTAssertTrue([self press:@"k" modifiers:NSEventModifierFlagCommand]);
}

- (void)test_editingText_editingKeys_goToTheText {
    [self.window makeFirstResponder:self.textField];
    NSString *left = [NSString stringWithFormat:@"%C", (unichar)NSLeftArrowFunctionKey];
    [self setKey:left modifiers:@[@"super"] ofAction:@"toggle_mute"];
    XCTAssertFalse([self press:left modifiers:NSEventModifierFlagCommand | NSEventModifierFlagFunction | NSEventModifierFlagNumericPad]);
    [self setKey:@"z" modifiers:@[@"super"] ofAction:@"toggle_mute"];
    XCTAssertFalse([self press:@"z" modifiers:NSEventModifierFlagCommand]);
    [self setKey:@"a" modifiers:@[@"control"] ofAction:@"toggle_mute"];
    XCTAssertFalse([self press:@"a" modifiers:NSEventModifierFlagControl]);
    XCTAssertEqual(_runCount, 0);
}

/// The system's key for context menus
- (void)test_controlReturn_isLeftToTheSystemUnlessItIsAShortcut {
    [self setKey:@"k" modifiers:@[@"super"] ofAction:@"toggle_mute"];
    XCTAssertFalse([self press:@"\r" modifiers:NSEventModifierFlagControl]);
    [self setKey:@"\r" modifiers:@[@"control"] ofAction:@"toggle_mute"];
    XCTAssertTrue([self press:@"\r" modifiers:NSEventModifierFlagControl]);
    XCTAssertFalse([self press:@"\r" modifiers:0]);
    XCTAssertEqual(_runCount, 1);
}

- (void)test_controlKeys_workInTheMainWindowOnly {
    [self setKey:@" " modifiers:@[] ofAction:@"toggle_mute"];
    XCTAssertTrue([self press:@" " modifiers:0]);
    self.dispatcher.mainWindow = nil;
    XCTAssertFalse([self press:@" " modifiers:0]);
    [self setKey:@"k" modifiers:@[] ofAction:@"toggle_mute"];
    XCTAssertTrue([self press:@"k" modifiers:0]);
}

- (void)test_recordingAShortcut_leavesTheKey {
    [self setKey:@"k" modifiers:@[@"super"] ofAction:@"toggle_mute"];
    KeyboardShortcutTextField *field = [[KeyboardShortcutTextField alloc] initWithFrame:NSMakeRect (0, 30, 100, 24)];
    [self.window.contentView addSubview:field];
    [self.window makeFirstResponder:field];
    XCTAssertTrue(KeyboardShortcutTextField.isRecording);
    XCTAssertFalse([self press:@"k" modifiers:NSEventModifierFlagCommand]);
    [self.window makeFirstResponder:nil];
    XCTAssertFalse(KeyboardShortcutTextField.isRecording);
    XCTAssertTrue([self press:@"k" modifiers:NSEventModifierFlagCommand]);
}

/// The question about the reset is another window, which gets its keys while the field still records
- (void)test_recordingAShortcut_leavesTheKeysOfOtherWindows {
    NSMutableArray<NSWindow *> *windows = [NSMutableArray new];
    for (int i = 0; i < 2; i++) {
        // (not shown; a deferred window has no number for the events)
        NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect (0, 0, 200, 100) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
        window.releasedWhenClosed = NO;
        [windows addObject:window];
    }
    KeyboardShortcutTextField *field = [[KeyboardShortcutTextField alloc] initWithFrame:NSMakeRect (0, 30, 100, 24)];
    [windows[0].contentView addSubview:field];
    [windows[0] makeFirstResponder:field];

    NSEvent *(^tab) (NSWindow *) = ^(NSWindow *window) {
        NSEvent *event = [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:window.windowNumber context:nil characters:@"\t" charactersIgnoringModifiers:@"\t" isARepeat:NO keyCode:48];
        XCTAssertEqual(event.window, window);
        return event;
    };
    NSEvent *event = tab (windows[1]);
    XCTAssertEqual([field handleKeyDownEvent:event], event);
    XCTAssertNil(field.key);
    XCTAssertTrue(KeyboardShortcutTextField.isRecording);

    XCTAssertNil([field handleKeyDownEvent:tab (windows[0])]);
    XCTAssertEqualObjects(field.key, @"\t");
    XCTAssertFalse(KeyboardShortcutTextField.isRecording);
}

- (void)test_heldKey_repeatsSeekingOnly {
    NSEvent *repeated = [self eventWithKey:@"k" characters:@"k" modifiers:0 isARepeat:YES];
    [self setKey:@"k" modifiers:@[] ofAction:@"toggle_mute"];
    XCTAssertNil([self.dispatcher handleKeyDownEvent:repeated window:self.window]);
    XCTAssertEqual(_runCount, 0);
    [self setKey:@"k" modifiers:@[] ofAction:@"seek_5s_fwd"];
    XCTAssertNil([self.dispatcher handleKeyDownEvent:repeated window:self.window]);
    XCTAssertEqual(_runCount, 1);
}

- (void)test_layoutOfAnotherScript_matchesTheLatinLetter {
    [self setKey:@"a" modifiers:@[@"super", @"option"] ofAction:@"toggle_mute"];
    NSEvent *event = [self eventWithKey:@"ф" characters:@"a" modifiers:NSEventModifierFlagCommand | NSEventModifierFlagOption isARepeat:NO];
    XCTAssertNil([self.dispatcher handleKeyDownEvent:event window:self.window]);
    [self setKey:@"a" modifiers:@[@"control"] ofAction:@"toggle_mute"];
    event = [self eventWithKey:@"ф" characters:@"\x01" modifiers:NSEventModifierFlagControl isARepeat:NO];
    XCTAssertNil([self.dispatcher handleKeyDownEvent:event window:self.window]);
    XCTAssertEqual(_runCount, 2);
}

- (void)test_controlWithTheFocus_keepsTheKeysWhichOperateIt {
    NSString *right = [NSString stringWithFormat:@"%C", (unichar)NSRightArrowFunctionKey];
    NSArray<NSControl *> *controls = @[
        [NSButton buttonWithTitle:@"Button" target:nil action:nil],
        [NSButton checkboxWithTitle:@"Check box" target:nil action:nil],
        [NSPopUpButton new],
        [NSSegmentedControl segmentedControlWithLabels:@[@"1", @"2"] trackingMode:NSSegmentSwitchTrackingSelectOne target:nil action:nil],
        [NSSlider sliderWithTarget:nil action:nil],
        [NSColorWell new],
    ];
    for (NSControl *control in controls) {
        for (NSString *key in @[@" ", right]) {
            [self setKey:key modifiers:@[] ofAction:@"toggle_mute"];
            XCTAssertTrue([self.dispatcher actionForKey:key modifierFlags:0 responder:nil isInMainWindow:YES] != NULL);
            XCTAssertTrue([self.dispatcher actionForKey:key modifierFlags:0 responder:control isInMainWindow:YES] == NULL, @"%@", control);
        }
        // other keys, and those with a modifier, don't operate it
        [self setKey:@"k" modifiers:@[] ofAction:@"toggle_mute"];
        XCTAssertTrue([self.dispatcher actionForKey:@"k" modifierFlags:0 responder:control isInMainWindow:YES] != NULL);
        [self setKey:right modifiers:@[@"super"] ofAction:@"toggle_mute"];
        XCTAssertTrue([self.dispatcher actionForKey:right modifierFlags:NSEventModifierFlagCommand responder:control isInMainWindow:YES] != NULL);
    }
}

- (void)test_tableWithAnEditableCellInTheSelectedRow_isFound {
    DispatcherTestRows *rows = [DispatcherTestRows new];
    NSTableView *table = [[NSTableView alloc] initWithFrame:NSMakeRect (0, 0, 200, 100)];
    for (NSString *identifier in @[@"name", @"value"]) {
        [table addTableColumn:[[NSTableColumn alloc] initWithIdentifier:identifier]];
    }
    table.dataSource = rows;
    table.delegate = rows;
    [table reloadData];
    XCTAssertFalse([KeyboardShortcutDispatcher canEditSelectedRowOfTable:table]);
    [table selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];
    XCTAssertFalse([KeyboardShortcutDispatcher canEditSelectedRowOfTable:table]);
    rows.isEditable = YES;
    [table reloadData];
    [table selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];
    XCTAssertTrue([KeyboardShortcutDispatcher canEditSelectedRowOfTable:table]);
}

@end
