//
//  MediaLibraryPreferencesViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 8/24/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import <Foundation/Foundation.h>
#import "AppDelegate.h"
#import "Localization.h"
#import "MediaLibraryPreferencesViewController.h"
#import "PreferencesFormView.h"
#import "PreferencesPageView.h"
#include <deadbeef/deadbeef.h>
#include "medialib.h"

static NSString * const kMedialibBrowseInitialFolder = @"MedialibBrowseInitialFolder";

extern DB_functions_t *deadbeef;

@interface MediaLibraryPreferencesViewController () <NSTableViewDelegate,NSTableViewDataSource>

@property (weak) IBOutlet NSTableView *tableView;
@property (weak) IBOutlet NSButton *enabledButton;
// 0: none, 1: folders, 2: tracks, 3: folders and tracks
@property (weak) IBOutlet NSPopUpButton *showCoversPopupButton;

@property (nonatomic) DB_mediasource_t *medialibPlugin;
@property (nonatomic) ddb_medialib_plugin_api_t *medialib;
@property (nonatomic) ddb_mediasource_source_t *medialibSource;

@property (nonatomic) int listenerId;

@end

@implementation MediaLibraryPreferencesViewController

- (void)loadView {
    PreferencesFormView *form = [PreferencesFormView new];

    self.enabledButton = [form addCheckboxWithTitle:_(@"Enable media library") target:self action:@selector(enabledAction:)];
    self.showCoversPopupButton = [form addPopUpButtonWithLabel:_(@"Show album art in media library")
                                                        titles:@[_(@"None"), _(@"Folders"), _(@"Tracks"), _(@"Folders and tracks")]
                                                        target:self
                                                        action:@selector(showCoversAction:)];

    [form addSeparator];

    NSView *foldersView = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 480, 258)];

    NSTextField *foldersLabel = [NSTextField labelWithString:_(@"Add / remove music folders")];
    foldersLabel.translatesAutoresizingMaskIntoConstraints = NO;

    NSScrollView *scrollView = [[NSScrollView alloc] initWithFrame:NSZeroRect];
    scrollView.translatesAutoresizingMaskIntoConstraints = NO;
    scrollView.borderType = NSBezelBorder;
    scrollView.hasVerticalScroller = YES;
    scrollView.hasHorizontalScroller = YES;
    scrollView.autohidesScrollers = YES;

    NSTableView *tableView = [[NSTableView alloc] initWithFrame:NSZeroRect];
    tableView.headerView = nil;
    // The table's margins and the 450 points of the column are a little more than the pane shows, which made a
    // horizontal scroll bar appear: the column takes what there is
    tableView.columnAutoresizingStyle = NSTableViewLastColumnOnlyAutoresizingStyle;
    tableView.allowsMultipleSelection = NO;
    tableView.allowsTypeSelect = NO;
    tableView.rowHeight = 17;
    tableView.rowSizeStyle = NSTableViewRowSizeStyleCustom;
    tableView.intercellSpacing = NSMakeSize(3, 2);
    tableView.dataSource = self;
    tableView.delegate = self;

    NSTableColumn *folderCol = [[NSTableColumn alloc] initWithIdentifier:@"Folder"];
    folderCol.editable = NO;
    folderCol.width = 450;
    folderCol.minWidth = 40;
    folderCol.maxWidth = 1000;
    folderCol.resizingMask = NSTableColumnAutoresizingMask;
    [tableView addTableColumn:folderCol];

    scrollView.documentView = tableView;
    self.tableView = tableView;

    NSButton *barBg = [[NSButton alloc] initWithFrame:NSZeroRect];
    barBg.translatesAutoresizingMaskIntoConstraints = NO;
    barBg.title = @"";
    barBg.bezelStyle = NSBezelStyleSmallSquare;
    barBg.bordered = YES;
    barBg.enabled = NO;

    NSSegmentedControl *addRemove = [NSSegmentedControl segmentedControlWithImages:@[
        [NSImage imageNamed:NSImageNameAddTemplate],
        [NSImage imageNamed:NSImageNameRemoveTemplate],
    ] trackingMode:NSSegmentSwitchTrackingMomentary target:self action:@selector(addRemoveAction:)];
    addRemove.translatesAutoresizingMaskIntoConstraints = NO;
    addRemove.segmentStyle = NSSegmentStyleSmallSquare;
    [addRemove setWidth:30 forSegment:0];
    [addRemove setWidth:30 forSegment:1];
    [addRemove setToolTip:_(@"Add") forSegment:0];
    [addRemove setToolTip:_(@"Remove") forSegment:1];

    [foldersView addSubview:foldersLabel];
    [foldersView addSubview:scrollView];
    [foldersView addSubview:barBg];
    [foldersView addSubview:addRemove];

    [NSLayoutConstraint activateConstraints:@[
        [foldersLabel.topAnchor constraintEqualToAnchor:foldersView.topAnchor],
        [foldersLabel.leadingAnchor constraintEqualToAnchor:foldersView.leadingAnchor],
        [foldersLabel.trailingAnchor constraintEqualToAnchor:foldersView.trailingAnchor],

        [scrollView.topAnchor constraintEqualToAnchor:foldersLabel.bottomAnchor constant:8],
        [scrollView.leadingAnchor constraintEqualToAnchor:foldersLabel.leadingAnchor],
        [scrollView.trailingAnchor constraintEqualToAnchor:foldersLabel.trailingAnchor],

        [barBg.topAnchor constraintEqualToAnchor:scrollView.bottomAnchor constant:-1],
        [barBg.leadingAnchor constraintEqualToAnchor:scrollView.leadingAnchor],
        [barBg.trailingAnchor constraintEqualToAnchor:scrollView.trailingAnchor],
        [barBg.heightAnchor constraintEqualToConstant:24],
        [barBg.bottomAnchor constraintEqualToAnchor:foldersView.bottomAnchor],

        [addRemove.leadingAnchor constraintEqualToAnchor:barBg.leadingAnchor],
        [addRemove.topAnchor constraintEqualToAnchor:barBg.topAnchor],
        [addRemove.bottomAnchor constraintEqualToAnchor:barBg.bottomAnchor],
    ]];

    self.view = [[PreferencesPageView alloc] initWithForm:form viewBelow:foldersView];
    self.view.identifier = @"MediaLibrary";
}

