//
//  MainWindowSidebarViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 7/8/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "Localization.h"
#import "MainWindowSidebarViewController.h"
#import "MediaLibraryOutlineView.h"

@interface MainWindowSidebarViewController ()

@property (weak) NSOutlineView *outlineView;
@property (weak) NSSearchField *searchField;
@property (weak) NSButton *collapseButton;
@property (weak, readwrite) NSView *tfQueryContainer;

@end

@implementation MainWindowSidebarViewController

- (void)loadView {
    NSView *rootView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 285, 350)];

    NSView *tfQueryContainer = [[NSView alloc] initWithFrame:NSMakeRect (20, 258, 154, 20)];
    tfQueryContainer.translatesAutoresizingMaskIntoConstraints = NO;

    NSButton *configureButton = [NSButton buttonWithTitle:_(@"Configure") target:nil action:NSSelectorFromString(@"openMedialibPrefs:")];
    configureButton.translatesAutoresizingMaskIntoConstraints = NO;
    configureButton.toolTip = _(@"Configure");
    [configureButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];
    [configureButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSSearchField *searchField = [[NSSearchField alloc] initWithFrame:NSMakeRect (20, 224, 245, 24)];
    searchField.translatesAutoresizingMaskIntoConstraints = NO;
    searchField.wantsLayer = YES;
    searchField.focusRingType = NSFocusRingTypeNone;
    searchField.automaticTextCompletionEnabled = NO;
    searchField.usesSingleLineMode = YES;
    searchField.bezelStyle = NSTextFieldRoundedBezel;
    searchField.sendsSearchStringImmediately = YES;
    [searchField setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    // Looks pressed while on: a search shows only the top groups of the results
    NSButton *collapseButton = [NSButton buttonWithImage:[NSImage imageNamed:@"btnCollapseTemplate"] target:nil action:nil];
    collapseButton.translatesAutoresizingMaskIntoConstraints = NO;
    [collapseButton setButtonType:NSButtonTypePushOnPushOff];
    collapseButton.bezelStyle = NSBezelStyleRegularSquare; // can be as high as the search field
    collapseButton.toolTip = _(@"Show only top groups in search results");
    collapseButton.cell.accessibilityLabel = _(@"Show only top groups in search results");

    NSScrollView *scrollView = [[NSScrollView alloc] initWithFrame:NSMakeRect (0, 0, 285, 216)];
    scrollView.translatesAutoresizingMaskIntoConstraints = NO;
    scrollView.wantsLayer = YES;
    scrollView.borderType = NSNoBorder;
    scrollView.hasVerticalScroller = YES;
    scrollView.hasHorizontalScroller = YES;
    scrollView.autohidesScrollers = YES;
    scrollView.drawsBackground = NO;

    MediaLibraryOutlineView *outlineView = [[MediaLibraryOutlineView alloc] initWithFrame:NSMakeRect (0, 0, 285, 216)];
    outlineView.wantsLayer = YES;
    outlineView.headerView = nil;
    outlineView.selectionHighlightStyle = NSTableViewSelectionHighlightStyleSourceList;
    outlineView.allowsMultipleSelection = YES;
    outlineView.allowsColumnReordering = NO;
    outlineView.allowsColumnResizing = NO;
    outlineView.rowHeight = 28;
    outlineView.rowSizeStyle = NSTableViewRowSizeStyleDefault;
    outlineView.floatsGroupRows = NO;
    outlineView.indentationPerLevel = 13;
    outlineView.intercellSpacing = NSMakeSize (3, 0);

    NSTableColumn *col = [[NSTableColumn alloc] initWithIdentifier:@"column"];
    col.editable = NO;
    col.width = 253;
    col.minWidth = 40;
    col.maxWidth = 1000;
    col.resizingMask = NSTableColumnAutoresizingMask;
    [outlineView addTableColumn:col];
    outlineView.outlineTableColumn = col;

    scrollView.documentView = outlineView;

    [rootView addSubview:tfQueryContainer];
    [rootView addSubview:configureButton];
    [rootView addSubview:searchField];
    [rootView addSubview:collapseButton];
    [rootView addSubview:scrollView];

    NSLayoutGuide *safeArea = rootView.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [tfQueryContainer.topAnchor constraintEqualToAnchor:safeArea.topAnchor constant:18],
        [tfQueryContainer.leadingAnchor constraintEqualToAnchor:safeArea.leadingAnchor constant:20],
        [tfQueryContainer.heightAnchor constraintEqualToAnchor:configureButton.heightAnchor],

        [configureButton.leadingAnchor constraintEqualToAnchor:tfQueryContainer.trailingAnchor constant:8],
        [configureButton.trailingAnchor constraintEqualToAnchor:safeArea.trailingAnchor constant:-20],
        [configureButton.centerYAnchor constraintEqualToAnchor:tfQueryContainer.centerYAnchor],

        [searchField.topAnchor constraintEqualToAnchor:configureButton.bottomAnchor constant:8],
        [searchField.leadingAnchor constraintEqualToAnchor:tfQueryContainer.leadingAnchor],

        [collapseButton.leadingAnchor constraintEqualToAnchor:searchField.trailingAnchor constant:8],
        [collapseButton.trailingAnchor constraintEqualToAnchor:configureButton.trailingAnchor],
        [collapseButton.centerYAnchor constraintEqualToAnchor:searchField.centerYAnchor],
        [collapseButton.heightAnchor constraintEqualToAnchor:searchField.heightAnchor],
        [collapseButton.widthAnchor constraintEqualToConstant:30],

        [scrollView.topAnchor constraintEqualToAnchor:searchField.bottomAnchor constant:8],
        [scrollView.leadingAnchor constraintEqualToAnchor:safeArea.leadingAnchor],
        [scrollView.trailingAnchor constraintEqualToAnchor:safeArea.trailingAnchor],
        [scrollView.bottomAnchor constraintEqualToAnchor:safeArea.bottomAnchor],
        [scrollView.heightAnchor constraintGreaterThanOrEqualToConstant:100],
        [scrollView.widthAnchor constraintGreaterThanOrEqualToConstant:285],
    ]];

    self.tfQueryContainer = tfQueryContainer;
    self.searchField = searchField;
    self.collapseButton = collapseButton;
    self.outlineView = outlineView;
    self.view = rootView;
}

