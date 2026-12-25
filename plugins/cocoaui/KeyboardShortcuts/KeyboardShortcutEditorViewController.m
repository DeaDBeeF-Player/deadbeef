/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2024 Oleksiy Yakovenko and other contributors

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

#import "AddShortcutActionWindowController.h"
#import "KeyboardShortcutConverter.h"
#import "KeyboardShortcutEditorViewController.h"
#import "KeyboardShortcutManager.h"
#import "KeyboardShortcutTextField.h"
#import "Localization.h"
#import "BorderedTableRowView.h"

enum {
    SegmentAdd,
    SegmentRemove,
};

/// The name of the action, with what it is applied to behind it
@interface KeyboardShortcutNameCellView : NSTableCellView

@property (nonatomic) NSTextField *detailTextField;

@end

@implementation KeyboardShortcutNameCellView

@end

@interface KeyboardShortcutEditorViewController () <NSOutlineViewDelegate, NSOutlineViewDataSource, NSSearchFieldDelegate, KeyboardShortcutTextFieldDelegate>
@property (weak) IBOutlet NSOutlineView *outlineView;
@property (weak) NSSearchField *searchField;
@property (weak) NSSegmentedControl *addRemoveControl;
@property (weak) NSImageView *conflictImageView;
@property (weak) NSTextField *conflictTextField;
@property (weak) NSButton *showConflictButton;

@property (nonatomic, nullable) KeyboardShortcutViewItem *viewItem;
/// The same with only those which match the search
@property (nonatomic, nullable) KeyboardShortcutViewItem *visibleViewItem;

@property (nonatomic, nullable) AddShortcutActionWindowController *addActionWindowController;

@end

@implementation KeyboardShortcutEditorViewController

- (void)dealloc {
    [NSNotificationCenter.defaultCenter removeObserver:self];
}