- (void)dealloc
{
    [self disconnect];
}

- (void)disconnect {
    // NOTE: called both when the application terminates and in dealloc, so it must be safe to call more than once.
    if (_medialibPlugin == NULL) {
        return;
    }
    _medialibPlugin->remove_listener (_medialibSource, _listenerId);
    _listenerId = 0;
    _medialibSource = NULL;
    _medialib = NULL;
    _medialibPlugin = NULL;
}

static void
_listener (ddb_mediasource_event_type_t _event, void *user_data) {
    MediaLibraryPreferencesViewController *self = (__bridge MediaLibraryPreferencesViewController *)(user_data);

    if (_event < DDB_MEDIASOURCE_EVENT_MAX) {
        switch (_event) {
        case DDB_MEDIASOURCE_EVENT_ENABLED_DID_CHANGE:
            {
                dispatch_async(dispatch_get_main_queue(), ^{
                    if (self.medialibPlugin == NULL) {
                        return; // disconnected in the meantime
                    }
                    self.enabledButton.state = self.medialibPlugin->is_source_enabled(self.medialibSource) ? NSControlStateValueOn : NSControlStateValueOff;
                });
            }
            break;
        default:
            break;
        }
        return;
    }

    ddb_medialib_mediasource_event_type_t event = (ddb_medialib_mediasource_event_type_t)_event;

    switch (event) {
    case DDB_MEDIALIB_MEDIASOURCE_EVENT_FOLDERS_DID_CHANGE:
        dispatch_async(dispatch_get_main_queue(), ^{
            [self.tableView reloadData];
        });
        break;
    }
}

- (void)viewDidLoad {
    [super viewDidLoad];

    NSInteger showCovers = deadbeef->conf_get_int ("cocoaui.show_medialib_covers", 1);
    if (showCovers < 0 || showCovers > 3) {
        showCovers = 1;
    }
    [self.showCoversPopupButton selectItemAtIndex:showCovers];

    self.medialibPlugin = (DB_mediasource_t *)deadbeef->plug_get_for_id ("medialib");
    if (self.medialibPlugin == nil) {
        return;
    }
    self.medialib = (ddb_medialib_plugin_api_t *)self.medialibPlugin->get_extended_api();

    AppDelegate *appDelegate = NSApplication.sharedApplication.delegate;
    self.medialibSource = appDelegate.mediaLibraryManager.source;

    _listenerId = self.medialibPlugin->add_listener(self.medialibSource, _listener, (__bridge void *)(self));

    self.enabledButton.state = self.medialibPlugin->is_source_enabled(self.medialibSource) ? NSControlStateValueOn : NSControlStateValueOff;
    [self.tableView reloadData];
}

