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

#import <objc/runtime.h>
#import "AddShortcutActionWindowController.h"
#import "BorderedTableRowView.h"
#import "Localization.h"

@interface AddShortcutActionWindowController () <NSOutlineViewDelegate, NSOutlineViewDataSource, NSSearchFieldDelegate>

@property (nonatomic) NSArray<KeyboardShortcutActionGroup *> *groups;
/// Those which match the search
@property (nonatomic) NSArray<KeyboardShortcutActionGroup *> *visibleGroups;

@property (nonatomic) NSSearchField *searchField;
@property (nonatomic) NSOutlineView *outlineView;
@property (nonatomic) NSTextField *contextLabel;
@property (nonatomic) NSPopUpButton *contextPopUp;
@property (nonatomic) NSButton *addButton;

@end

@implementation AddShortcutActionWindowController

- (instancetype)initWithGroups:(NSArray<KeyboardShortcutActionGroup *> *)groups {
    self = [super initWithWindow:nil];
    if (self != nil) {
        _groups = groups.copy;
        _visibleGroups = _groups;
    }
    return self;
}

- (NSNibName)windowNibName {
    return @"";
}

- (void)loadWindow {
    NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect (0, 0, 440, 420)
                                                   styleMask:NSWindowStyleMaskTitled
                                                     backing:NSBackingStoreBuffered
                                                       defer:YES];
    window.title = _(@"Add Action");
    window.releasedWhenClosed = NO;
    NSView *content = window.contentView;

    NSTextField *titleLabel = [NSTextField labelWithString:_(@"Add Action")];
    titleLabel.font = [NSFont boldSystemFontOfSize:NSFont.systemFontSize];

    NSSearchField *searchField = [[NSSearchField alloc] initWithFrame:NSMakeRect (0, 0, 400, 24)];
    searchField.placeholderString = _(@"Search");
    searchField.delegate = self;

    NSScrollView *scrollView = [[NSScrollView alloc] initWithFrame:NSMakeRect (0, 0, 400, 252)];
    scrollView.hasVerticalScroller = YES;
    scrollView.autohidesScrollers = YES;
    scrollView.borderType = NSBezelBorder;

    NSOutlineView *outlineView = [[NSOutlineView alloc] initWithFrame:NSMakeRect (0, 0, 398, 250)];
    outlineView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    outlineView.headerView = nil;
    outlineView.columnAutoresizingStyle = NSTableViewFirstColumnOnlyAutoresizingStyle;
    outlineView.style = NSTableViewStyleFullWidth;
    outlineView.allowsMultipleSelection = NO;
    outlineView.rowHeight = 18;
    outlineView.rowSizeStyle = NSTableViewRowSizeStyleCustom;
    outlineView.indentationPerLevel = 20;
    outlineView.autoresizesOutlineColumn = NO;
    outlineView.dataSource = self;
    outlineView.delegate = self;
    outlineView.target = self;
    outlineView.doubleAction = @selector(doubleClickAction:);

    NSTableColumn *column = [[NSTableColumn alloc] initWithIdentifier:@"Action"];
    column.width = 370;
    column.maxWidth = 1000;
    column.resizingMask = NSTableColumnAutoresizingMask;
    [outlineView addTableColumn:column];
    outlineView.outlineTableColumn = column;
    scrollView.documentView = outlineView;

    NSTextField *contextLabel = [NSTextField labelWithString:_(@"Apply to")];
    [contextLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];
    NSPopUpButton *contextPopUp = [[NSPopUpButton alloc] initWithFrame:NSMakeRect (0, 0, 180, 25) pullsDown:NO];

    NSButton *cancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(cancelAction:)];
    cancelButton.keyEquivalent = @"\x1b";
    NSButton *addButton = [NSButton buttonWithTitle:_(@"Add") target:self action:@selector(addAction:)];
    addButton.keyEquivalent = @"\r";

    for (NSView *view in @[titleLabel, searchField, scrollView, contextLabel, contextPopUp, cancelButton, addButton]) {
        view.translatesAutoresizingMaskIntoConstraints = NO;
        [content addSubview:view];
    }

    [NSLayoutConstraint activateConstraints:@[
        [content.widthAnchor constraintEqualToConstant:440],
        [content.heightAnchor constraintEqualToConstant:420],

        [titleLabel.topAnchor constraintEqualToAnchor:content.topAnchor constant:18],
        [titleLabel.leadingAnchor constraintEqualToAnchor:content.leadingAnchor constant:20],
        [titleLabel.trailingAnchor constraintLessThanOrEqualToAnchor:content.trailingAnchor constant:-20],

        [searchField.topAnchor constraintEqualToAnchor:titleLabel.bottomAnchor constant:10],
        [searchField.leadingAnchor constraintEqualToAnchor:content.leadingAnchor constant:20],
        [searchField.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-20],

        [scrollView.topAnchor constraintEqualToAnchor:searchField.bottomAnchor constant:10],
        [scrollView.leadingAnchor constraintEqualToAnchor:content.leadingAnchor constant:20],
        [scrollView.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-20],

        [contextPopUp.topAnchor constraintEqualToAnchor:scrollView.bottomAnchor constant:12],
        [contextPopUp.leadingAnchor constraintEqualToAnchor:contextLabel.trailingAnchor constant:8],
        [contextPopUp.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-20],
        [contextLabel.leadingAnchor constraintEqualToAnchor:content.leadingAnchor constant:20],
        [contextLabel.firstBaselineAnchor constraintEqualToAnchor:contextPopUp.firstBaselineAnchor],

        [addButton.topAnchor constraintEqualToAnchor:contextPopUp.bottomAnchor constant:16],
        [addButton.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-20],
        [addButton.bottomAnchor constraintEqualToAnchor:content.bottomAnchor constant:-16],
        [addButton.widthAnchor constraintGreaterThanOrEqualToConstant:80],
        [cancelButton.trailingAnchor constraintEqualToAnchor:addButton.leadingAnchor constant:-12],
        [cancelButton.centerYAnchor constraintEqualToAnchor:addButton.centerYAnchor],
        [cancelButton.widthAnchor constraintGreaterThanOrEqualToConstant:80],
    ]];

    window.initialFirstResponder = searchField;
    self.searchField = searchField;
    self.outlineView = outlineView;
    self.contextLabel = contextLabel;
    self.contextPopUp = contextPopUp;
    self.addButton = addButton;
    self.window = window;

    [self reload];
}