- (void)loadView {
    NSView *rootView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 550, 420)];

    NSSearchField *searchField = [[NSSearchField alloc] initWithFrame:NSMakeRect (0, 0, 220, 24)];
    searchField.translatesAutoresizingMaskIntoConstraints = NO;
    searchField.placeholderString = _(@"Search");
    searchField.delegate = self;

    NSButton *resetButton = [NSButton buttonWithTitle:_(@"Reset to Defaults") target:self action:@selector(resetToDefaultsAction:)];
    resetButton.translatesAutoresizingMaskIntoConstraints = NO;
    [resetButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSScrollView *scrollView = [[NSScrollView alloc] initWithFrame:NSMakeRect (0, 0, 510, 328)];
    scrollView.translatesAutoresizingMaskIntoConstraints = NO;
    scrollView.hasVerticalScroller = YES;
    scrollView.hasHorizontalScroller = YES;
    scrollView.autohidesScrollers = YES;
    scrollView.borderType = NSBezelBorder;

    NSOutlineView *outlineView = [[NSOutlineView alloc] initWithFrame:NSMakeRect (0, 0, 508, 326)];
    outlineView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    outlineView.headerView = nil;
    outlineView.columnAutoresizingStyle = NSTableViewFirstColumnOnlyAutoresizingStyle;
    outlineView.style = NSTableViewStyleFullWidth;
    outlineView.allowsColumnReordering = NO;
    outlineView.allowsMultipleSelection = NO;
    outlineView.rowHeight = 18;
    outlineView.rowSizeStyle = NSTableViewRowSizeStyleCustom;
    outlineView.intercellSpacing = NSMakeSize (17, 0);
    outlineView.indentationPerLevel = 20;
    outlineView.autoresizesOutlineColumn = NO;
    outlineView.dataSource = self;
    outlineView.delegate = self;

    NSTableColumn *col1 = [[NSTableColumn alloc] initWithIdentifier:@"TextCell1"];
#ifdef __APPLE__
    const CGFloat shortcutColumnWidth = 80;
#else
    // The shortcut is written out ("Ctrl+Shift+Alt+K", bold when changed) and not with symbols: it needs more room.
    // The width of the table stays the same, the first column gives it.
    const CGFloat shortcutColumnWidth = 130;
#endif
    col1.width = 415 - shortcutColumnWidth;
    col1.minWidth = 415 - shortcutColumnWidth;
    col1.maxWidth = 1000;
    col1.resizingMask = NSTableColumnAutoresizingMask | NSTableColumnUserResizingMask;
    [outlineView addTableColumn:col1];
    outlineView.outlineTableColumn = col1;

    NSTableColumn *col2 = [[NSTableColumn alloc] initWithIdentifier:@"TextCell2"];
    col2.width = shortcutColumnWidth;
    col2.minWidth = shortcutColumnWidth;
    col2.maxWidth = 1000;
    col2.resizingMask = NSTableColumnUserResizingMask;
    [outlineView addTableColumn:col2];

    NSTableColumn *col3 = [[NSTableColumn alloc] initWithIdentifier:@"ImageCell"];
    col3.width = 16;
    col3.minWidth = 10;
    col3.resizingMask = NSTableColumnUserResizingMask;
    [outlineView addTableColumn:col3];

    scrollView.documentView = outlineView;

    NSSegmentedControl *addRemoveControl = [NSSegmentedControl segmentedControlWithImages:@[
        [NSImage imageNamed:NSImageNameAddTemplate],
        [NSImage imageNamed:NSImageNameRemoveTemplate],
    ] trackingMode:NSSegmentSwitchTrackingMomentary target:self action:@selector(addRemoveAction:)];
    addRemoveControl.translatesAutoresizingMaskIntoConstraints = NO;
    [addRemoveControl setToolTip:_(@"Add") forSegment:SegmentAdd];
    [addRemoveControl setToolTip:_(@"Remove") forSegment:SegmentRemove];

    NSImageView *conflictImageView = [[NSImageView alloc] initWithFrame:NSMakeRect (0, 0, 16, 16)];
    conflictImageView.translatesAutoresizingMaskIntoConstraints = NO;
    conflictImageView.imageScaling = NSImageScaleProportionallyDown;
    conflictImageView.image = [NSImage imageNamed:@"NSCaution"];

    NSTextField *conflictTextField = [NSTextField labelWithString:@""];
    conflictTextField.translatesAutoresizingMaskIntoConstraints = NO;
    conflictTextField.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];
    conflictTextField.lineBreakMode = NSLineBreakByTruncatingTail;
    [conflictTextField setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSButton *showConflictButton = [NSButton buttonWithTitle:_(@"Show") target:self action:@selector(showConflictAction:)];
    showConflictButton.translatesAutoresizingMaskIntoConstraints = NO;

    [rootView addSubview:searchField];
    [rootView addSubview:resetButton];
    [rootView addSubview:scrollView];
    [rootView addSubview:addRemoveControl];
    [rootView addSubview:conflictImageView];
    [rootView addSubview:conflictTextField];
    [rootView addSubview:showConflictButton];

    [NSLayoutConstraint activateConstraints:@[
        [searchField.topAnchor constraintEqualToAnchor:rootView.topAnchor constant:12],
        [searchField.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor constant:20],
        [searchField.widthAnchor constraintEqualToConstant:220],

        [resetButton.centerYAnchor constraintEqualToAnchor:searchField.centerYAnchor],
        [resetButton.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-20],

        [scrollView.topAnchor constraintEqualToAnchor:searchField.bottomAnchor constant:12],
        [scrollView.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor constant:20],
        [scrollView.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-20],
        [scrollView.bottomAnchor constraintEqualToAnchor:rootView.bottomAnchor constant:-44],

        [addRemoveControl.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor constant:20],
        [addRemoveControl.centerYAnchor constraintEqualToAnchor:rootView.bottomAnchor constant:-22],

        [conflictImageView.leadingAnchor constraintEqualToAnchor:addRemoveControl.trailingAnchor constant:16],
        [conflictImageView.centerYAnchor constraintEqualToAnchor:addRemoveControl.centerYAnchor],
        [conflictImageView.widthAnchor constraintEqualToConstant:16],
        [conflictImageView.heightAnchor constraintEqualToConstant:16],

        [conflictTextField.leadingAnchor constraintEqualToAnchor:conflictImageView.trailingAnchor constant:4],
        [conflictTextField.trailingAnchor constraintLessThanOrEqualToAnchor:showConflictButton.leadingAnchor constant:-8],
        [conflictTextField.centerYAnchor constraintEqualToAnchor:addRemoveControl.centerYAnchor],

        [showConflictButton.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-20],
        [showConflictButton.centerYAnchor constraintEqualToAnchor:addRemoveControl.centerYAnchor],
        [showConflictButton.widthAnchor constraintGreaterThanOrEqualToConstant:80],
    ]];

    self.outlineView = outlineView;
    self.searchField = searchField;
    self.addRemoveControl = addRemoveControl;
    self.conflictImageView = conflictImageView;
    self.conflictTextField = conflictTextField;
    self.showConflictButton = showConflictButton;
    self.view = rootView;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    [self.outlineView expandItem:nil expandChildren:YES];
    [self updateControls];
    [NSNotificationCenter.defaultCenter addObserver:self
                                           selector:@selector(shortcutsDidChange:)
                                               name:KeyboardShortcutManagerDidChangeNotification
                                             object:nil];
}