- (BOOL)isAvailable {
    return self.medialibPlugin != nil;
}

- (IBAction)enabledAction:(NSButton *)sender {
    if (self.medialibPlugin == nil) {
        return;
    }
    BOOL enabled = (sender.state == NSControlStateValueOn);
    if (enabled != (BOOL)self.medialibPlugin->is_source_enabled(self.medialibSource)) {
        self.medialibPlugin->set_source_enabled(self.medialibSource, enabled);
        self.medialibPlugin->refresh (self.medialibSource);
    }
}

- (IBAction)showCoversAction:(NSPopUpButton *)sender {
    deadbeef->conf_set_int ("cocoaui.show_medialib_covers", (int)sender.indexOfSelectedItem);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)addRemoveAction:(NSSegmentedControl *)sender {
    NSInteger selectedSegment = sender.selectedSegment;

    switch (selectedSegment) {
    case 0:
        [self addAction:sender];
        break;
    case 1:
        [self removeAction:sender];
        break;
    }
}

- (void)addAction:(id)sender {
    NSOpenPanel *panel = [NSOpenPanel openPanel];
    panel.canChooseDirectories = YES;
    panel.canChooseFiles = NO;
    panel.allowsMultipleSelection = YES;
    panel.canCreateDirectories = YES;
    panel.message = _(@"Select Music Folders to Add");
    NSString *initialPath = [NSUserDefaults.standardUserDefaults stringForKey:kMedialibBrowseInitialFolder];
    if (initialPath) {
        panel.directoryURL = [NSURL URLWithString:initialPath];
    }

    // Display the panel attached to the document's window.
    [panel beginSheetModalForWindow:self.view.window completionHandler:^(NSInteger result){
        [NSUserDefaults.standardUserDefaults setObject:panel.directoryURL.absoluteString forKey:kMedialibBrowseInitialFolder];
        if (result == NSModalResponseOK) {
            [self.tableView beginUpdates];
            for (NSURL *url in panel.URLs) {
                self.medialib->append_folder (self.medialibSource, url.path.UTF8String);
                self.medialibPlugin->refresh (self.medialibSource);
            }
            [self.tableView endUpdates];
        }
    }];

}

- (void)removeAction:(id)sender {
    NSInteger index = self.tableView.selectedRowIndexes.firstIndex;
    self.medialib->remove_folder_at_index(self.medialibSource, (int)index);
    self.medialibPlugin->refresh (self.medialibSource);
}

#pragma mark NSTableViewDataSource

- (NSInteger)numberOfRowsInTableView:(NSTableView *)tableView {
    // This may get called even if medialib is unavaliable, because the viewcontroller is instantiated anyway.
    // For example, when changing macOS color settings.
    if (self.medialibPlugin == NULL) {
        return 0;
    }
    return self.medialib->folder_count(self.medialibSource);
}

#pragma mark - NSTableViewDelegate

- (nullable NSView *)tableView:(NSTableView *)tableView viewForTableColumn:(nullable NSTableColumn *)tableColumn row:(NSInteger)row {
    NSTableCellView *view = [tableView makeViewWithIdentifier:tableColumn.identifier owner:self];
    if (view == nil) {
        view = [[NSTableCellView alloc] initWithFrame:NSMakeRect(0, 0, tableColumn.width, 17)];
        view.identifier = tableColumn.identifier;
        NSTextField *tf = [NSTextField labelWithString:@""];
        tf.frame = view.bounds;
        tf.autoresizingMask = NSViewWidthSizable | NSViewMinYMargin;
        tf.lineBreakMode = NSLineBreakByTruncatingMiddle;
        tf.selectable = YES;
        tf.usesSingleLineMode = YES;
        tf.allowsExpansionToolTips = YES;
        view.textField = tf;
        [view addSubview:tf];
    }
    char folder[PATH_MAX];
    self.medialib->folder_at_index(self.medialibSource, (int)row, folder, sizeof (folder));
    view.textField.stringValue = @(folder);
    return view;
}

@end