- (void)beginSheetForWindow:(NSWindow *)parentWindow completionHandler:(void (^)(KeyboardShortcutAction *_Nullable, ddb_action_context_t))completionHandler {
    NSWindow *sheet = self.window;
    [parentWindow beginSheet:sheet completionHandler:^(NSModalResponse returnCode) {
        [sheet orderOut:nil];
        KeyboardShortcutAction *action = returnCode == NSModalResponseOK ? self.selectedAction : nil;
        completionHandler (action, action != nil ? self.selectedContext : DDB_ACTION_CTX_MAIN);
    }];
    [sheet makeFirstResponder:self.searchField];
}

#pragma mark - State

- (nullable KeyboardShortcutAction *)selectedAction {
    NSInteger row = self.outlineView.selectedRow;
    id item = row == -1 ? nil : [self.outlineView itemAtRow:row];
    return [item isKindOfClass:KeyboardShortcutAction.class] ? item : nil;
}

- (ddb_action_context_t)selectedContext {
    NSArray<NSNumber *> *contexts = self.selectedAction.contexts;
    NSInteger index = self.contextPopUp.indexOfSelectedItem;
    if (!self.selectedAction.worksOnTracks || index < 0 || index >= (NSInteger)contexts.count) {
        index = 0;
    }
    return (ddb_action_context_t)contexts[index].intValue;
}

- (void)reload {
    [self.outlineView reloadData];
    [self.outlineView expandItem:nil expandChildren:YES];

    // The first match, for Return to add it. Without a search there is nothing to prefer.
    BOOL select = self.searchField.stringValue.length != 0 && self.visibleGroups.count != 0;
    if (select) {
        [self.outlineView selectRowIndexes:[NSIndexSet indexSetWithIndex:1] byExtendingSelection:NO];
        [self.outlineView scrollRowToVisible:0];
    }
    else {
        [self.outlineView deselectAll:nil];
    }
    [self updateControls];
}

- (void)updateControls {
    KeyboardShortcutAction *action = self.selectedAction;
    self.addButton.enabled = action != nil;

    // The choice stays when another action is selected, if that one has it too
    NSString *previousTitle = self.contextPopUp.titleOfSelectedItem;
    [self.contextPopUp removeAllItems];
    if (action.worksOnTracks) {
        for (NSNumber *context in action.contexts) {
            NSString *title = [KeyboardShortcutActions displayTextOfContext:(ddb_action_context_t)context.intValue];
            [self.contextPopUp addItemWithTitle:title];
            if ([title isEqualToString:previousTitle]) {
                [self.contextPopUp selectItemWithTitle:title];
            }
        }
    }
    self.contextLabel.hidden = !action.worksOnTracks;
    self.contextPopUp.hidden = !action.worksOnTracks;
}

#pragma mark - Actions

- (void)controlTextDidChange:(NSNotification *)notification {
    NSString *search = self.searchField.stringValue;
    if (search.length == 0) {
        self.visibleGroups = self.groups;
    }
    else {
        NSMutableArray<KeyboardShortcutActionGroup *> *visibleGroups = [NSMutableArray new];
        for (KeyboardShortcutActionGroup *group in self.groups) {
            NSMutableArray<KeyboardShortcutAction *> *actions = [NSMutableArray new];
            for (KeyboardShortcutAction *action in group.actions) {
                if ([action.displayText rangeOfString:search options:NSCaseInsensitiveSearch | NSDiacriticInsensitiveSearch].location != NSNotFound) {
                    [actions addObject:action];
                }
            }
            if (actions.count != 0) {
                [visibleGroups addObject:[[KeyboardShortcutActionGroup alloc] initWithTitle:group.title actions:actions]];
            }
        }
        self.visibleGroups = visibleGroups;
    }
    [self reload];
}