- (void)updateWithViewItem:(KeyboardShortcutViewItem *)viewItem {
    NSString *selectedIdentifier = self.selectedViewItem.identifier;
    self.viewItem = viewItem;
    [self reloadSelecting:selectedIdentifier];
}

- (void)shortcutsDidChange:(NSNotification *)notification {
    if (notification.object != self.model) {
        return;
    }
    // At once: the shortcuts of the old view items may be freed
    [self updateWithViewItem:[self.model createViewItems]];
}

#pragma mark - The list

- (nullable KeyboardShortcutViewItem *)selectedViewItem {
    NSInteger row = self.outlineView.selectedRow;
    return row == -1 ? nil : [self.outlineView itemAtRow:row];
}

- (nullable KeyboardShortcutViewItem *)viewItemMatchingSearch {
    NSString *search = self.searchField.stringValue;
    if (search.length == 0) {
        return self.viewItem;
    }

    NSMutableArray<KeyboardShortcutViewItem *> *groups = [NSMutableArray new];
    for (KeyboardShortcutViewItem *group in self.viewItem.children) {
        NSMutableArray<KeyboardShortcutViewItem *> *children = [NSMutableArray new];
        for (KeyboardShortcutViewItem *item in group.children) {
            if ([item.displayText rangeOfString:search options:NSCaseInsensitiveSearch | NSDiacriticInsensitiveSearch].location != NSNotFound) {
                [children addObject:item];
            }
        }
        if (children.count != 0) {
            KeyboardShortcutViewItem *visibleGroup = [KeyboardShortcutViewItem new];
            visibleGroup.displayText = group.displayText;
            visibleGroup.children = children;
            [groups addObject:visibleGroup];
        }
    }
    KeyboardShortcutViewItem *root = [KeyboardShortcutViewItem new];
    root.displayText = @"";
    root.children = groups;
    return root;
}

- (NSInteger)rowOfIdentifier:(nullable NSString *)identifier {
    if (identifier != nil) {
        for (NSInteger row = 0; row < self.outlineView.numberOfRows; row++) {
            KeyboardShortcutViewItem *viewItem = [self.outlineView itemAtRow:row];
            if ([viewItem.identifier isEqualToString:identifier]) {
                return row;
            }
        }
    }
    return -1;
}

- (void)reloadSelecting:(nullable NSString *)identifier {
    self.visibleViewItem = [self viewItemMatchingSearch];
    [self.outlineView reloadData];
    [self.outlineView expandItem:nil expandChildren:YES];

    NSInteger row = [self rowOfIdentifier:identifier];
    if (row != -1) {
        [self.outlineView selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO];
    }
    else {
        [self.outlineView deselectAll:nil];
    }
    [self updateControls];
}

