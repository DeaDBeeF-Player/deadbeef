/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2025 Oleksiy Yakovenko and other contributors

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

#import "EditMultipleValuesWindowController.h"
#import "Localization.h"

@interface EditMultipleValuesWindowController ()

@end

@implementation EditMultipleValuesWindowController

- (NSNibName)windowNibName {
    return @"";
}

- (void)loadWindow {
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable | NSWindowStyleMaskUtilityWindow;
    NSPanel *panel = [[NSPanel alloc] initWithContentRect:NSMakeRect (167, 107, 419, 328)
                                                styleMask:styleMask
                                                  backing:NSBackingStoreBuffered
                                                    defer:NO];
    panel.title = _(@"Edit Value");
    panel.allowsToolTipsWhenApplicationIsInactive = NO;
    panel.autorecalculatesKeyViewLoop = NO;
    panel.hidesOnDeactivate = YES;
    panel.releasedWhenClosed = NO;
    panel.contentMinSize = NSMakeSize (412, 237);

    NSView *contentView = panel.contentView;

    NSTextField *fieldNameLabel = [NSTextField labelWithString:_(@"Field name:")];
    fieldNameLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [fieldNameLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [fieldNameLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSTextField *multiValueFieldName = [NSTextField textFieldWithString:@""];
    multiValueFieldName.translatesAutoresizingMaskIntoConstraints = NO;
    multiValueFieldName.editable = NO;
    multiValueFieldName.selectable = YES;
    multiValueFieldName.usesSingleLineMode = YES;
    multiValueFieldName.lineBreakMode = NSLineBreakByClipping;
    multiValueFieldName.cell.scrollable = YES;
    [multiValueFieldName setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSTabView *multiValueTabView = [[NSTabView alloc] initWithFrame:NSMakeRect (13, 40, 393, 219)];
    multiValueTabView.translatesAutoresizingMaskIntoConstraints = NO;

    // Tab 1: Single Value
    NSTabViewItem *singleItem = [[NSTabViewItem alloc] initWithIdentifier:@"singleValue"];
    singleItem.label = _(@"Single Value");
    NSView *singleView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 373, 173)];
    NSScrollView *singleScrollView = [NSTextView scrollableTextView];
    singleScrollView.translatesAutoresizingMaskIntoConstraints = NO;
    singleScrollView.borderType = NSBezelBorder;
    singleScrollView.hasVerticalScroller = YES;
    singleScrollView.hasHorizontalScroller = NO;

    NSTextView *multiValueSingle = singleScrollView.documentView;
    multiValueSingle.importsGraphics = NO;
    multiValueSingle.verticallyResizable = YES;
    multiValueSingle.usesFontPanel = YES;
    multiValueSingle.usesFindPanel = YES;
    multiValueSingle.continuousSpellCheckingEnabled = YES;
    multiValueSingle.allowsUndo = YES;
    multiValueSingle.usesRuler = YES;
    multiValueSingle.automaticQuoteSubstitutionEnabled = YES;
    multiValueSingle.automaticDashSubstitutionEnabled = YES;
    multiValueSingle.smartInsertDeleteEnabled = YES;
    multiValueSingle.textColor = NSColor.textColor;
    multiValueSingle.backgroundColor = NSColor.textBackgroundColor;

    [singleView addSubview:singleScrollView];
    [NSLayoutConstraint activateConstraints:@[
        [singleScrollView.topAnchor constraintEqualToAnchor:singleView.topAnchor],
        [singleScrollView.leadingAnchor constraintEqualToAnchor:singleView.leadingAnchor],
        [singleScrollView.trailingAnchor constraintEqualToAnchor:singleView.trailingAnchor],
        [singleScrollView.bottomAnchor constraintEqualToAnchor:singleView.bottomAnchor],
    ]];
    singleItem.view = singleView;
    [multiValueTabView addTabViewItem:singleItem];

    // Tab 2: Individual Values
    NSTabViewItem *individualItem = [[NSTabViewItem alloc] initWithIdentifier:@"individualValues"];
    individualItem.label = _(@"Individual Values");
    NSView *individualView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 373, 173)];
    NSScrollView *tableScrollView = [[NSScrollView alloc] initWithFrame:NSMakeRect (0, 0, 373, 173)];
    tableScrollView.translatesAutoresizingMaskIntoConstraints = NO;
    tableScrollView.borderType = NSBezelBorder;
    tableScrollView.hasVerticalScroller = YES;
    tableScrollView.hasHorizontalScroller = YES;
    tableScrollView.autohidesScrollers = YES;

    NSTableView *multiValueTableView = [[NSTableView alloc] initWithFrame:NSMakeRect (0, 0, 377, 143)];
    multiValueTableView.columnAutoresizingStyle = NSTableViewLastColumnOnlyAutoresizingStyle;
    multiValueTableView.allowsColumnReordering = NO;
    multiValueTableView.allowsColumnSelection = YES;
    multiValueTableView.allowsMultipleSelection = NO;
    multiValueTableView.autosaveName = @"EditMultipleValuesSave";
    multiValueTableView.intercellSpacing = NSMakeSize (3, 2);
    multiValueTableView.gridColor = NSColor.separatorColor;

    NSTableColumn *indexCol = [[NSTableColumn alloc] initWithIdentifier:@"Index"];
    indexCol.title = @"#";
    indexCol.width = 40;
    indexCol.minWidth = 40;
    indexCol.maxWidth = 1000;
    indexCol.resizingMask = NSTableColumnAutoresizingMask | NSTableColumnUserResizingMask;
    [multiValueTableView addTableColumn:indexCol];

    NSTableColumn *itemCol = [[NSTableColumn alloc] initWithIdentifier:@"Item"];
    itemCol.title = _(@"Item");
    itemCol.width = 155;
    itemCol.minWidth = 40;
    itemCol.maxWidth = 1000;
    itemCol.resizingMask = NSTableColumnAutoresizingMask | NSTableColumnUserResizingMask;
    [multiValueTableView addTableColumn:itemCol];

    NSTableColumn *fieldCol = [[NSTableColumn alloc] initWithIdentifier:@"Field"];
    fieldCol.title = _(@"Field");
    fieldCol.width = 135;
    fieldCol.minWidth = 10;
    fieldCol.resizingMask = NSTableColumnAutoresizingMask | NSTableColumnUserResizingMask;
    [multiValueTableView addTableColumn:fieldCol];

    tableScrollView.documentView = multiValueTableView;
    [individualView addSubview:tableScrollView];
    [NSLayoutConstraint activateConstraints:@[
        [tableScrollView.topAnchor constraintEqualToAnchor:individualView.topAnchor],
        [tableScrollView.leadingAnchor constraintEqualToAnchor:individualView.leadingAnchor],
        [tableScrollView.trailingAnchor constraintEqualToAnchor:individualView.trailingAnchor],
        [tableScrollView.bottomAnchor constraintEqualToAnchor:individualView.bottomAnchor],
    ]];
    individualItem.view = individualView;
    [multiValueTabView addTabViewItem:individualItem];
    [multiValueTabView selectTabViewItem:individualItem];

    NSTextField *hintLabel = [NSTextField labelWithString:_(@"Use ; character to separate multiple values.")];
    hintLabel.translatesAutoresizingMaskIntoConstraints = NO;
    hintLabel.font = [NSFont systemFontOfSize:11];
    [hintLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [hintLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *cancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(cancelEditMultipleValuesPanel:)];
    cancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    cancelButton.keyEquivalent = @"\033";
    [cancelButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *okButton = [NSButton buttonWithTitle:_(@"OK") target:self action:@selector(okEditMultipleValuesAction:)];
    okButton.translatesAutoresizingMaskIntoConstraints = NO;
    [okButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    [contentView addSubview:fieldNameLabel];
    [contentView addSubview:multiValueFieldName];
    [contentView addSubview:multiValueTabView];
    [contentView addSubview:hintLabel];
    [contentView addSubview:cancelButton];
    [contentView addSubview:okButton];

    [NSLayoutConstraint activateConstraints:@[
        [fieldNameLabel.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:20],
        [fieldNameLabel.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [fieldNameLabel.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],

        [multiValueFieldName.topAnchor constraintEqualToAnchor:fieldNameLabel.bottomAnchor constant:8],
        [multiValueFieldName.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [multiValueFieldName.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],

        [multiValueTabView.topAnchor constraintEqualToAnchor:multiValueFieldName.bottomAnchor constant:8],
        [multiValueTabView.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:13],
        [multiValueTabView.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-13],

        [okButton.topAnchor constraintEqualToAnchor:multiValueTabView.bottomAnchor constant:8],
        [okButton.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [okButton.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-20],

        [cancelButton.trailingAnchor constraintEqualToAnchor:okButton.leadingAnchor constant:-12],
        [cancelButton.firstBaselineAnchor constraintEqualToAnchor:okButton.firstBaselineAnchor],

        [hintLabel.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [hintLabel.trailingAnchor constraintLessThanOrEqualToAnchor:cancelButton.leadingAnchor constant:-8],
        [hintLabel.centerYAnchor constraintEqualToAnchor:okButton.centerYAnchor],
    ]];

    self.multiValueFieldName = multiValueFieldName;
    self.multiValueTabView = multiValueTabView;
    self.multiValueSingle = multiValueSingle;
    self.multiValueTableView = multiValueTableView;
    self.window = panel;
}

- (void)windowDidLoad {
    [super windowDidLoad];
    
}

- (IBAction)cancelEditMultipleValuesPanel:(id)sender {
    [self.delegate editMultipleValuedDidEndWithResponse:NSModalResponseCancel];
}

- (IBAction)okEditMultipleValuesAction:(id)sender {
    // the button doesn't take the focus, so a value in the table can still be edited
    [self.window makeFirstResponder:nil];
    [self.delegate editMultipleValuedDidEndWithResponse:NSModalResponseOK];
}

@end