- (void)close {
    self.mediaLibraryOutlineViewController = nil;
    self.outlineView = nil;
}

- (void)viewDidLoad {
    [super viewDidLoad];

    self.mediaLibraryOutlineViewController = [[MediaLibraryOutlineViewController alloc] initWithOutlineView:self.outlineView searchField:self.searchField];
    self.mediaLibraryOutlineViewController.collapseSearchResultsButton = self.collapseButton;
}

- (void)viewDidLayout {
    [super viewDidLayout];

    if (@available(macOS 11.0, *)) {
        NSWindow *window = self.view.window;
        if (window == nil) {
            return;
        }

        // The sidebar toggle button in the toolbar can extend below the system-provided top safe area inset.
        // Make sure the sidebar contents start below the titlebar and toolbar.
        // The top row is already pinned 20pt below the safe area in the XIB, so don't count that margin twice.
        static const CGFloat xibTopMargin = 20;
        CGFloat toolbarHeight = NSHeight (window.frame) - NSHeight (window.contentLayoutRect);
        NSEdgeInsets insets = self.view.additionalSafeAreaInsets;
        CGFloat systemTopInset = self.view.safeAreaInsets.top - insets.top;
        CGFloat additionalTopInset = MAX (0, toolbarHeight - systemTopInset - xibTopMargin);

        if (insets.top != additionalTopInset) {
            insets.top = additionalTopInset;
            self.view.additionalSafeAreaInsets = insets;
        }
    }
}


@end