/// Clears the search if it hides the row
- (NSInteger)showRowWithIdentifier:(NSString *)identifier {
    if ([self rowOfIdentifier:identifier] == -1) {
        self.searchField.stringValue = @"";
    }
    [self reloadSelecting:identifier];
    NSInteger row = [self rowOfIdentifier:identifier];
    if (row != -1) {
        [self.outlineView scrollRowToVisible:row];
    }
    return row;
}

- (NSString *)displayStringOfShortcut:(ddb_keyboard_shortcut_t *)shortcut {
    NSString *keyCharacter = @(ddb_keyboard_shortcut_get_key_character (shortcut) ?: "");
    NSEventModifierFlags keyModifiers = [KeyboardShortcutConverter.shared appKitModifiersFromDdbModifiers:ddb_keyboard_shortcut_get_key_modifiers(shortcut)];
    return [KeyboardShortcutConverter.shared keyCombinationDisplayStringFromKeyEquivalent:keyCharacter modifierMask:keyModifiers] ?: @"";
}

#pragma mark - Below the list

/// The other items with the shortcut of the selected one, in the order of the list from there on
- (NSArray<KeyboardShortcutViewItem *> *)conflictingViewItems {
    KeyboardShortcutViewItem *selected = self.selectedViewItem;
    if (selected == nil || selected.children != nil) {
        return @[];
    }
    NSArray<NSValue *> *shortcuts = [self.model shortcutsInConflictWithShortcut:selected.shortcut];
    if (shortcuts.count == 0) {
        return @[];
    }

    NSMutableArray<KeyboardShortcutViewItem *> *before = [NSMutableArray new];
    NSMutableArray<KeyboardShortcutViewItem *> *after = [NSMutableArray new];
    BOOL isAfter = NO;
    for (KeyboardShortcutViewItem *group in self.viewItem.children) {
        for (KeyboardShortcutViewItem *item in group.children) {
            if (item.shortcut == selected.shortcut) {
                isAfter = YES;
            }
            else if ([shortcuts containsObject:[NSValue valueWithPointer:item.shortcut]]) {
                [isAfter ? after : before addObject:item];
            }
        }
    }
    [after addObjectsFromArray:before];
    return after;
}

- (void)updateControls {
    KeyboardShortcutViewItem *selected = self.selectedViewItem;
    [self.addRemoveControl setEnabled:selected.isAddedAction forSegment:SegmentRemove];

    NSArray<KeyboardShortcutViewItem *> *conflicts = [self conflictingViewItems];
    BOOL hasConflict = conflicts.count != 0;
    if (hasConflict) {
        NSString *names = [[conflicts valueForKey:@"pathText"] componentsJoinedByString:@", "];
        self.conflictTextField.stringValue = [NSString stringWithFormat:_(@"%@ is also used by %@"), [self displayStringOfShortcut:selected.shortcut], names];
    }
    self.conflictImageView.hidden = !hasConflict;
    self.conflictTextField.hidden = !hasConflict;
    self.showConflictButton.hidden = !hasConflict;
}

- (void)showConflictAction:(id)sender {
    NSString *identifier = [self conflictingViewItems].firstObject.identifier;
    if (identifier != nil) {
        [self showRowWithIdentifier:identifier];
        [self.view.window makeFirstResponder:self.outlineView];
    }
}

- (void)addRemoveAction:(NSSegmentedControl *)sender {
    if (sender.selectedSegment == SegmentAdd) {
        [self addAction];
    }
    else if (self.selectedViewItem.isAddedAction) {
        [self.model removeAddedAction:self.selectedViewItem.shortcut];
    }
}

- (void)addAction {
    if (self.addActionWindowController != nil) {
        return;
    }
    self.addActionWindowController = [[AddShortcutActionWindowController alloc] initWithGroups:[self.model actionsToAdd]];
    [self.addActionWindowController beginSheetForWindow:self.view.window completionHandler:^(KeyboardShortcutAction *_Nullable action, ddb_action_context_t context) {
        self.addActionWindowController = nil;
        if (action == nil) {
            return;
        }
        NSString *identifier = [self.model addAction:action context:context];
        // After the sheet has given the keys back to the window
        dispatch_async (dispatch_get_main_queue (), ^{
            [self recordShortcutOfRowWithIdentifier:identifier];
        });
    }];
}

