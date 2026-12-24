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

#import "KeyboardShortcutConverter.h"
#import "KeyboardShortcutEditorViewController.h"
#import "KeyboardShortcutTextField.h"
#import "Localization.h"
#import "BorderedTableRowView.h"

@interface KeyboardShortcutEditorViewController () <NSOutlineViewDelegate, NSOutlineViewDataSource, KeyboardShortcutTextFieldDelegate>
@property (weak) IBOutlet NSOutlineView *outlineView;

@property (nonatomic, nullable) KeyboardShortcutViewItem *viewItem;

@end

@implementation KeyboardShortcutEditorViewController

- (void)loadView {
    NSView *rootView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 550, 272)];

    NSButton *resetButton = [NSButton buttonWithTitle:_(@"Reset to Defaults") target:self action:@selector(resetToDefaultsAction:)];
    resetButton.translatesAutoresizingMaskIntoConstraints = NO;
    [resetButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSScrollView *scrollView = [[NSScrollView alloc] initWithFrame:NSMakeRect (0, 0, 550, 236)];
    scrollView.translatesAutoresizingMaskIntoConstraints = NO;
    scrollView.hasVerticalScroller = YES;
    scrollView.hasHorizontalScroller = YES;
    scrollView.autohidesScrollers = YES;
    scrollView.borderType = NSBezelBorder;

    NSOutlineView *outlineView = [[NSOutlineView alloc] initWithFrame:NSMakeRect (0, 0, 548, 234)];
    outlineView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    outlineView.headerView = nil;
    outlineView.columnAutoresizingStyle = NSTableViewFirstColumnOnlyAutoresizingStyle;
    outlineView.style = NSTableViewStyleFullWidth;
    outlineView.allowsColumnReordering = NO;
    outlineView.allowsMultipleSelection = NO;
    outlineView.rowHeight = 18;
    outlineView.rowSizeStyle = NSTableViewRowSizeStyleCustom;
    outlineView.intercellSpacing = NSMakeSize (17, 0);
    outlineView.indentationPerLevel = 96;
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
    col1.width = 455 - shortcutColumnWidth;
    col1.minWidth = 455 - shortcutColumnWidth;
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

    [rootView addSubview:scrollView];
    [rootView addSubview:resetButton];

    [NSLayoutConstraint activateConstraints:@[
        [resetButton.topAnchor constraintEqualToAnchor:rootView.topAnchor constant:8],
        [resetButton.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-20],

        [scrollView.topAnchor constraintEqualToAnchor:resetButton.bottomAnchor constant:8],
        [scrollView.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor],
        [scrollView.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor],
        [scrollView.bottomAnchor constraintEqualToAnchor:rootView.bottomAnchor],
    ]];

    self.outlineView = outlineView;
    self.view = rootView;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    [self.outlineView expandItem:nil expandChildren:YES];
}

- (void)updateWithViewItem:(KeyboardShortcutViewItem *)viewItem {
    self.viewItem = viewItem;
    [self.outlineView reloadData];
    [self.outlineView expandItem:nil expandChildren:YES];
}

- (void)delete:(id)sender {
    NSInteger row = self.outlineView.selectedRow;
    if (row == -1) {
        return;
    }

    KeyboardShortcutViewItem *viewItem = [self.outlineView itemAtRow:row];
    if (viewItem != nil) {
        if (ddb_keyboard_shortcut_is_modified(viewItem.shortcut)
            && !strcmp (ddb_keyboard_shortcut_get_key_character(viewItem.shortcut), "")) {
            NSString *keyCharacter = @(ddb_keyboard_shortcut_get_default_key_character(viewItem.shortcut) ?: "");
            NSEventModifierFlags modifiers = [KeyboardShortcutConverter.shared appKitModifiersFromDdbModifiers:ddb_keyboard_shortcut_get_default_key_modifiers(viewItem.shortcut)];

            [self.model updateShortcut:viewItem.shortcut keyCharacter:keyCharacter modifiers:modifiers];
        }
        else {
            [self.model updateShortcut:viewItem.shortcut keyCharacter:@"" modifiers:0];
        }

        [self.outlineView reloadData];
        [self.outlineView selectRow:row byExtendingSelection:NO];
    }
}

- (IBAction)resetToDefaultsAction:(id)sender {
    NSInteger row = self.outlineView.selectedRow;
    [self.model resetAllShortcutsToDefaults];
    [self.outlineView reloadData];
    if (row != -1) {
        [self.outlineView selectRow:row byExtendingSelection:NO];
    }
}

#pragma mark - NSOutlineViewDataSource

- (NSInteger)outlineView:(NSOutlineView *)outlineView numberOfChildrenOfItem:(id)item {
    KeyboardShortcutViewItem *viewItem = item;
    if (item == nil) {
        viewItem = self.viewItem;
    }
    return viewItem.children.count;
}

- (id)outlineView:(NSOutlineView *)outlineView child:(NSInteger)index ofItem:(id)item {
    KeyboardShortcutViewItem *viewItem = item;
    if (item == nil) {
        viewItem = self.viewItem;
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
            view.textField.stringValue = [NSString stringWithFormat:_(@"%@ Menu"), viewItem.displayText];
        }
    }
    else {
        view = [outlineView makeViewWithIdentifier:tableColumn.identifier owner:self];
        if (view == nil) {
            if ([tableColumn.identifier isEqualToString:@"TextCell1"]) {
                view = [[NSTableCellView alloc] initWithFrame:NSMakeRect (0, 0, 373, 18)];
                view.identifier = @"TextCell1";
                NSTextField *tf = [NSTextField labelWithString:@""];
                tf.translatesAutoresizingMaskIntoConstraints = NO;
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

        if ([tableColumn.identifier isEqualToString:@"TextCell1"]) {
            view.textField.stringValue = viewItem.displayText;
        }
        else if ([tableColumn.identifier isEqualToString:@"TextCell2"]) {
            NSString *keyCharacter = @(ddb_keyboard_shortcut_get_key_character (viewItem.shortcut));
            NSEventModifierFlags keyModifiers = [KeyboardShortcutConverter.shared appKitModifiersFromDdbModifiers:ddb_keyboard_shortcut_get_key_modifiers(viewItem.shortcut)];

            NSString *keyCombination = [KeyboardShortcutConverter.shared keyCombinationDisplayStringFromKeyEquivalent:keyCharacter modifierMask:keyModifiers];
            view.textField.stringValue = keyCombination ?: @"";
            view.textField.delegate = self;
        }
        else if ([tableColumn.identifier isEqualToString:@"ImageCell"]) {
            if ([self.model shortcutHasDuplicates:viewItem.shortcut]) {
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

    [self.model updateShortcut:viewItem.shortcut keyCharacter:textField.key modifiers:textField.modifierFlags];

    [self.outlineView reloadData];
    [self.outlineView selectRow:row byExtendingSelection:NO];
}

@end
