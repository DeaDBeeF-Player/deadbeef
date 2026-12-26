//
//  ScriptableNodeEditorViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 4/24/19.
//  Copyright © 2019 Oleksiy Yakovenko. All rights reserved.
//

#import "ScriptableNodeEditorViewController.h"
#import "FlippedClipView.h"
#import "Localization.h"
#import "PropertySheetContentView.h"
#import "PropertySheetViewController.h"
#import "ScriptablePropertySheetDataSource.h"
#import "ScriptableNodeEditorWindowController.h"
#include "scriptable/scriptable_localized.h"

#pragma mark - ScriptableNodeCellView

/// A row of a list whose items can be switched on and off
@interface ScriptableNodeCellView : NSTableCellView

@property (weak) NSButton *enabledButton;

@end

@implementation ScriptableNodeCellView
@end

#pragma mark - ScriptableNodeEditorViewController

@interface ScriptableNodeEditorViewController () <ScriptableItemDelegate,NSMenuDelegate,NSTableViewDelegate,NSTextFieldDelegate>

@property (unsafe_unretained) IBOutlet NSTableView *nodeList;
@property (strong) IBOutlet NSPanel *propertiesPanel;
@property (weak) IBOutlet NSButton *propertiesPanelResetButton;
@property (strong) IBOutlet PropertySheetViewController *propertiesViewController;
@property ScriptablePropertySheetDataSource *propertiesDataSource;
@property (weak) IBOutlet NSSegmentedControl *segmentedControl;
@property (weak) IBOutlet NSSegmentedControl *customButtonsSegmentedControl;

// for recursion
@property ScriptableNodeEditorWindowController *nodeEditorWindowController;
@property ScriptableTableDataSource *nodeDataSource;

@property (nonatomic,readonly) BOOL addEnabled;
@property (nonatomic,readonly) BOOL removeEnabled;
@property (nonatomic,readonly) BOOL configureEnabled;
@property (nonatomic,readonly) BOOL duplicateEnabled;

@end

@implementation ScriptableNodeEditorViewController