- (void)recordShortcutOfRowWithIdentifier:(NSString *)identifier {
    NSInteger row = [self showRowWithIdentifier:identifier];
    NSInteger column = [self.outlineView columnWithIdentifier:@"TextCell2"];
    if (row == -1 || self.view.window == nil) {
        return;
    }
    NSTableCellView *view = [self.outlineView viewAtColumn:column row:row makeIfNecessary:YES];
    [self.view.window makeFirstResponder:view.textField];
}

#pragma mark - Actions

- (void)delete:(id)sender {
    KeyboardShortcutViewItem *viewItem = self.selectedViewItem;
    if (viewItem == nil) {
        return;
    }

    if (ddb_keyboard_shortcut_is_modified(viewItem.shortcut)
        && !strcmp (ddb_keyboard_shortcut_get_key_character(viewItem.shortcut), "")) {
        NSString *keyCharacter = @(ddb_keyboard_shortcut_get_default_key_character(viewItem.shortcut) ?: "");
        NSEventModifierFlags modifiers = [KeyboardShortcutConverter.shared appKitModifiersFromDdbModifiers:ddb_keyboard_shortcut_get_default_key_modifiers(viewItem.shortcut)];

        [self.model updateShortcut:viewItem.shortcut keyCharacter:keyCharacter modifiers:modifiers];
    }
    else {
        [self.model updateShortcut:viewItem.shortcut keyCharacter:@"" modifiers:0];
    }
}

/// (the tests answer the alert here)
- (void)showAlert:(NSAlert *)alert completionHandler:(void (^)(NSModalResponse returnCode))handler {
    [alert beginSheetModalForWindow:self.view.window completionHandler:handler];
}

- (IBAction)resetToDefaultsAction:(id)sender {
    NSAlert *alert = [NSAlert new];
    alert.alertStyle = NSAlertStyleWarning;
    alert.messageText = _(@"Reset all hotkeys to their defaults?");
    alert.informativeText = _(@"All hotkeys you changed will get their default values, and all actions you added will be removed. This is permanent and cannot be undone.");
    // Escape is set explicitly: AppKit gives it only to a button with the English title "Cancel".
    // It takes the place of Return, so that no key resets the hotkeys by accident.
    [alert addButtonWithTitle:_(@"Cancel")].keyEquivalent = @"\033";
    [alert addButtonWithTitle:_(@"Reset")];
#if defined(__MAC_OS_X_VERSION_MAX_ALLOWED) && __MAC_OS_X_VERSION_MAX_ALLOWED >= 101600
    if (@available(macOS 10.16, *)) {
        alert.buttons[1].hasDestructiveAction = YES;
    }
#endif

    [self showAlert:alert completionHandler:^(NSModalResponse returnCode) {
        if (returnCode == NSAlertSecondButtonReturn) {
            [self.model resetAllShortcutsToDefaults];
        }
    }];
}

- (void)controlTextDidChange:(NSNotification *)notification {
    // (the fields of the shortcuts have the same delegate)
    if (notification.object == self.searchField) {
        [self reloadSelecting:self.selectedViewItem.identifier];
    }
}

#pragma mark - NSOutlineViewDataSource

- (NSInteger)outlineView:(NSOutlineView *)outlineView numberOfChildrenOfItem:(id)item {
    KeyboardShortcutViewItem *viewItem = item;
    if (item == nil) {
        viewItem = self.visibleViewItem;
    }
    return viewItem.children.count;
}

- (id)outlineView:(NSOutlineView *)outlineView child:(NSInteger)index ofItem:(id)item {
    KeyboardShortcutViewItem *viewItem = item;
    if (item == nil) {
        viewItem = self.visibleViewItem;
    }
    return viewItem.children[index];
}

- (BOOL)outlineView:(NSOutlineView *)outlineView isItemExpandable:(id)item {
    KeyboardShortcutViewItem *viewItem = item;
    return viewItem.children != nil;
}