/// The arrows go through the matches while the search is typed, and Return adds the selected one
- (BOOL)control:(NSControl *)control textView:(NSTextView *)textView doCommandBySelector:(SEL)commandSelector {
    if (sel_isEqual (commandSelector, @selector(insertNewline:))) {
        [self addAction:control];
        return YES;
    }
    if (sel_isEqual (commandSelector, @selector(moveDown:))) {
        [self moveSelectionBy:1];
        return YES;
    }
    if (sel_isEqual (commandSelector, @selector(moveUp:))) {
        [self moveSelectionBy:-1];
        return YES;
    }
    return NO;
}

- (void)moveSelectionBy:(NSInteger)step {
    NSInteger row = self.outlineView.selectedRow + step;
    while (row >= 0 && row < self.outlineView.numberOfRows) {
        if ([[self.outlineView itemAtRow:row] isKindOfClass:KeyboardShortcutAction.class]) {
            [self.outlineView selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO];
            [self.outlineView scrollRowToVisible:row];
            return;
        }
        row += step; // a group
    }
}

- (void)doubleClickAction:(id)sender {
    if (self.outlineView.clickedRow != -1 && self.outlineView.clickedRow == self.outlineView.selectedRow) {
        [self addAction:sender];
    }
}

- (void)addAction:(id)sender {
    if (self.selectedAction != nil) {
        [self.window.sheetParent endSheet:self.window returnCode:NSModalResponseOK];
    }
}

- (void)cancelAction:(id)sender {
    [self.window.sheetParent endSheet:self.window returnCode:NSModalResponseCancel];
}

#pragma mark - NSOutlineViewDataSource

- (NSInteger)outlineView:(NSOutlineView *)outlineView numberOfChildrenOfItem:(id)item {
    if (item == nil) {
        return self.visibleGroups.count;
    }
    return [item isKindOfClass:KeyboardShortcutActionGroup.class] ? ((KeyboardShortcutActionGroup *)item).actions.count : 0;
}

- (id)outlineView:(NSOutlineView *)outlineView child:(NSInteger)index ofItem:(id)item {
    if (item == nil) {
        return self.visibleGroups[index];
    }
    return ((KeyboardShortcutActionGroup *)item).actions[index];
}

- (BOOL)outlineView:(NSOutlineView *)outlineView isItemExpandable:(id)item {
    return [item isKindOfClass:KeyboardShortcutActionGroup.class];
}

- (BOOL)outlineView:(NSOutlineView *)outlineView shouldSelectItem:(id)item {
    return [item isKindOfClass:KeyboardShortcutAction.class];
}

#pragma mark - NSOutlineViewDelegate

- (void)outlineViewSelectionDidChange:(NSNotification *)notification {
    [self updateControls];
}

- (nullable NSView *)outlineView:(NSOutlineView *)outlineView viewForTableColumn:(nullable NSTableColumn *)tableColumn item:(id)item {
    BOOL isGroup = [item isKindOfClass:KeyboardShortcutActionGroup.class];
    NSString *identifier = isGroup ? @"Group" : @"Action";

    NSTableCellView *view = [outlineView makeViewWithIdentifier:identifier owner:self];
    if (view == nil) {
        view = [[NSTableCellView alloc] initWithFrame:NSMakeRect (0, 0, 370, 18)];
        view.identifier = identifier;
        NSTextField *textField = [NSTextField labelWithString:@""];
        textField.translatesAutoresizingMaskIntoConstraints = NO;
        textField.font = isGroup ? [NSFont boldSystemFontOfSize:NSFont.smallSystemFontSize] : [NSFont systemFontOfSize:NSFont.smallSystemFontSize];
        textField.lineBreakMode = NSLineBreakByTruncatingTail;
        [view addSubview:textField];
        view.textField = textField;
        [NSLayoutConstraint activateConstraints:@[
            [textField.leadingAnchor constraintEqualToAnchor:view.leadingAnchor],
            [textField.trailingAnchor constraintEqualToAnchor:view.trailingAnchor],
            [textField.centerYAnchor constraintEqualToAnchor:view.centerYAnchor],
        ]];
    }
    view.textField.stringValue = isGroup ? ((KeyboardShortcutActionGroup *)item).title : ((KeyboardShortcutAction *)item).displayText;
    return view;
}

- (NSTableRowView *)outlineView:(NSOutlineView *)outlineView rowViewForItem:(id)item {
    return [item isKindOfClass:KeyboardShortcutActionGroup.class] ? [BorderedTableRowView new] : [NSTableRowView new];
}

@end