- (void)loadView {
    NSView *rootView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 338, 181)];
    rootView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;

    NSScrollView *scrollView = [[NSScrollView alloc] initWithFrame:NSMakeRect (0, 20, 318, 161)];
    scrollView.translatesAutoresizingMaskIntoConstraints = NO;
    scrollView.hasVerticalScroller = YES;
    scrollView.hasHorizontalScroller = YES;
    scrollView.autohidesScrollers = YES;
    scrollView.borderType = NSBezelBorder;

    NSTableView *nodeList = [[NSTableView alloc] initWithFrame:NSMakeRect (0, 0, 316, 159)];
    nodeList.headerView = nil;
    nodeList.columnAutoresizingStyle = NSTableViewLastColumnOnlyAutoresizingStyle;
    nodeList.allowsColumnSelection = YES;
    nodeList.allowsMultipleSelection = NO;
    nodeList.rowHeight = 17;
    nodeList.rowSizeStyle = NSTableViewRowSizeStyleCustom;
    nodeList.intercellSpacing = NSMakeSize (3, 2);
    nodeList.delegate = self;

    NSTableColumn *column = [[NSTableColumn alloc] initWithIdentifier:@"node"];
    column.editable = NO;
    column.width = 304;
    column.minWidth = 40;
    column.maxWidth = 1000;
    column.resizingMask = NSTableColumnAutoresizingMask;
    [nodeList addTableColumn:column];

    scrollView.documentView = nodeList;

    NSButton *bottomBarBackground = [[NSButton alloc] initWithFrame:NSZeroRect];
    bottomBarBackground.translatesAutoresizingMaskIntoConstraints = NO;
    bottomBarBackground.bezelStyle = NSBezelStyleSmallSquare;
    bottomBarBackground.title = @"";
    bottomBarBackground.refusesFirstResponder = YES;
    bottomBarBackground.enabled = NO;

    NSSegmentedControl *segmentedControl = [[NSSegmentedControl alloc] initWithFrame:NSZeroRect];
    segmentedControl.translatesAutoresizingMaskIntoConstraints = NO;
    segmentedControl.segmentStyle = NSSegmentStyleSmallSquare;
    segmentedControl.trackingMode = NSSegmentSwitchTrackingMomentary;
    segmentedControl.segmentCount = 4;
    [segmentedControl setImage:[NSImage imageNamed:NSImageNameAddTemplate] forSegment:0];
    [segmentedControl setToolTip:_(@"Add") forSegment:0];
    [segmentedControl setWidth:30 forSegment:0];
    [segmentedControl setImage:[NSImage imageNamed:NSImageNameRemoveTemplate] forSegment:1];
    [segmentedControl setToolTip:_(@"Remove") forSegment:1];
    [segmentedControl setWidth:30 forSegment:1];
    [segmentedControl setImage:[NSImage imageNamed:NSImageNameActionTemplate] forSegment:2];
    [segmentedControl setToolTip:_(@"Configure") forSegment:2];
    [segmentedControl setWidth:30 forSegment:2];
    [segmentedControl setImage:[NSImage imageNamed:@"btnduplicateTemplate"] forSegment:3];
    [segmentedControl setToolTip:_(@"Duplicate") forSegment:3];
    [segmentedControl setWidth:30 forSegment:3];
    segmentedControl.target = self;
    segmentedControl.action = @selector(segmentedControlAction:);
    [segmentedControl setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSSegmentedControl *customButtonsSegmentedControl = [[NSSegmentedControl alloc] initWithFrame:NSZeroRect];
    customButtonsSegmentedControl.translatesAutoresizingMaskIntoConstraints = NO;
    customButtonsSegmentedControl.segmentStyle = NSSegmentStyleSmallSquare;
    customButtonsSegmentedControl.trackingMode = NSSegmentSwitchTrackingMomentary;
    customButtonsSegmentedControl.segmentCount = 1;
    customButtonsSegmentedControl.hidden = YES;
    [customButtonsSegmentedControl setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [customButtonsSegmentedControl setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    [rootView addSubview:scrollView];
    [rootView addSubview:bottomBarBackground];
    [rootView addSubview:segmentedControl];
    [rootView addSubview:customButtonsSegmentedControl];

    [NSLayoutConstraint activateConstraints:@[
        [scrollView.topAnchor constraintEqualToAnchor:rootView.topAnchor],
        [scrollView.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor],
        [scrollView.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor],

        [bottomBarBackground.topAnchor constraintEqualToAnchor:scrollView.bottomAnchor constant:-1],
        [bottomBarBackground.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor],
        [bottomBarBackground.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor],
        [bottomBarBackground.bottomAnchor constraintEqualToAnchor:rootView.bottomAnchor],
        [bottomBarBackground.heightAnchor constraintEqualToConstant:23],

        [segmentedControl.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor],
        [segmentedControl.topAnchor constraintEqualToAnchor:scrollView.bottomAnchor constant:-1],
        [segmentedControl.bottomAnchor constraintEqualToAnchor:bottomBarBackground.bottomAnchor],

        [customButtonsSegmentedControl.trailingAnchor constraintEqualToAnchor:scrollView.trailingAnchor],
        [customButtonsSegmentedControl.topAnchor constraintEqualToAnchor:segmentedControl.topAnchor],
        [customButtonsSegmentedControl.bottomAnchor constraintEqualToAnchor:segmentedControl.bottomAnchor],
    ]];

    // Property Sheet Panel
    NSWindowStyleMask panelStyleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskUtilityWindow;
    NSPanel *propertiesPanel = [[NSPanel alloc] initWithContentRect:NSMakeRect (167, 107, 591, 300)
                                                          styleMask:panelStyleMask
                                                            backing:NSBackingStoreBuffered
                                                              defer:NO];
    propertiesPanel.title = _(@"Properties");
    propertiesPanel.allowsToolTipsWhenApplicationIsInactive = NO;
    propertiesPanel.autorecalculatesKeyViewLoop = NO;
    propertiesPanel.hidesOnDeactivate = YES;
    propertiesPanel.releasedWhenClosed = NO;
    propertiesPanel.contentMinSize = NSMakeSize (541, 259);

    NSScrollView *sheetScrollView = [[NSScrollView alloc] initWithFrame:NSMakeRect (20, 48, 551, 230)];
    sheetScrollView.translatesAutoresizingMaskIntoConstraints = NO;
    sheetScrollView.hasVerticalScroller = YES;
    sheetScrollView.hasHorizontalScroller = YES;
    sheetScrollView.autohidesScrollers = YES;
    sheetScrollView.borderType = NSBezelBorder;

    FlippedClipView *clipView = [[FlippedClipView alloc] initWithFrame:NSMakeRect (1, 1, 549, 228)];
    sheetScrollView.contentView = clipView;

    PropertySheetContentView *sheetContentView = [[PropertySheetContentView alloc] initWithFrame:NSMakeRect (0, 0, 549, 228)];
    sheetContentView.autoresizingMask = NSViewWidthSizable | NSViewMinYMargin;
    sheetScrollView.documentView = sheetContentView;

    PropertySheetViewController *propertiesViewController = [PropertySheetViewController new];
    propertiesViewController.contentView = sheetContentView;
    propertiesViewController.view = sheetScrollView;

    NSButton *closeButton = [NSButton buttonWithTitle:_(@"Close") target:self action:@selector(configOkAction:)];
    closeButton.translatesAutoresizingMaskIntoConstraints = NO;
    closeButton.keyEquivalent = @"\033";
    [closeButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *resetButton = [NSButton buttonWithTitle:_(@"Reset to Defaults") target:self action:@selector(configResetAction:)];
    resetButton.translatesAutoresizingMaskIntoConstraints = NO;
    [resetButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSView *panelContentView = propertiesPanel.contentView;
    [panelContentView addSubview:sheetScrollView];
    [panelContentView addSubview:resetButton];
    [panelContentView addSubview:closeButton];

    [NSLayoutConstraint activateConstraints:@[
        [sheetScrollView.topAnchor constraintEqualToAnchor:panelContentView.topAnchor constant:20],
        [sheetScrollView.leadingAnchor constraintEqualToAnchor:panelContentView.leadingAnchor constant:20],
        [sheetScrollView.trailingAnchor constraintEqualToAnchor:panelContentView.trailingAnchor constant:-20],
        [sheetScrollView.heightAnchor constraintEqualToConstant:230],

        [closeButton.topAnchor constraintEqualToAnchor:sheetScrollView.bottomAnchor constant:8],
        [closeButton.trailingAnchor constraintEqualToAnchor:sheetScrollView.trailingAnchor],
        [closeButton.bottomAnchor constraintEqualToAnchor:panelContentView.bottomAnchor constant:-20],

        [resetButton.trailingAnchor constraintEqualToAnchor:closeButton.leadingAnchor constant:-12],
        [resetButton.bottomAnchor constraintEqualToAnchor:closeButton.bottomAnchor],
    ]];

    self.nodeList = nodeList;
    self.segmentedControl = segmentedControl;
    self.customButtonsSegmentedControl = customButtonsSegmentedControl;
    self.propertiesPanel = propertiesPanel;
    self.propertiesPanelResetButton = resetButton;
    self.propertiesViewController = propertiesViewController;
    self.view = rootView;
}

- (void)viewDidLoad {
    [super viewDidLoad];

    self.dataSource.delegate = self;
    self.nodeList.dataSource = self.dataSource;

    if (self.scriptableNodeEditorDelegate) {
        [self.scriptableNodeEditorDelegate scriptableNodeEditorCustomButtonsInitializer:self initButtonsInSegmentedControl:self.customButtonsSegmentedControl];
        self.customButtonsSegmentedControl.hidden = NO;
    }

    if (scriptableItemFlags(self.dataSource.scriptable) & SCRIPTABLE_FLAG_IS_REORDABLE) {
        [self.nodeList registerForDraggedTypes: @[_dataSource.pasteboardItemIdentifier]];
    }

    [self updateButtons];
}

- (void)reloadData {
    [self.nodeList reloadData];
    [self updateButtons];
}

- (void)updateItemValues {
    for (NSInteger row = 0; row < self.nodeList.numberOfRows; row++) {
        NSView *view = [self.nodeList viewAtColumn:0 row:row makeIfNecessary:NO];
        scriptableItem_t *item = scriptableItemChildAtIndex(self.dataSource.scriptable, (unsigned int)row);
        if (item && [view isKindOfClass:ScriptableNodeCellView.class]) {
            [self updateEnabledStateOfView:(ScriptableNodeCellView *)view item:item];
        }
    }
    if (self.propertiesPanel.visible) {
        [self.propertiesViewController reload];
    }
}

- (NSMenu *)getCreateItemMenu {
    scriptableStringListItem_t *names = scriptableItemFactoryItemNames (self.dataSource.scriptable);
    if (!names) {
        return NULL;
    }

    NSMenu *menu = [NSMenu new];
    menu.delegate = self;
    menu.autoenablesItems = NO;

    NSInteger index = 0;
    scriptableStringListItem_t *n = names;
    while (n) {
        NSString *title = @(scriptableLocalizedFactoryItemName (self.dataSource.scriptable, n->str));
        NSMenuItem *item = [[NSMenuItem alloc] initWithTitle:title action:@selector(createNode:) keyEquivalent:@""];
        item.tag = index;
        [menu addItem:item];
        n = n->next;
        index++;
    }

    scriptableStringListFree(names);

    return menu;
}

- (NSInteger)insertionIndex {
    NSInteger cnt = [_dataSource numberOfRowsInTableView:_nodeList];
    NSInteger index = _nodeList.selectedRow;
    if (cnt == 0) {
        index = 0;
    }
    else if (index < 0) {
        index = cnt;
    }
    else {
        index++;
    }
    return index;
}

- (void)createNodeWithType:(const char *)type {
    scriptableItem_t *node = scriptableItemCreateItemOfType(self.dataSource.scriptable, type);
    NSInteger index = [self insertionIndex];

    NSIndexSet *is = [NSIndexSet indexSetWithIndex:index];

    [_nodeList beginUpdates];
    [_nodeList insertRowsAtIndexes:is withAnimation:NSTableViewAnimationSlideDown];
    [_dataSource insertItem:node atIndex:index];
    [_nodeList endUpdates];
    [_nodeList selectRowIndexes:is byExtendingSelection:NO];
    [_nodeList scrollRowToVisible:index];
}

- (void)createNode:(id)sender {
    NSMenuItem *item = sender;

    scriptableStringListItem_t *types = scriptableItemFactoryItemTypes (self.dataSource.scriptable);
    if (!types) {
        return;
    }

    NSInteger index = 0;

    scriptableStringListItem_t *t = types;
    while (t) {
        if (index == item.tag) {
            break;
        }
        t = t->next;
        index++;
    }

    if (t) {
        [self createNodeWithType:t->str];
    }

    scriptableStringListFree (types);
}

- (IBAction)addAction:(id)sender {
    scriptableStringListItem_t *names = scriptableItemFactoryItemNames (self.dataSource.scriptable);
    if (!names) {
        return;
    }

    if (!names->next) {
        // single action
        scriptableStringListItem_t *types = scriptableItemFactoryItemTypes (self.dataSource.scriptable);
        if (!types) {
            return;
        }

        [self createNodeWithType:types->str];

        scriptableStringListFree (names);
        scriptableStringListFree (types);

        return;
    }


    NSMenu *menu = [self getCreateItemMenu];
    if (menu) {
        [NSMenu popUpContextMenu:menu withEvent:NSApp.currentEvent forView:sender];
    }
}

- (IBAction)removeAction:(id)sender {
    NSInteger index = _nodeList.selectedRow;
    if (index < 0) {
        return;
    }

    [_nodeList beginUpdates];
    NSIndexSet *is = [NSIndexSet indexSetWithIndex:index];
    [_nodeList removeRowsAtIndexes:is withAnimation:NSTableViewAnimationSlideUp];
    // endUpdates asks for the views of the rows which scroll in from below: the item must be gone by then.
    // The data source also notifies the delegate.
    [_dataSource removeItemAtIndex:(int)index];
    [_nodeList endUpdates];

    if (index >= _nodeList.numberOfRows) {
        index--;
    }
    if (index >= 0) {
        [_nodeList selectRowIndexes:[NSIndexSet indexSetWithIndex:index] byExtendingSelection:NO];
    }
    [self updateButtons];
}

- (IBAction)configureAction:(id)sender {
    NSInteger index = _nodeList.selectedRow;
    if (index < 0) {
        return;
    }
    scriptableItem_t *item = scriptableItemChildAtIndex(_dataSource.scriptable, (unsigned int)index);

    if (scriptableItemFlags(item) & SCRIPTABLE_FLAG_IS_LIST) {
        // recurse!
        self.nodeEditorWindowController = [ScriptableNodeEditorWindowController new];
        self.nodeDataSource = [ScriptableTableDataSource dataSourceWithScriptable:item];
        self.nodeEditorWindowController.dataSource = self.nodeDataSource;
        self.nodeEditorWindowController.delegate = self.delegate;
        self.nodeEditorWindowController.window.title = @(scriptableItemLocalizedName(item)); // preset name
        NSWindow *window = self.view.window;
        [window beginSheet:self.nodeEditorWindowController.window completionHandler:^(NSModalResponse returnCode) {
        }];

    }
    else {
        self.propertiesViewController.labelFontSize = 10;
        self.propertiesViewController.contentFontSize = 11;
        self.propertiesViewController.unitSpacing = 4;
        self.propertiesViewController.autoAlignLabels = NO;

        self.propertiesDataSource = [[ScriptablePropertySheetDataSource alloc] initWithScriptable:item];
        self.propertiesDataSource.delegate = self;

        self.propertiesViewController.dataSource = self.propertiesDataSource;
        self.propertiesPanelResetButton.enabled = !(scriptableItemFlags(item) & SCRIPTABLE_FLAG_IS_READONLY);
        [self.view.window beginSheet:_propertiesPanel completionHandler:^(NSModalResponse returnCode) {
        }];
    }
}

- (void)duplicateAction:(id)sender {
    NSInteger selectedIndex = _nodeList.selectedRow;
    if (selectedIndex == -1) {
        return;
    }
    scriptableItem_t *item = scriptableItemChildAtIndex(self.dataSource.scriptable, (unsigned int)selectedIndex);

    NSInteger insertIndex = [self insertionIndex];
    NSIndexSet *is = [NSIndexSet indexSetWithIndex:insertIndex];
    [_nodeList beginUpdates];
    [_nodeList insertRowsAtIndexes:is withAnimation:NSTableViewAnimationSlideDown];
    [self.dataSource duplicateItem:item atIndex:insertIndex];
    [_nodeList endUpdates];
    [_nodeList selectRowIndexes:is byExtendingSelection:NO];
    [_nodeList scrollRowToVisible:insertIndex];
}

- (IBAction)configOkAction:(id)sender {
    [NSApp endSheet:_propertiesPanel returnCode:NSModalResponseOK];
}

- (IBAction)configResetAction:(id)sender {
    [self.propertiesViewController reset];
}

- (IBAction)segmentedControlAction:(id)sender {
    NSInteger selectedSegment = [sender selectedSegment];

    switch (selectedSegment) {
    case 0:
        [self addAction:sender];
        break;
    case 1:
        [self removeAction:sender];
        break;
    case 2:
        [self configureAction:sender];
        break;
    case 3:
        [self duplicateAction:sender];
        break;
    }
}

- (scriptableItem_t *)selectedItem {
    NSInteger selectedIndex = _nodeList.selectedRow;
    if (selectedIndex == -1) {
        return NULL;
    }
    return scriptableItemChildAtIndex(self.dataSource.scriptable, (unsigned int)selectedIndex);
}

- (BOOL)addEnabled {
    return !(scriptableItemFlags(self.dataSource.scriptable) & SCRIPTABLE_FLAG_IS_READONLY);
}

- (BOOL)removeEnabled {
    scriptableItem_t *item = [self selectedItem];
    if (!item) {
        return NO;
    }
    return !(scriptableItemFlags(item) & SCRIPTABLE_FLAG_IS_READONLY);
}

- (BOOL)configureEnabled {
    scriptableItem_t *selectedItem = [self selectedItem];
    if (selectedItem == NULL) {
        return NO;
    }

    if (!(scriptableItemFlags(selectedItem) & SCRIPTABLE_FLAG_IS_LIST)
        && scriptableItemConfigDialog(selectedItem) == NULL) {
        return NO;
    }

    return YES;
}

- (BOOL)duplicateEnabled {
    return [self selectedItem] != NULL;
}

- (void)updateButtons {
    [self.segmentedControl setEnabled:self.addEnabled forSegment:0];
    [self.segmentedControl setEnabled:self.removeEnabled forSegment:1];
    [self.segmentedControl setEnabled:self.configureEnabled forSegment:2];
    [self.segmentedControl setEnabled:self.duplicateEnabled forSegment:3];
}

#pragma mark - ScriptableItemDelegate

- (void)scriptableItemDidChange:(scriptableItem_t *)scriptable change:(ScriptableItemChange)change {
    [self.delegate scriptableItemDidChange:scriptable change:change];
}

#pragma mark - Switching items on and off

- (void)updateEnabledStateOfView:(ScriptableNodeCellView *)view item:(scriptableItem_t *)item {
    BOOL enabled = scriptableItemIsEnabled(item) != 0;
    uint64_t flags = scriptableItemFlags(item) | scriptableItemFlags(self.dataSource.scriptable);
    view.enabledButton.state = enabled ? NSControlStateValueOn : NSControlStateValueOff;
    view.enabledButton.enabled = !(flags & SCRIPTABLE_FLAG_IS_READONLY);
    view.textField.textColor = enabled ? NSColor.controlTextColor : NSColor.secondaryLabelColor;
}

- (IBAction)enabledAction:(NSButton *)sender {
    NSInteger row = [self.nodeList rowForView:sender];
    if (row == -1) {
        return;
    }
    scriptableItem_t *item = scriptableItemChildAtIndex(self.dataSource.scriptable, (unsigned int)row);
    if (!item) {
        return;
    }
    scriptableItemSetEnabled(item, sender.state == NSControlStateValueOn);
    [self updateItemValues];
    [self.delegate scriptableItemDidChange:item change:ScriptableItemChangeUpdate];
}

#pragma mark - NSTableViewDelegate


- (nullable NSView *)tableView:(NSTableView *)tableView viewForTableColumn:(nullable NSTableColumn *)tableColumn row:(NSInteger)row {
    BOOL canDisableItems = (scriptableItemFlags(self.dataSource.scriptable) & SCRIPTABLE_FLAG_CAN_DISABLE_ITEMS) != 0;
    NSTableCellView *view = [tableView makeViewWithIdentifier:tableColumn.identifier owner:self];
    if (view == nil) {
        NSRect frame = NSMakeRect (0, 0, 313, 17);
        ScriptableNodeCellView *nodeView = canDisableItems ? [[ScriptableNodeCellView alloc] initWithFrame:frame] : nil;
        view = nodeView ?: [[NSTableCellView alloc] initWithFrame:frame];
        view.identifier = tableColumn.identifier;
        NSTextField *textField = [[NSTextField alloc] initWithFrame:NSMakeRect (0, 1, 313, 16)];
        textField.translatesAutoresizingMaskIntoConstraints = NO;
        textField.bordered = NO;
        textField.drawsBackground = NO;
        textField.lineBreakMode = NSLineBreakByTruncatingTail;
        textField.cell.sendsActionOnEndEditing = YES;
        textField.target = self;
        textField.action = @selector(textEdited:);
        textField.delegate = self;
        [view addSubview:textField];
        view.textField = textField;
        [NSLayoutConstraint activateConstraints:@[
            [textField.trailingAnchor constraintEqualToAnchor:view.trailingAnchor],
            [textField.topAnchor constraintEqualToAnchor:view.topAnchor],
        ]];

        if (nodeView) {
            NSButton *enabledButton = [NSButton checkboxWithTitle:@"" target:self action:@selector(enabledAction:)];
            enabledButton.translatesAutoresizingMaskIntoConstraints = NO;
            enabledButton.controlSize = NSControlSizeSmall;
            enabledButton.toolTip = _(@"Enable");
            [enabledButton setContentHuggingPriority:NSLayoutPriorityRequired forOrientation:NSLayoutConstraintOrientationHorizontal];
            [view addSubview:enabledButton];
            nodeView.enabledButton = enabledButton;
            [NSLayoutConstraint activateConstraints:@[
                [enabledButton.leadingAnchor constraintEqualToAnchor:view.leadingAnchor constant:2],
                [enabledButton.centerYAnchor constraintEqualToAnchor:textField.centerYAnchor],
                [textField.leadingAnchor constraintEqualToAnchor:enabledButton.trailingAnchor constant:4],
            ]];
        }
        else {
            [textField.leadingAnchor constraintEqualToAnchor:view.leadingAnchor].active = YES;
        }
    }

    scriptableItem_t *item = scriptableItemChildAtIndex(self.dataSource.scriptable, (unsigned int)row);
    char *name = scriptableItemLocalizedFormattedName(item);

    view.textField.enabled = !(scriptableItemFlags(item) & SCRIPTABLE_FLAG_IS_READONLY);
    if (scriptableItemFlags(self.dataSource.scriptable) & SCRIPTABLE_FLAG_CAN_RENAME) {
        view.textField.selectable = NO;
        view.textField.editable = YES;
    }
    else {
        view.textField.editable = NO;
        view.textField.selectable = YES;
    }

    view.textField.stringValue = @(name);

    free (name);

    if ([view isKindOfClass:ScriptableNodeCellView.class]) {
        [self updateEnabledStateOfView:(ScriptableNodeCellView *)view item:item];
    }

    return view;
}

- (void)tableViewSelectionDidChange:(NSNotification *)notification {
    [self updateButtons];
}


#pragma mark Save edited text

/// The list must not show a name which isn't saved. The name is put back before the alert: the alert takes the focus from
/// the field, which can end the editing once more, and then nothing is changed any more.
- (void)restoreNameOfItem:(scriptableItem_t *)item inTextField:(NSTextField *)textField {
    char *name = scriptableItemLocalizedFormattedName (item);
    textField.stringValue = @(name);
    free (name);
}

- (IBAction)textEdited:(NSTextField *)textField {
    NSInteger row = [self.nodeList rowForView:textField];
    if (row != -1) {
        const char *value = textField.stringValue.UTF8String;
        scriptableItem_t *item = scriptableItemChildAtIndex(self.dataSource.scriptable, (unsigned int)row);
        const char *name = scriptableItemPropertyValueForKey(item, "name");
        if (!strcmp (name, value) || !strcmp (scriptableItemLocalizedName(item), value)) {
            return; // name unchanged
        }

        if (!(scriptableItemFlags(scriptableItemParent(item)) & SCRIPTABLE_FLAG_ALLOW_NON_UNIQUE_KEYS)
            && scriptableItemHasSiblingWithName (item, value)) {
            [self restoreNameOfItem:item inTextField:textField];
            [self.errorViewer scriptableErrorViewer:self duplicateNameErrorForItem:item];
            [textField becomeFirstResponder];
        }
        else if (!scriptableItemIsSubItemNameAllowed (scriptableItemParent(item), value)) {
            [self restoreNameOfItem:item inTextField:textField];
            [self.errorViewer scriptableErrorViewer:self invalidNameErrorForItem:item];
            [textField becomeFirstResponder];
        }
        else {
            scriptableItemSetPropertyValueForKey(item, value, "name");
            [self.delegate scriptableItemDidChange:self.dataSource.scriptable change:ScriptableItemChangeUpdate];
        }
    }
}

- (BOOL)canReset {
    return scriptableItemFlags(self.dataSource.scriptable) & SCRIPTABLE_FLAG_CAN_RESET;
}

- (void)reset {
    scriptableItemReset(self.dataSource.scriptable);
    [self reloadData];
    [self.delegate scriptableItemDidChange:self.dataSource.scriptable  change:ScriptableItemChangeUpdate];
}

@end