- (BOOL)outlineView:(NSOutlineView *)outlineView shouldSelectItem:(id)item {
    KeyboardShortcutViewItem *viewItem = item;
    return viewItem.children == nil;
}

#pragma mark - NSOutlineViewDelegate

- (void)outlineViewSelectionDidChange:(NSNotification *)notification {
    [self updateControls];
}

- (NSTableCellView *)createNameCellView {
    KeyboardShortcutNameCellView *view = [[KeyboardShortcutNameCellView alloc] initWithFrame:NSMakeRect (0, 0, 373, 18)];
    view.identifier = @"TextCell1";

    NSTextField *tf = [NSTextField labelWithString:@""];
    tf.translatesAutoresizingMaskIntoConstraints = NO;
    tf.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];
    tf.lineBreakMode = NSLineBreakByTruncatingTail;
    [tf setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow + 1 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [view addSubview:tf];
    view.textField = tf;

    NSTextField *detail = [NSTextField labelWithString:@""];
    detail.translatesAutoresizingMaskIntoConstraints = NO;
    detail.font = tf.font;
    detail.textColor = NSColor.secondaryLabelColor;
    detail.lineBreakMode = NSLineBreakByTruncatingTail;
    [detail setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
    [view addSubview:detail];
    view.detailTextField = detail;

    [NSLayoutConstraint activateConstraints:@[
        [tf.leadingAnchor constraintEqualToAnchor:view.leadingAnchor],
        [tf.trailingAnchor constraintLessThanOrEqualToAnchor:view.trailingAnchor],
        [tf.centerYAnchor constraintEqualToAnchor:view.centerYAnchor],
        [detail.leadingAnchor constraintEqualToAnchor:tf.trailingAnchor constant:8],
        [detail.trailingAnchor constraintLessThanOrEqualToAnchor:view.trailingAnchor],
        [detail.firstBaselineAnchor constraintEqualToAnchor:tf.firstBaselineAnchor],
    ]];
    return view;
}

- (nullable NSView *)outlineView:(NSOutlineView *)outlineView viewForTableColumn:(nullable NSTableColumn *)tableColumn item:(id)item {
    NSTableCellView *view;

    KeyboardShortcutViewItem *viewItem = item;

    if (viewItem.children != nil) {
        if ([tableColumn.identifier isEqualToString:@"TextCell1"]) {
            view = [outlineView makeViewWithIdentifier:@"Group" owner:self];
            if (view == nil) {
                view = [[NSTableCellView alloc] initWithFrame:NSMakeRect (0, 0, 373, 18)];
                view.identifier = @"Group";
                NSTextField *tf = [NSTextField labelWithString:@""];
                tf.translatesAutoresizingMaskIntoConstraints = NO;
                tf.font = [NSFont boldSystemFontOfSize:NSFont.smallSystemFontSize];
                tf.lineBreakMode = NSLineBreakByTruncatingTail;
                [view addSubview:tf];
                view.textField = tf;
                [NSLayoutConstraint activateConstraints:@[
                    [tf.leadingAnchor constraintEqualToAnchor:view.leadingAnchor],
                    [tf.trailingAnchor constraintEqualToAnchor:view.trailingAnchor],
                    [tf.centerYAnchor constraintEqualToAnchor:view.centerYAnchor],
                ]];
            }
            view.textField.stringValue = viewItem.displayText;
        }
    }
    else {
        view = [outlineView makeViewWithIdentifier:tableColumn.identifier owner:self];
        if (view == nil) {
            if ([tableColumn.identifier isEqualToString:@"TextCell1"]) {
                view = [self createNameCellView];
            }
            else if ([tableColumn.identifier isEqualToString:@"TextCell2"]) {
                view = [[NSTableCellView alloc] initWithFrame:NSMakeRect (0, 0, 80, 18)];
                view.identifier = @"TextCell2";
                KeyboardShortcutTextField *tf = [[KeyboardShortcutTextField alloc] initWithFrame:NSMakeRect (0, 1, 80, 16)];
                tf.translatesAutoresizingMaskIntoConstraints = NO;
                tf.bordered = NO;
                tf.drawsBackground = NO;
                tf.editable = YES;
                tf.selectable = YES;
                tf.alignment = NSTextAlignmentCenter;
                tf.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];
                tf.lineBreakMode = NSLineBreakByTruncatingTail;
                [view addSubview:tf];
                view.textField = tf;
                [NSLayoutConstraint activateConstraints:@[
                    [tf.leadingAnchor constraintEqualToAnchor:view.leadingAnchor],
                    [tf.trailingAnchor constraintEqualToAnchor:view.trailingAnchor],
                    [tf.centerYAnchor constraintEqualToAnchor:view.centerYAnchor],
                ]];
            }
            else if ([tableColumn.identifier isEqualToString:@"ImageCell"]) {
                view = [[NSTableCellView alloc] initWithFrame:NSMakeRect (0, 0, 16, 16)];
                view.identifier = @"ImageCell";
                NSImageView *iv = [[NSImageView alloc] initWithFrame:NSMakeRect (0, 0, 16, 16)];
                iv.translatesAutoresizingMaskIntoConstraints = NO;
                iv.imageScaling = NSImageScaleProportionallyDown;
                [view addSubview:iv];
                view.imageView = iv;
                [NSLayoutConstraint activateConstraints:@[
                    [iv.leadingAnchor constraintEqualToAnchor:view.leadingAnchor],
                    [iv.centerYAnchor constraintEqualToAnchor:view.centerYAnchor],
                    [iv.widthAnchor constraintEqualToConstant:16],
                    [iv.heightAnchor constraintEqualToConstant:16],
                ]];
            }
        }

        int is_modified = ddb_keyboard_shortcut_is_modified (viewItem.shortcut);
        if (is_modified) {
            view.textField.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize weight:NSFontWeightBold];
        }
        else {
            view.textField.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];
        }
        view.textField.textColor = viewItem.isMissing ? NSColor.tertiaryLabelColor : NSColor.controlTextColor;

        if ([tableColumn.identifier isEqualToString:@"TextCell1"]) {
            view.textField.stringValue = viewItem.displayText;
            NSTextField *detailTextField = ((KeyboardShortcutNameCellView *)view).detailTextField;
            detailTextField.stringValue = viewItem.detailText ?: @"";
            detailTextField.textColor = viewItem.isMissing ? NSColor.tertiaryLabelColor : NSColor.secondaryLabelColor;
        }
        else if ([tableColumn.identifier isEqualToString:@"TextCell2"]) {
            view.textField.stringValue = [self displayStringOfShortcut:viewItem.shortcut];
            view.textField.delegate = self;
        }
        else if ([tableColumn.identifier isEqualToString:@"ImageCell"]) {
            if ([self.model shortcutsInConflictWithShortcut:viewItem.shortcut].count != 0) {
                view.imageView.image = [NSImage imageNamed:@"NSCaution"];
            }
            else {
                view.imageView.image = nil;
            }
        }
    }

    return view;
}

- (NSTableRowView *)outlineView:(NSOutlineView *)outlineView rowViewForItem:(id)item {
    KeyboardShortcutViewItem *viewItem = item;

    if (viewItem.children != nil) {
        return [BorderedTableRowView new];
    }
    else {
        return [NSTableRowView new];
    }
}

#pragma mark - KeyboardShortcutTextFieldDelegate

- (void)textFieldDidAssignShortcut:(KeyboardShortcutTextField *)textField {
    [self.view.window makeFirstResponder:self.outlineView];

    NSInteger row = [self.outlineView rowForView:textField];
    if (row == -1) {
        return;
    }
    KeyboardShortcutViewItem *viewItem = [self.outlineView itemAtRow:row];
    NSString *identifier = viewItem.identifier;

    [self.model updateShortcut:viewItem.shortcut keyCharacter:textField.key modifiers:textField.modifierFlags];
    [self reloadSelecting:identifier];
}

@end
