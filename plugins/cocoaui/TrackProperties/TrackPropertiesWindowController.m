/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2015 Oleksiy Yakovenko and other contributors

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

#import "AddNewFieldWindowController.h"
#import "DdbShared.h"
#import "EditSingleValueWindowController.h"
#import "EditMultipleValuesWindowController.h"
#import "Localization.h"
#import "MediaLibraryItem.h"
#import "TrackPropertiesListViewController.h"
#import "TrackPropertiesMultipleFieldsTableData.h"
#import "TrackPropertiesNullFormatter.h"
#import "TrackPropertiesSingleLineFormatter.h"
#import "TrackPropertiesWindowController.h"
#include <deadbeef/deadbeef.h>
#include "../../../plugins/artwork/artwork.h"
#include "utf8.h"
#include "trkproperties_shared.h"

extern DB_functions_t *deadbeef;

@interface TrackPropertiesWindowController () <TrackPropertiesListViewControllerDelegate>

@property (nonatomic) BOOL progress_aborted;
@property (nonatomic) BOOL close_after_writing;
@property (nonatomic) BOOL isWriting;

@property (nonatomic) TrackPropertiesListViewController *metadataListViewController;
@property (nonatomic) TrackPropertiesListViewController *propertiesListViewController;

@property (weak) IBOutlet NSView *metadataTableContainerView;
@property (weak) IBOutlet NSView *propertiesTableContainerView;

// artwork tab (created in code)
@property (nonatomic) NSScrollView *artworkScrollView;
@property (nonatomic) NSTableView *artworkTableView;
@property (nonatomic) NSTextField *artworkMessageLabel;
@property (nonatomic) NSProgressIndicator *artworkProgressIndicator;
// Rows of the artwork table: dictionaries with @"name" and @"image" keys
@property (nonatomic) NSArray<NSDictionary *> *artworkItems;
@property (nonatomic) NSUInteger artworkGeneration;
// Identifies the artwork queries of this window, so that they can be cancelled in bulk
@property (nonatomic) int64_t artworkSourceId;

@property (nonatomic) ddb_playlist_t *playlist;
@property (nonatomic) ddb_action_context_t context;
@property (nonatomic) NSArray<MediaLibraryItem *> *mediaLibraryItems;

// trkproperties window
@property (unsafe_unretained) IBOutlet NSTextField *filename;
@property (weak) IBOutlet NSButton *applyButton;
- (IBAction)applyTrackPropertiesAction:(id)sender;
- (IBAction)configureTagWritingAction:(id)sender;
- (IBAction)reloadTrackPropertiesAction:(id)sender;
- (IBAction)cancelTrackPropertiesAction:(id)sender;
- (IBAction)okTrackPropertiesAction:(id)sender;

// metadata writing progress dialog
@property (strong) IBOutlet NSPanel *progressPanel;
@property (unsafe_unretained) IBOutlet NSTextField *currentTrackPath;
- (IBAction)cancelWritingAction:(id)sender;

// tag writer settings
@property (strong) IBOutlet NSPanel *tagWriterSettingsPanel;
- (IBAction)tagWriterSettingsCloseAction:(id)sender;

@property (unsafe_unretained) IBOutlet NSButton *mp3WriteID3v2;
@property (unsafe_unretained) IBOutlet NSButton *mp3WriteID3v1;
@property (unsafe_unretained) IBOutlet NSButton *mp3WriteAPEv2;
@property (unsafe_unretained) IBOutlet NSButton *mp3StripID3v2;
@property (unsafe_unretained) IBOutlet NSButton *mp3StripID3v1;
@property (unsafe_unretained) IBOutlet NSButton *mp3StripAPEv2;
@property (unsafe_unretained) IBOutlet NSPopUpButton *mp3ID3v2Version;
@property (unsafe_unretained) IBOutlet NSTextField *mp3ID3v1Charset;

- (IBAction)mp3WriteID3v2Action:(id)sender;
- (IBAction)mp3WriteID3v1Action:(id)sender;
- (IBAction)mp3WriteAPEv2Action:(id)sender;
- (IBAction)mp3StripID3v2Action:(id)sender;
- (IBAction)mp3StripID3v1Action:(id)sender;
- (IBAction)mp3StripAPEv2Action:(id)sender;
- (IBAction)mp3ID3v2VersionChangeAction:(id)sender;
- (IBAction)mp3ID3v1CharsetChangeAction:(id)sender;


@property (unsafe_unretained) IBOutlet NSButton *apeWriteID3v2;
@property (unsafe_unretained) IBOutlet NSButton *apeWriteAPEv2;
@property (unsafe_unretained) IBOutlet NSButton *apeStripID3v2;
@property (unsafe_unretained) IBOutlet NSButton *apeStripAPEv2;

- (IBAction)apeWriteID3v2Action:(id)sender;
- (IBAction)apeWriteAPEv2Action:(id)sender;
- (IBAction)apeStripID3v2Action:(id)sender;
- (IBAction)apeStripAPEv2Action:(id)sender;

@property (unsafe_unretained) IBOutlet NSButton *wvWriteAPEv2;
@property (unsafe_unretained) IBOutlet NSButton *wvWriteID3v1;
@property (unsafe_unretained) IBOutlet NSButton *wvStripAPEv2;
@property (unsafe_unretained) IBOutlet NSButton *wvStripID3v1;

- (IBAction)wvWriteAPEv2Action:(id)sender;
- (IBAction)wvWriteID3v1Action:(id)sender;
- (IBAction)wvStripAPEv2Action:(id)sender;
- (IBAction)wvStripID3v1Action:(id)sender;

@end

@implementation TrackPropertiesWindowController

- (void)setPlaylist:(ddb_playlist_t *)plt context:(ddb_action_context_t)context{
    if (self.isWriting) {
        return; // the tracks are in use, and the window shows the progress
    }
    if (_playlist) {
        deadbeef->plt_unref (_playlist);
    }
    _playlist = plt;
    if (_playlist) {
        deadbeef->plt_ref (_playlist);
    }
    _context = context;

    [self reloadContent];
}

- (void)setMediaLibraryItems:(NSArray<MediaLibraryItem *> *)mediaLibraryItems {
    if (self.isWriting) {
        return; // see setPlaylist:context:
    }
    _mediaLibraryItems = mediaLibraryItems;
    [self reloadContent];
}


- (NSNibName)windowNibName {
    return @"";
}

- (void)loadWindow {
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
    NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect (167, 107, 480, 339)
                                                   styleMask:styleMask
                                                     backing:NSBackingStoreBuffered
                                                       defer:NO];
    window.title = _(@"Track Properties");
    window.allowsToolTipsWhenApplicationIsInactive = NO;
    window.autorecalculatesKeyViewLoop = NO;
    window.hidesOnDeactivate = YES;
    window.releasedWhenClosed = NO;
    window.frameAutosaveName = @"trkproperties";
    DdbOpenWindowCentered (window);
    window.titlebarAppearsTransparent = YES;

    NSView *contentView = window.contentView;

    NSTextField *filename = [NSTextField textFieldWithString:@""];
    filename.translatesAutoresizingMaskIntoConstraints = NO;
    filename.editable = NO;
    filename.selectable = YES;
    filename.bezelStyle = NSTextFieldRoundedBezel;
    filename.usesSingleLineMode = YES;
    filename.lineBreakMode = NSLineBreakByClipping;
    filename.cell.scrollable = YES;
    [filename setContentCompressionResistancePriority:250 forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTabView *tabView = [[NSTabView alloc] initWithFrame:NSMakeRect (7, 36, 466, 277)];
    tabView.translatesAutoresizingMaskIntoConstraints = NO;
    tabView.drawsBackground = NO;

    NSTabViewItem *metadataTab = [[NSTabViewItem alloc] initWithIdentifier:@"1"];
    metadataTab.label = _(@"Metadata");
    NSView *metadataTableContainerView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 446, 231)];
    metadataTableContainerView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    metadataTab.view = metadataTableContainerView;
    [tabView addTabViewItem:metadataTab];

    NSTabViewItem *propertiesTab = [[NSTabViewItem alloc] initWithIdentifier:@"2"];
    propertiesTab.label = _(@"Properties");
    NSView *propertiesTableContainerView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 446, 231)];
    propertiesTableContainerView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    propertiesTab.view = propertiesTableContainerView;
    [tabView addTabViewItem:propertiesTab];

    NSButton *configureButton = [NSButton buttonWithTitle:_(@"Configure") target:self action:@selector(configureTagWritingAction:)];
    configureButton.translatesAutoresizingMaskIntoConstraints = NO;

    NSButton *reloadButton = [NSButton buttonWithTitle:_(@"Reload") target:self action:@selector(reloadTrackPropertiesAction:)];
    reloadButton.translatesAutoresizingMaskIntoConstraints = NO;

    NSButton *applyButton = [NSButton buttonWithTitle:_(@"Apply") target:self action:@selector(applyTrackPropertiesAction:)];
    applyButton.translatesAutoresizingMaskIntoConstraints = NO;

    NSButton *cancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(cancelTrackPropertiesAction:)];
    cancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    cancelButton.keyEquivalent = @"\033";

    NSButton *okButton = [NSButton buttonWithTitle:_(@"OK") target:self action:@selector(okTrackPropertiesAction:)];
    okButton.translatesAutoresizingMaskIntoConstraints = NO;
    okButton.keyEquivalent = @"\r";

    [contentView addSubview:filename];
    [contentView addSubview:tabView];
    [contentView addSubview:configureButton];
    [contentView addSubview:reloadButton];
    [contentView addSubview:applyButton];
    [contentView addSubview:cancelButton];
    [contentView addSubview:okButton];

    [NSLayoutConstraint activateConstraints:@[
        [filename.topAnchor constraintEqualToAnchor:contentView.topAnchor],
        [filename.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:14],
        [filename.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-14],

        [tabView.topAnchor constraintEqualToAnchor:filename.bottomAnchor constant:8],
        [tabView.leadingAnchor constraintEqualToAnchor:filename.leadingAnchor],
        [tabView.trailingAnchor constraintEqualToAnchor:filename.trailingAnchor],

        [configureButton.topAnchor constraintEqualToAnchor:tabView.bottomAnchor constant:8],
        [configureButton.leadingAnchor constraintEqualToAnchor:tabView.leadingAnchor],
        [configureButton.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-14],

        [reloadButton.leadingAnchor constraintEqualToAnchor:configureButton.trailingAnchor constant:8],
        [reloadButton.topAnchor constraintEqualToAnchor:configureButton.topAnchor],

        [applyButton.leadingAnchor constraintGreaterThanOrEqualToAnchor:reloadButton.trailingAnchor constant:20],
        [applyButton.topAnchor constraintEqualToAnchor:cancelButton.topAnchor],

        [cancelButton.leadingAnchor constraintEqualToAnchor:applyButton.trailingAnchor constant:8],
        [cancelButton.topAnchor constraintEqualToAnchor:okButton.topAnchor],

        [okButton.leadingAnchor constraintEqualToAnchor:cancelButton.trailingAnchor constant:8],
        [okButton.trailingAnchor constraintEqualToAnchor:tabView.trailingAnchor],
        [okButton.topAnchor constraintEqualToAnchor:configureButton.topAnchor],
    ]];

    // Writing Progress panel
    NSPanel *progressPanel = [[NSPanel alloc] initWithContentRect:NSMakeRect (139, 149, 427, 91)
                                                        styleMask:styleMask
                                                          backing:NSBackingStoreBuffered
                                                            defer:NO];
    progressPanel.title = _(@"Writing Progress");
    progressPanel.allowsToolTipsWhenApplicationIsInactive = NO;
    progressPanel.autorecalculatesKeyViewLoop = NO;
    progressPanel.hidesOnDeactivate = YES;
    progressPanel.releasedWhenClosed = NO;

    NSView *progressContent = progressPanel.contentView;
    NSTextField *currentTrackPath = [NSTextField textFieldWithString:@""];
    currentTrackPath.translatesAutoresizingMaskIntoConstraints = NO;
    currentTrackPath.lineBreakMode = NSLineBreakByClipping;
    currentTrackPath.cell.scrollable = YES;

    NSButton *progressCancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(cancelWritingAction:)];
    progressCancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    progressCancelButton.keyEquivalent = @"\033";

    [progressContent addSubview:currentTrackPath];
    [progressContent addSubview:progressCancelButton];

    [NSLayoutConstraint activateConstraints:@[
        [currentTrackPath.topAnchor constraintEqualToAnchor:progressContent.topAnchor constant:20],
        [currentTrackPath.leadingAnchor constraintEqualToAnchor:progressContent.leadingAnchor constant:20],
        [currentTrackPath.trailingAnchor constraintEqualToAnchor:progressContent.trailingAnchor constant:-20],

        [progressCancelButton.topAnchor constraintEqualToAnchor:currentTrackPath.bottomAnchor constant:12],
        [progressCancelButton.trailingAnchor constraintEqualToAnchor:progressContent.trailingAnchor constant:-20],
        [progressCancelButton.bottomAnchor constraintEqualToAnchor:progressContent.bottomAnchor constant:-16],
    ]];

    // Tag Writer Settings panel
    NSWindowStyleMask settingsStyleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskUtilityWindow;
    NSPanel *tagWriterSettingsPanel = [[NSPanel alloc] initWithContentRect:NSMakeRect (167, 107, 493, 263)
                                                                 styleMask:settingsStyleMask
                                                                   backing:NSBackingStoreBuffered
                                                                     defer:NO];
    tagWriterSettingsPanel.title = _(@"Tag Writer Settings");
    tagWriterSettingsPanel.allowsToolTipsWhenApplicationIsInactive = NO;
    tagWriterSettingsPanel.autorecalculatesKeyViewLoop = NO;
    tagWriterSettingsPanel.hidesOnDeactivate = YES;
    tagWriterSettingsPanel.releasedWhenClosed = NO;
    tagWriterSettingsPanel.contentMinSize = NSMakeSize (493, 263);

    NSView *settingsContent = tagWriterSettingsPanel.contentView;

    NSTextField *mp3Header = [NSTextField labelWithString:@"MP3"];
    mp3Header.translatesAutoresizingMaskIntoConstraints = NO;
    mp3Header.font = [NSFont boldSystemFontOfSize:NSFont.systemFontSize];

    NSButton *mp3WriteID3v2 = [NSButton checkboxWithTitle:_(@"Write ID3v2") target:self action:@selector(mp3WriteID3v2Action:)];
    mp3WriteID3v2.translatesAutoresizingMaskIntoConstraints = NO;
    NSButton *mp3WriteID3v1 = [NSButton checkboxWithTitle:_(@"Write ID3v1") target:self action:@selector(mp3WriteID3v1Action:)];
    mp3WriteID3v1.translatesAutoresizingMaskIntoConstraints = NO;
    NSButton *mp3WriteAPEv2 = [NSButton checkboxWithTitle:_(@"Write APEv2") target:self action:@selector(mp3WriteAPEv2Action:)];
    mp3WriteAPEv2.translatesAutoresizingMaskIntoConstraints = NO;

    NSButton *mp3StripID3v2 = [NSButton checkboxWithTitle:_(@"Strip ID3v2") target:self action:@selector(mp3StripID3v2Action:)];
    mp3StripID3v2.translatesAutoresizingMaskIntoConstraints = NO;
    NSButton *mp3StripID3v1 = [NSButton checkboxWithTitle:_(@"Strip ID3v1") target:self action:@selector(mp3StripID3v1Action:)];
    mp3StripID3v1.translatesAutoresizingMaskIntoConstraints = NO;
    NSButton *mp3StripAPEv2 = [NSButton checkboxWithTitle:_(@"Strip APEv2") target:self action:@selector(mp3StripAPEv2Action:)];
    mp3StripAPEv2.translatesAutoresizingMaskIntoConstraints = NO;

    NSTextField *id3v2VersionLabel = [NSTextField labelWithString:_(@"ID3v2 version")];
    id3v2VersionLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [id3v2VersionLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSPopUpButton *mp3ID3v2Version = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    mp3ID3v2Version.translatesAutoresizingMaskIntoConstraints = NO;
    [mp3ID3v2Version addItemsWithTitles:@[_(@"2.3 (Recommended)"), @"2.4"]];
    mp3ID3v2Version.target = self;
    mp3ID3v2Version.action = @selector(mp3ID3v2VersionChangeAction:);

    NSTextField *id3v1CharsetLabel = [NSTextField labelWithString:_(@"ID3v1 character encoding (default is iso8859-1)")];
    id3v1CharsetLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [id3v1CharsetLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *mp3ID3v1Charset = [NSTextField textFieldWithString:@"iso8859-1"];
    mp3ID3v1Charset.translatesAutoresizingMaskIntoConstraints = NO;
    mp3ID3v1Charset.lineBreakMode = NSLineBreakByClipping;
    mp3ID3v1Charset.cell.scrollable = YES;
    mp3ID3v1Charset.cell.sendsActionOnEndEditing = YES;
    mp3ID3v1Charset.target = self;
    mp3ID3v1Charset.action = @selector(mp3ID3v1CharsetChangeAction:);

    NSTextField *apeHeader = [NSTextField labelWithString:@"APE"];
    apeHeader.translatesAutoresizingMaskIntoConstraints = NO;
    apeHeader.font = [NSFont boldSystemFontOfSize:NSFont.systemFontSize];

    NSButton *apeWriteID3v2 = [NSButton checkboxWithTitle:_(@"Write ID3v2.4") target:self action:@selector(apeWriteID3v2Action:)];
    apeWriteID3v2.translatesAutoresizingMaskIntoConstraints = NO;
    NSButton *apeStripID3v2 = [NSButton checkboxWithTitle:_(@"Strip ID3v2") target:self action:@selector(apeStripID3v2Action:)];
    apeStripID3v2.translatesAutoresizingMaskIntoConstraints = NO;
    NSButton *apeWriteAPEv2 = [NSButton checkboxWithTitle:_(@"Write APEv2") target:self action:@selector(apeWriteAPEv2Action:)];
    apeWriteAPEv2.translatesAutoresizingMaskIntoConstraints = NO;
    NSButton *apeStripAPEv2 = [NSButton checkboxWithTitle:_(@"Strip APEv2") target:self action:@selector(apeStripAPEv2Action:)];
    apeStripAPEv2.translatesAutoresizingMaskIntoConstraints = NO;

    NSTextField *wvHeader = [NSTextField labelWithString:@"WavPack"];
    wvHeader.translatesAutoresizingMaskIntoConstraints = NO;
    wvHeader.font = [NSFont boldSystemFontOfSize:NSFont.systemFontSize];

    NSButton *wvWriteAPEv2 = [NSButton checkboxWithTitle:_(@"Write APEv2") target:self action:@selector(wvWriteAPEv2Action:)];
    wvWriteAPEv2.translatesAutoresizingMaskIntoConstraints = NO;
    NSButton *wvStripAPEv2 = [NSButton checkboxWithTitle:_(@"Strip APEv2") target:self action:@selector(wvStripAPEv2Action:)];
    wvStripAPEv2.translatesAutoresizingMaskIntoConstraints = NO;
    NSButton *wvWriteID3v1 = [NSButton checkboxWithTitle:_(@"Write ID3v1") target:self action:@selector(wvWriteID3v1Action:)];
    wvWriteID3v1.translatesAutoresizingMaskIntoConstraints = NO;
    NSButton *wvStripID3v1 = [NSButton checkboxWithTitle:_(@"Strip ID3v1") target:self action:@selector(wvStripID3v1Action:)];
    wvStripID3v1.translatesAutoresizingMaskIntoConstraints = NO;

    NSButton *settingsCloseButton = [NSButton buttonWithTitle:_(@"Close") target:self action:@selector(tagWriterSettingsCloseAction:)];
    settingsCloseButton.translatesAutoresizingMaskIntoConstraints = NO;
    settingsCloseButton.keyEquivalent = @"\033";

    [settingsContent addSubview:mp3Header];
    [settingsContent addSubview:mp3WriteID3v2];
    [settingsContent addSubview:mp3WriteID3v1];
    [settingsContent addSubview:mp3WriteAPEv2];
    [settingsContent addSubview:mp3StripID3v2];
    [settingsContent addSubview:mp3StripID3v1];
    [settingsContent addSubview:mp3StripAPEv2];
    [settingsContent addSubview:id3v2VersionLabel];
    [settingsContent addSubview:mp3ID3v2Version];
    [settingsContent addSubview:id3v1CharsetLabel];
    [settingsContent addSubview:mp3ID3v1Charset];
    [settingsContent addSubview:apeHeader];
    [settingsContent addSubview:apeWriteID3v2];
    [settingsContent addSubview:apeStripID3v2];
    [settingsContent addSubview:apeWriteAPEv2];
    [settingsContent addSubview:apeStripAPEv2];
    [settingsContent addSubview:wvHeader];
    [settingsContent addSubview:wvWriteAPEv2];
    [settingsContent addSubview:wvStripAPEv2];
    [settingsContent addSubview:wvWriteID3v1];
    [settingsContent addSubview:wvStripID3v1];
    [settingsContent addSubview:settingsCloseButton];

    [NSLayoutConstraint activateConstraints:@[
        [mp3Header.topAnchor constraintEqualToAnchor:settingsContent.topAnchor constant:20],
        [mp3Header.leadingAnchor constraintEqualToAnchor:settingsContent.leadingAnchor constant:20],

        [mp3WriteID3v2.topAnchor constraintEqualToAnchor:mp3Header.bottomAnchor constant:8],
        [mp3WriteID3v2.leadingAnchor constraintEqualToAnchor:settingsContent.leadingAnchor constant:30],
        [mp3WriteID3v1.centerYAnchor constraintEqualToAnchor:mp3WriteID3v2.centerYAnchor],
        [mp3WriteID3v1.leadingAnchor constraintEqualToAnchor:mp3WriteID3v2.trailingAnchor constant:12],
        [mp3WriteAPEv2.centerYAnchor constraintEqualToAnchor:mp3WriteID3v2.centerYAnchor],
        [mp3WriteAPEv2.leadingAnchor constraintEqualToAnchor:mp3WriteID3v1.trailingAnchor constant:12],

        [mp3StripID3v2.topAnchor constraintEqualToAnchor:mp3WriteID3v2.bottomAnchor constant:6],
        [mp3StripID3v2.leadingAnchor constraintEqualToAnchor:mp3WriteID3v2.leadingAnchor],
        [mp3StripID3v1.centerYAnchor constraintEqualToAnchor:mp3StripID3v2.centerYAnchor],
        [mp3StripID3v1.leadingAnchor constraintEqualToAnchor:mp3WriteID3v1.leadingAnchor],
        [mp3StripAPEv2.centerYAnchor constraintEqualToAnchor:mp3StripID3v2.centerYAnchor],
        [mp3StripAPEv2.leadingAnchor constraintEqualToAnchor:mp3WriteAPEv2.leadingAnchor],

        [mp3ID3v2Version.topAnchor constraintEqualToAnchor:mp3StripID3v2.bottomAnchor constant:10],
        [id3v2VersionLabel.leadingAnchor constraintEqualToAnchor:settingsContent.leadingAnchor constant:30],
        [id3v2VersionLabel.firstBaselineAnchor constraintEqualToAnchor:mp3ID3v2Version.firstBaselineAnchor],
        [mp3ID3v2Version.leadingAnchor constraintEqualToAnchor:id3v2VersionLabel.trailingAnchor constant:8],
        [mp3ID3v2Version.trailingAnchor constraintEqualToAnchor:settingsContent.trailingAnchor constant:-20],

        [mp3ID3v1Charset.topAnchor constraintEqualToAnchor:mp3ID3v2Version.bottomAnchor constant:8],
        [id3v1CharsetLabel.leadingAnchor constraintEqualToAnchor:settingsContent.leadingAnchor constant:30],
        [id3v1CharsetLabel.firstBaselineAnchor constraintEqualToAnchor:mp3ID3v1Charset.firstBaselineAnchor],
        [mp3ID3v1Charset.leadingAnchor constraintEqualToAnchor:id3v1CharsetLabel.trailingAnchor constant:8],
        [mp3ID3v1Charset.trailingAnchor constraintEqualToAnchor:settingsContent.trailingAnchor constant:-20],

        [apeHeader.topAnchor constraintEqualToAnchor:mp3ID3v1Charset.bottomAnchor constant:12],
        [apeHeader.leadingAnchor constraintEqualToAnchor:settingsContent.leadingAnchor constant:20],

        [apeWriteID3v2.topAnchor constraintEqualToAnchor:apeHeader.bottomAnchor constant:8],
        [apeWriteID3v2.leadingAnchor constraintEqualToAnchor:settingsContent.leadingAnchor constant:30],
        [apeWriteAPEv2.centerYAnchor constraintEqualToAnchor:apeWriteID3v2.centerYAnchor],
        [apeWriteAPEv2.leadingAnchor constraintEqualToAnchor:apeWriteID3v2.trailingAnchor constant:12],

        [apeStripID3v2.topAnchor constraintEqualToAnchor:apeWriteID3v2.bottomAnchor constant:6],
        [apeStripID3v2.leadingAnchor constraintEqualToAnchor:apeWriteID3v2.leadingAnchor],
        [apeStripAPEv2.centerYAnchor constraintEqualToAnchor:apeStripID3v2.centerYAnchor],
        [apeStripAPEv2.leadingAnchor constraintEqualToAnchor:apeWriteAPEv2.leadingAnchor],

        [wvHeader.topAnchor constraintEqualToAnchor:apeHeader.topAnchor],
        [wvHeader.leadingAnchor constraintEqualToAnchor:settingsContent.leadingAnchor constant:266],

        [wvWriteAPEv2.topAnchor constraintEqualToAnchor:wvHeader.bottomAnchor constant:8],
        [wvWriteAPEv2.leadingAnchor constraintEqualToAnchor:settingsContent.leadingAnchor constant:278],
        [wvWriteID3v1.centerYAnchor constraintEqualToAnchor:wvWriteAPEv2.centerYAnchor],
        [wvWriteID3v1.leadingAnchor constraintEqualToAnchor:wvWriteAPEv2.trailingAnchor constant:12],

        [wvStripAPEv2.topAnchor constraintEqualToAnchor:wvWriteAPEv2.bottomAnchor constant:6],
        [wvStripAPEv2.leadingAnchor constraintEqualToAnchor:wvWriteAPEv2.leadingAnchor],
        [wvStripID3v1.centerYAnchor constraintEqualToAnchor:wvStripAPEv2.centerYAnchor],
        [wvStripID3v1.leadingAnchor constraintEqualToAnchor:wvWriteID3v1.leadingAnchor],

        [settingsCloseButton.topAnchor constraintEqualToAnchor:apeStripID3v2.bottomAnchor constant:14],
        [settingsCloseButton.trailingAnchor constraintEqualToAnchor:settingsContent.trailingAnchor constant:-20],
        [settingsCloseButton.bottomAnchor constraintEqualToAnchor:settingsContent.bottomAnchor constant:-16],
    ]];

    self.filename = filename;
    self.metadataTableContainerView = metadataTableContainerView;
    self.propertiesTableContainerView = propertiesTableContainerView;
    self.applyButton = applyButton;
    self.progressPanel = progressPanel;
    self.currentTrackPath = currentTrackPath;
    self.tagWriterSettingsPanel = tagWriterSettingsPanel;
    self.mp3WriteID3v2 = mp3WriteID3v2;
    self.mp3WriteID3v1 = mp3WriteID3v1;
    self.mp3WriteAPEv2 = mp3WriteAPEv2;
    self.mp3StripID3v2 = mp3StripID3v2;
    self.mp3StripID3v1 = mp3StripID3v1;
    self.mp3StripAPEv2 = mp3StripAPEv2;
    self.mp3ID3v2Version = mp3ID3v2Version;
    self.mp3ID3v1Charset = mp3ID3v1Charset;
    self.apeWriteID3v2 = apeWriteID3v2;
    self.apeWriteAPEv2 = apeWriteAPEv2;
    self.apeStripID3v2 = apeStripID3v2;
    self.apeStripAPEv2 = apeStripAPEv2;
    self.wvWriteAPEv2 = wvWriteAPEv2;
    self.wvWriteID3v1 = wvWriteID3v1;
    self.wvStripAPEv2 = wvStripAPEv2;
    self.wvStripID3v1 = wvStripID3v1;
    self.window = window;
}

- (void)windowDidLoad {
    [super windowDidLoad];
    self.window.delegate = self;

    self.metadataListViewController = [TrackPropertiesListViewController new];
    self.metadataListViewController.delegate = self;
    self.propertiesListViewController = [TrackPropertiesListViewController new];
    self.applyButton.enabled = self.metadataListViewController.isModified;

    self.metadataListViewController.view.translatesAutoresizingMaskIntoConstraints = NO;
    self.propertiesListViewController.view.translatesAutoresizingMaskIntoConstraints = NO;

    [self.metadataTableContainerView addSubview:self.metadataListViewController.view];
    [self.propertiesTableContainerView addSubview:self.propertiesListViewController.view];

    [NSLayoutConstraint activateConstraints:@[
        [self.metadataListViewController.view.leadingAnchor constraintEqualToAnchor:self.metadataTableContainerView.leadingAnchor],
        [self.metadataListViewController.view.trailingAnchor constraintEqualToAnchor:self.metadataTableContainerView.trailingAnchor],
        [self.metadataListViewController.view.topAnchor constraintEqualToAnchor:self.metadataTableContainerView.topAnchor],
        [self.metadataListViewController.view.bottomAnchor constraintEqualToAnchor:self.metadataTableContainerView.bottomAnchor],
        [self.propertiesListViewController.view.leadingAnchor constraintEqualToAnchor:self.propertiesTableContainerView.leadingAnchor],
        [self.propertiesListViewController.view.trailingAnchor constraintEqualToAnchor:self.propertiesTableContainerView.trailingAnchor],
        [self.propertiesListViewController.view.topAnchor constraintEqualToAnchor:self.propertiesTableContainerView.topAnchor],
        [self.propertiesListViewController.view.bottomAnchor constraintEqualToAnchor:self.propertiesTableContainerView.bottomAnchor],
    ]];

    [self setupArtworkTab];
}

#pragma mark - TrackPropertiesListViewControllerDelegate

- (void)trackPropertiesListViewControllerDidChangeModified:(TrackPropertiesListViewController *)viewController {
    if (viewController == self.metadataListViewController) {
        self.applyButton.enabled = viewController.isModified || viewController.hasTypedText;
    }
}

#pragma mark - Artwork tab

static void
artwork_cover_callback (int error, ddb_cover_query_t *query, ddb_cover_info_t *cover);

static ddb_artwork_plugin_t *
artworkPlugin (void) {
    return (ddb_artwork_plugin_t *)deadbeef->plug_get_for_id ("artwork2");
}

static void
cancelArtworkQueries (int64_t sourceId) {
    if (sourceId == 0) {
        return;
    }
    ddb_artwork_plugin_t *plugin = artworkPlugin ();
    if (plugin != NULL) {
        plugin->cancel_queries_with_source_id (sourceId);
    }
}

static NSString *const ArtworkNameColumnID = @"Name";
static NSString *const ArtworkPictureColumnID = @"Picture";

- (NSTabView *)findTabView {
    for (NSView *view in self.window.contentView.subviews) {
        if ([view isKindOfClass:NSTabView.class]) {
            return (NSTabView *)view;
        }
    }
    return nil;
}

- (void)setupArtworkTab {
    // Without the artwork plugin (or with the one which can't list the embedded covers), the tab would be useless
    ddb_artwork_plugin_t *plugin = artworkPlugin ();
    if (plugin == NULL || plugin->plugin.plugin.version_minor < 1) {
        return;
    }

    NSTabView *tabView = [self findTabView];
    if (tabView == nil) {
        return;
    }

    NSView *container = [[NSView alloc] initWithFrame:NSZeroRect];

    NSTableView *tableView = [[NSTableView alloc] initWithFrame:NSZeroRect];
    tableView.allowsMultipleSelection = NO;
    tableView.allowsEmptySelection = YES;
    tableView.rowHeight = 96;
    tableView.columnAutoresizingStyle = NSTableViewLastColumnOnlyAutoresizingStyle;

    NSTableColumn *nameColumn = [[NSTableColumn alloc] initWithIdentifier:ArtworkNameColumnID];
    nameColumn.title = _(@"Name");
    nameColumn.width = 150;
    nameColumn.minWidth = 40;
    [tableView addTableColumn:nameColumn];

    NSTableColumn *pictureColumn = [[NSTableColumn alloc] initWithIdentifier:ArtworkPictureColumnID];
    pictureColumn.title = _(@"Picture");
    pictureColumn.width = 280;
    pictureColumn.minWidth = 40;
    [tableView addTableColumn:pictureColumn];

    tableView.dataSource = self;
    tableView.delegate = self;

    NSScrollView *scrollView = [[NSScrollView alloc] initWithFrame:NSZeroRect];
    scrollView.translatesAutoresizingMaskIntoConstraints = NO;
    scrollView.hasVerticalScroller = YES;
    scrollView.autohidesScrollers = YES;
    scrollView.borderType = NSNoBorder;
    scrollView.documentView = tableView;
    scrollView.hidden = YES;
    [container addSubview:scrollView];

    NSTextField *label = [NSTextField wrappingLabelWithString:@""];
    label.translatesAutoresizingMaskIntoConstraints = NO;
    label.alignment = NSTextAlignmentCenter;
    label.textColor = NSColor.secondaryLabelColor;
    label.hidden = YES;
    [container addSubview:label];

    NSProgressIndicator *progressIndicator = [[NSProgressIndicator alloc] initWithFrame:NSZeroRect];
    progressIndicator.translatesAutoresizingMaskIntoConstraints = NO;
    progressIndicator.style = NSProgressIndicatorStyleSpinning;
    progressIndicator.indeterminate = YES;
    progressIndicator.displayedWhenStopped = NO;
    [container addSubview:progressIndicator];

    [NSLayoutConstraint activateConstraints:@[
        [progressIndicator.centerXAnchor constraintEqualToAnchor:container.centerXAnchor],
        [progressIndicator.centerYAnchor constraintEqualToAnchor:container.centerYAnchor],
        [scrollView.leadingAnchor constraintEqualToAnchor:container.leadingAnchor],
        [scrollView.trailingAnchor constraintEqualToAnchor:container.trailingAnchor],
        [scrollView.topAnchor constraintEqualToAnchor:container.topAnchor],
        [scrollView.bottomAnchor constraintEqualToAnchor:container.bottomAnchor],
        [label.centerXAnchor constraintEqualToAnchor:container.centerXAnchor],
        [label.centerYAnchor constraintEqualToAnchor:container.centerYAnchor],
        [label.leadingAnchor constraintGreaterThanOrEqualToAnchor:container.leadingAnchor constant:8],
        [label.trailingAnchor constraintLessThanOrEqualToAnchor:container.trailingAnchor constant:-8],
    ]];

    NSTabViewItem *item = [[NSTabViewItem alloc] initWithIdentifier:@"3"];
    item.label = _(@"Artwork");
    item.view = container;
    [tabView addTabViewItem:item];

    self.artworkScrollView = scrollView;
    self.artworkTableView = tableView;
    self.artworkMessageLabel = label;
    self.artworkProgressIndicator = progressIndicator;
}

static NSString *
artworkNameForCoverType (ddb_artwork_cover_type_t coverType) {
    switch (coverType) {
    case DDB_ARTWORK_COVER_TYPE_OTHER:
        return _(@"Other");
    case DDB_ARTWORK_COVER_TYPE_FILE_ICON:
        return _(@"File Icon (32x32 PNG)");
    case DDB_ARTWORK_COVER_TYPE_OTHER_FILE_ICON:
        return _(@"Other File Icon");
    case DDB_ARTWORK_COVER_TYPE_FRONT:
        return _(@"Front Cover");
    case DDB_ARTWORK_COVER_TYPE_BACK:
        return _(@"Back Cover");
    case DDB_ARTWORK_COVER_TYPE_LEAFLET_PAGE:
        return _(@"Leaflet Page");
    case DDB_ARTWORK_COVER_TYPE_MEDIA:
        return _(@"Media");
    case DDB_ARTWORK_COVER_TYPE_LEAD_ARTIST:
        return _(@"Lead Artist");
    case DDB_ARTWORK_COVER_TYPE_ARTIST:
        return _(@"Artist");
    case DDB_ARTWORK_COVER_TYPE_CONDUCTOR:
        return _(@"Conductor");
    case DDB_ARTWORK_COVER_TYPE_BAND:
        return _(@"Band / Orchestra");
    case DDB_ARTWORK_COVER_TYPE_COMPOSER:
        return _(@"Composer");
    case DDB_ARTWORK_COVER_TYPE_LYRICIST:
        return _(@"Lyricist");
    case DDB_ARTWORK_COVER_TYPE_RECORDING_LOCATION:
        return _(@"Recording Location");
    case DDB_ARTWORK_COVER_TYPE_DURING_RECORDING:
        return _(@"During Recording");
    case DDB_ARTWORK_COVER_TYPE_DURING_PERFORMANCE:
        return _(@"During Performance");
    case DDB_ARTWORK_COVER_TYPE_VIDEO_SCREEN_CAPTURE:
        return _(@"Video Screen Capture");
    case DDB_ARTWORK_COVER_TYPE_BRIGHT_FISH:
        return _(@"A Bright Coloured Fish");
    case DDB_ARTWORK_COVER_TYPE_ILLUSTRATION:
        return _(@"Illustration");
    case DDB_ARTWORK_COVER_TYPE_BAND_LOGO:
        return _(@"Band / Artist Logotype");
    case DDB_ARTWORK_COVER_TYPE_PUBLISHER_LOGO:
        return _(@"Publisher / Studio Logotype");
    case DDB_ARTWORK_COVER_TYPE_DEFAULT:
        break;
    }
    return _(@"Cover");
}

// Shows either the message (if non-nil) or the table with the artwork (if there are items to show).
- (void)showArtworkMessage:(NSString *)message {
    [self.artworkProgressIndicator stopAnimation:nil];
    self.artworkMessageLabel.stringValue = message ?: @"";
    self.artworkMessageLabel.hidden = message == nil;
    self.artworkScrollView.hidden = message != nil || self.artworkItems.count == 0;
    [self.artworkTableView reloadData];
}

- (void)requestArtworkForTrack:(DB_playItem_t *)track
                        plugin:(ddb_artwork_plugin_t *)plugin
                    coverIndex:(int)coverIndex
                         flags:(uint32_t)flags
                    completion:(void (^)(NSImage *image, ddb_artwork_cover_type_t coverType))completion {
    ddb_cover_query_t *query = calloc (1, sizeof (ddb_cover_query_t));
    query->_size = sizeof (ddb_cover_query_t);
    query->track = track;
    query->flags = flags;
    query->source_id = self.artworkSourceId;
    query->cover_index = coverIndex;
    deadbeef->pl_item_ref (track);
    query->user_data = (void *)CFBridgingRetain (completion);
    plugin->cover_get (query, artwork_cover_callback);
}

// Cancels the queued artwork queries, and makes the results of the running ones to be ignored.
// The queries which are already being processed by the artwork plugin can't be interrupted.
- (void)cancelArtworkLoading {
    self.artworkGeneration++;
    cancelArtworkQueries (self.artworkSourceId);
    [self.artworkProgressIndicator stopAnimation:nil];
}

- (void)windowWillClose:(NSNotification *)notification {
    [self cancelArtworkLoading];
}

- (void)dealloc {
    cancelArtworkQueries (_artworkSourceId);
}

- (void)reloadArtwork {
    if (self.artworkTableView == nil) {
        return;
    }

    // Cancel and invalidate any pending load
    [self cancelArtworkLoading];
    self.artworkItems = nil;

    int numtracks = self.metadataListViewController.numtracks;
    if (numtracks > 1) {
        [self showArtworkMessage:_(@"Artwork can't be shown for multiple tracks. Select a single track.")];
        return;
    }

    ddb_artwork_plugin_t *plugin = artworkPlugin ();
    if (numtracks != 1 || plugin == NULL) {
        [self showArtworkMessage:_(@"No artwork found.")];
        return;
    }

    if (self.artworkSourceId == 0) {
        self.artworkSourceId = plugin->allocate_source_id ();
    }

    // Loading: show the progress indicator until all the results arrive
    self.artworkMessageLabel.hidden = YES;
    self.artworkScrollView.hidden = YES;
    [self.artworkTableView reloadData];
    [self.artworkProgressIndicator startAnimation:nil];

    DB_playItem_t *track = self.metadataListViewController.tracks[0];
    NSUInteger generation = self.artworkGeneration;
    __weak TrackPropertiesWindowController *weakSelf = self;

    // Counting the covers reads the file, so it's done in the background.
    // The track is referenced, because the track list can be replaced in the meantime.
    deadbeef->pl_item_ref (track);
    dispatch_async (dispatch_get_global_queue (DISPATCH_QUEUE_PRIORITY_DEFAULT, 0), ^{
        int count = 0;
        if (plugin->plugin.plugin.version_minor >= 1) {
            count = plugin->cover_count_in_track (track);
        }

        dispatch_async (dispatch_get_main_queue (), ^{
            TrackPropertiesWindowController *strongSelf = weakSelf;
            if (strongSelf != nil && strongSelf.artworkGeneration == generation) {
                [strongSelf requestArtworkForTrack:track plugin:plugin coverCount:count generation:generation];
            }
            // the queries hold their own references
            deadbeef->pl_item_unref (track);
        });
    });
}

// Loads every cover embedded in the file (@c count of them), one query per cover.
// Only the covers embedded in the file are shown: the queries don't search local folders or online services,
// and don't use the cache, so that the images are returned in memory.
- (void)requestArtworkForTrack:(DB_playItem_t *)track
                        plugin:(ddb_artwork_plugin_t *)plugin
                    coverCount:(int)count
                    generation:(NSUInteger)generation {
    __weak TrackPropertiesWindowController *weakSelf = self;
    if (count <= 0) {
        [self showArtworkMessage:_(@"No artwork found.")];
        return;
    }
    NSUInteger numRequests = count;

    // Accessed on the main thread only
    NSMutableArray *results = [NSMutableArray new];
    for (NSUInteger i = 0; i < numRequests; i++) {
        [results addObject:NSNull.null];
    }
    __block NSUInteger pending = numRequests;

    for (NSUInteger i = 0; i < numRequests; i++) {
        void (^completion)(NSImage *, ddb_artwork_cover_type_t) = ^(NSImage *image, ddb_artwork_cover_type_t coverType) {
            TrackPropertiesWindowController *strongSelf = weakSelf;
            if (strongSelf == nil || strongSelf.artworkGeneration != generation) {
                return;
            }
            if (image != nil) {
                results[i] = @{ @"name": artworkNameForCoverType (coverType), @"image": image };
            }
            pending--;
            if (pending != 0) {
                return;
            }

            NSMutableArray<NSDictionary *> *items = [NSMutableArray new];
            for (id result in results) {
                if (result != NSNull.null) {
                    [items addObject:result];
                }
            }
            strongSelf.artworkItems = items;
            [strongSelf showArtworkMessage:items.count != 0 ? nil : _(@"No artwork found.")];
        };

        [self requestArtworkForTrack:track
                              plugin:plugin
                          coverIndex:(int)i
                               flags:DDB_ARTWORK_FLAG_ONLY_EMBEDDED
                                   | DDB_ARTWORK_FLAG_USE_COVER_INDEX
                                   | DDB_ARTWORK_FLAG_SKIP_CACHE
                          completion:completion];
    }
}

// Called by the artwork plugin on a non-main thread.
static void
artwork_cover_callback (int error, ddb_cover_query_t *query, ddb_cover_info_t *cover) {
    void (^completion)(NSImage *, ddb_artwork_cover_type_t) =
        (void (^)(NSImage *, ddb_artwork_cover_type_t))CFBridgingRelease (query->user_data);
    BOOL cancelled = (query->flags & DDB_ARTWORK_FLAG_CANCELLED) != 0;
    NSString *path = nil;
    NSData *memoryData = nil;
    ddb_artwork_cover_type_t coverType = DDB_ARTWORK_COVER_TYPE_DEFAULT;
    if (!cancelled && error == 0 && cover != NULL && cover->cover_found) {
        // cover_type, image_data and image_data_size were added in API 2.1
        if (cover->image_filename != NULL) {
            path = @(cover->image_filename);
        }
        else if (
            cover->_size >= offsetof (ddb_cover_info_t, image_data_size) + sizeof (cover->image_data_size)
            && cover->image_data != NULL) {
            // the covers loaded with DDB_ARTWORK_FLAG_SKIP_CACHE are in memory
            memoryData = [NSData dataWithBytes:cover->image_data length:cover->image_data_size];
        }
        if (cover->_size >= offsetof (ddb_cover_info_t, cover_type) + sizeof (cover->cover_type)) {
            coverType = cover->cover_type;
        }
    }
    deadbeef->pl_item_unref (query->track);
    free (query);

    // Load the image in the background, and release the cover only after that
    dispatch_async (dispatch_get_global_queue (DISPATCH_QUEUE_PRIORITY_DEFAULT, 0), ^{
        NSImage *image = nil;
        NSData *data = memoryData;
        if (path != nil) {
            data = [NSData dataWithContentsOfFile:path];
        }
        if (data != nil) {
            image = [[NSImage alloc] initWithData:data];
        }
        if (cover != NULL) {
            ddb_artwork_plugin_t *plugin = artworkPlugin ();
            if (plugin != NULL) {
                plugin->cover_info_release (cover);
            }
        }
        dispatch_async (dispatch_get_main_queue (), ^{
            completion (cancelled ? nil : image, coverType);
        });
    });
}

#pragma mark - NSTableViewDataSource / NSTableViewDelegate (artwork table)

- (NSInteger)numberOfRowsInTableView:(NSTableView *)tableView {
    if (tableView != self.artworkTableView) {
        return 0;
    }
    return self.artworkItems.count;
}

- (NSView *)tableView:(NSTableView *)tableView viewForTableColumn:(NSTableColumn *)tableColumn row:(NSInteger)row {
    if (tableView != self.artworkTableView) {
        return nil;
    }

    NSTableCellView *cell = [tableView makeViewWithIdentifier:tableColumn.identifier owner:self];
    if (cell == nil) {
        cell = [[NSTableCellView alloc] initWithFrame:NSZeroRect];
        cell.identifier = tableColumn.identifier;

        if ([tableColumn.identifier isEqualToString:ArtworkPictureColumnID]) {
            NSImageView *imageView = [NSImageView new];
            imageView.translatesAutoresizingMaskIntoConstraints = NO;
            imageView.imageScaling = NSImageScaleProportionallyUpOrDown;
            imageView.imageAlignment = NSImageAlignLeft;
            [cell addSubview:imageView];
            cell.imageView = imageView;
            [NSLayoutConstraint activateConstraints:@[
                [imageView.leadingAnchor constraintEqualToAnchor:cell.leadingAnchor constant:2],
                [imageView.trailingAnchor constraintEqualToAnchor:cell.trailingAnchor constant:-2],
                [imageView.topAnchor constraintEqualToAnchor:cell.topAnchor constant:2],
                [imageView.bottomAnchor constraintEqualToAnchor:cell.bottomAnchor constant:-2],
            ]];
        }
        else {
            NSTextField *textField = [NSTextField labelWithString:@""];
            textField.translatesAutoresizingMaskIntoConstraints = NO;
            textField.lineBreakMode = NSLineBreakByTruncatingTail;
            [cell addSubview:textField];
            cell.textField = textField;
            [NSLayoutConstraint activateConstraints:@[
                [textField.leadingAnchor constraintEqualToAnchor:cell.leadingAnchor constant:2],
                [textField.trailingAnchor constraintEqualToAnchor:cell.trailingAnchor constant:-2],
                [textField.centerYAnchor constraintEqualToAnchor:cell.centerYAnchor],
            ]];
        }
    }

    NSDictionary *item = self.artworkItems[row];
    if ([tableColumn.identifier isEqualToString:ArtworkPictureColumnID]) {
        cell.imageView.image = item[@"image"];
    }
    else {
        cell.textField.stringValue = item[@"name"];
    }
    return cell;
}

- (void)reloadContent {
    if (!self.window) {
        return;
    }
    self.close_after_writing = NO;

    if (self.playlist) {
        [self.metadataListViewController loadFromPlaylist:self.playlist context:self.context flags:TrackPropertiesListFlagMetadata|TrackPropertiesListFlagEditable];
        [self.propertiesListViewController loadFromPlaylist:self.playlist context:self.context flags:TrackPropertiesListFlagProperties];
    }
    else if (self.mediaLibraryItems) {
        [self.metadataListViewController loadFromMediaLibraryItems:self.mediaLibraryItems flags:TrackPropertiesListFlagMetadata|TrackPropertiesListFlagEditable];
        [self.propertiesListViewController loadFromMediaLibraryItems:self.mediaLibraryItems flags:TrackPropertiesListFlagProperties];
    }

    NSString *fname;

    if (self.metadataListViewController.numtracks == 1) {
        deadbeef->pl_lock ();
        fname = @(deadbeef->pl_find_meta_raw (self.metadataListViewController.tracks[0], ":URI") ?: "");

        deadbeef->pl_unlock ();
    }
    else if (self.metadataListViewController.numtracks != 0) {
        fname = _(@"[Multiple Values]");
    }
    else {
        fname = _(@"[Nothing Selected]");
    }

    if (self.filename) {
        self.filename.stringValue = fname;
    }

    [self reloadArtwork];
}

- (NSSet<NSString *> *)specialFields {
    static NSSet<NSString *> *specialFields;

    if (specialFields == nil) {
        specialFields = [[NSSet alloc] initWithArray:@[
            @"comment",
            @"lyrics",
        ]];
    }

    return specialFields;
}

// tracks: one for each track of the list
- (void)setMetadata:(TrackPropertiesListItem *)dict forTracks:(DB_playItem_t **)tracks {
    NSString *key = dict.key;
    const char *skey = key.UTF8String;
    NSMutableArray<NSString *> *values = dict.values;

    // Internal fields (such as :URI, the location of the file) are not tags, and removing them would break the track
    if (key.length == 0 || skey[0] == ':' || skey[0] == '!') {
        return;
    }

    for (int i = 0; i < self.metadataListViewController.numtracks; i++) {
        NSString *value = values[i];
        NSArray *components;

        // Don't split up special fields, which are not supposed to be multi-value
        if (![[self specialFields] containsObject:key.lowercaseString]) {
            components = [value componentsSeparatedByString:@";"];
        }
        else {
            components = @[value];
        }

        NSMutableArray *transformedValues = [NSMutableArray new];
        for (NSString *val in components) {
            NSUInteger j = 0;
            while ((j < val.length)
                   && [[NSCharacterSet whitespaceCharacterSet] characterIsMember:[val characterAtIndex:j]]) {
                j++;
            }
            // empty or whitespace-only?
            if (j == val.length) {
                continue;
            }
            [transformedValues addObject: (j == 0 ? val : [val substringFromIndex:j])];
        }

        deadbeef->pl_delete_meta (tracks[i], skey);
        for (NSString *val in transformedValues) {
            if (val.length) {
                deadbeef->pl_append_meta (tracks[i], skey, val.UTF8String);
            }
        }
    }
}

// The number of files which are named in the message about tags which couldn't be written
#define MAX_NAMED_FILES 5

// editedTracks: copies of the tracks with the new values. The tracks of the playlist get them when the file is written.
// sharedCueTracks: tracks which are never written, because they share their file through a CUE sheet.
- (void)writeMetaWorker:(DB_playItem_t **)editedTracks exceptTracks:(NSIndexSet *)sharedCueTracks {
    NSMutableSet *fileset = [NSMutableSet new];
    NSMutableOrderedSet<NSString *> *failedFiles = [NSMutableOrderedSet new];
    NSMutableIndexSet *notWritten = [NSMutableIndexSet new];
    for (int t = 0; t < self.metadataListViewController.numtracks; t++) {
        if ([sharedCueTracks containsIndex:t]) {
            continue;
        }
        if (self.progress_aborted) {
            [notWritten addIndex:t];
            continue;
        }
        DB_playItem_t *track = editedTracks[t];
        deadbeef->pl_lock ();
        const char *dec = deadbeef->pl_find_meta_raw (track, ":DECODER");
        char decoder_id[100];
        if (dec) {
            strncpy (decoder_id, dec, sizeof (decoder_id));
        }
        const char *path = deadbeef->pl_find_meta (track, ":URI");
        int match = path && dec;
        NSString *uri = @(path ?: "");
        deadbeef->pl_unlock ();
        if (match) {
            int is_subtrack = deadbeef->pl_get_item_flags (track) & DDB_IS_SUBTRACK;
            if (is_subtrack) {
                if ([fileset containsObject:uri]) {
                    if ([failedFiles containsObject:uri]) {
                        [notWritten addIndex:t];
                    }
                    continue;
                }
                [fileset addObject:uri];
            }
            // update progress
            deadbeef->pl_item_ref (track);
            dispatch_async(dispatch_get_main_queue(), ^{
                self.currentTrackPath.stringValue = uri;
                deadbeef->pl_item_unref (track);
            });
            // find decoder
            DB_decoder_t **decoders = deadbeef->plug_get_decoder_list ();
            for (int i = 0; decoders[i]; i++) {
                if (!strcmp (decoders[i]->plugin.id, decoder_id)) {
                    DB_decoder_t *d = decoders[i];
                    // (the tags of a stream are only in the playlist)
                    if (d->write_metadata && d->write_metadata (track) != 0 && deadbeef->is_local_file (uri.UTF8String)) {
                        [failedFiles addObject:uri];
                        [notWritten addIndex:t];
                    }
                    break;
                }
            }
        }
    }
    dispatch_async(dispatch_get_main_queue(), ^{
        [self didWriteTracks:editedTracks except:notWritten failedFiles:failedFiles.array sharedCueTracks:sharedCueTracks];
    });
}

- (void)didWriteTracks:(DB_playItem_t **)editedTracks except:(NSIndexSet *)notWritten failedFiles:(NSArray<NSString *> *)failedFiles sharedCueTracks:(NSIndexSet *)sharedCueTracks {
    self.isWriting = NO;
    [NSApp endSheet:self.progressPanel];

    // The playlist must not show values which are not in the file
    for (int i = 0; i < self.metadataListViewController.numtracks; i++) {
        if (![notWritten containsIndex:i] && ![sharedCueTracks containsIndex:i]) {
            [self updateTrack:self.metadataListViewController.tracks[i] fromWrittenTrack:editedTracks[i]];
        }
        deadbeef->pl_item_unref (editedTracks[i]);
    }
    free (editedTracks);
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);

    ddb_playlist_t *plt = deadbeef->plt_get_curr ();
    if (plt) {
        deadbeef->plt_modified (plt);
        deadbeef->plt_unref (plt);
    }

    // The list keeps the changes which are not written, so that they can be applied again
    self.metadataListViewController.isModified = notWritten.count > 0;
    if (notWritten.count == 0) {
        if (sharedCueTracks.count > 0) {
            // These changes can't be applied, so the list shows the values of the tracks again
            [self.metadataListViewController reloadData];
        }
        if (self.close_after_writing) {
            [self.window close];
        }
    }
    self.close_after_writing = NO;

    [self.delegate trackPropertiesWindowControllerDidUpdateTracks:self];

    if (failedFiles.count > 0) {
        [self reportFilesNotWritten:failedFiles];
    }
}

- (void)updateTrack:(DB_playItem_t *)track fromWrittenTrack:(DB_playItem_t *)writtenTrack {
    deadbeef->pl_lock ();
    DB_metaInfo_t *meta = deadbeef->pl_get_metadata_head (track);
    while (meta) {
        DB_metaInfo_t *next = meta->next;
        if (meta->key[0] != ':' && meta->key[0] != '!') {
            deadbeef->pl_delete_metadata (track, meta);
        }
        meta = next;
    }
    // Writing can change internal fields too. pl_item_copy leaves fields alone which are still there.
    for (meta = deadbeef->pl_get_metadata_head (writtenTrack); meta; meta = meta->next) {
        if (meta->key[0] == ':') {
            deadbeef->pl_replace_meta (track, meta->key, meta->value);
        }
    }
    deadbeef->pl_item_copy (track, writtenTrack);
    deadbeef->pl_unlock ();
}

- (void)reportFilesNotWritten:(NSArray<NSString *> *)paths {
    NSInteger count = paths.count;
    NSMutableArray<NSString *> *lines = [NSMutableArray new];
    for (NSInteger i = 0; i < MIN (count, MAX_NAMED_FILES); i++) {
        [lines addObject:paths[i].lastPathComponent];
    }
    NSInteger more = count - MAX_NAMED_FILES;
    if (more > 0) {
        [lines addObject:[NSString stringWithFormat:P_(@"+ %ld more item", @"+ %ld more items", more), (long)more]];
    }

    NSAlert *alert = [NSAlert new];
    alert.messageText = [NSString stringWithFormat:P_(@"The tags of %ld file couldn't be written.", @"The tags of %ld files couldn't be written.", count), (long)count];
    alert.informativeText = [lines componentsJoinedByString:@"\n"];
    alert.alertStyle = NSAlertStyleWarning;
    [alert addButtonWithTitle:_(@"OK")];
    [alert beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse returnCode) {
    }];
}

- (IBAction)applyTrackPropertiesAction:(id)sender {
    // a button doesn't take the focus, so a value can still be edited
    [self.metadataListViewController takeOverTypedText];

    if (!self.metadataListViewController.isModified) {
        if (self.close_after_writing) {
            [self close];
        }
        return;
    }

    [self writeChanges];
}

// Tracks of a CUE sheet can share their audio file, whose tags aren't those of a single track
- (NSIndexSet *)findSharedCueTracks {
    int numtracks = self.metadataListViewController.numtracks;
    DB_playItem_t **tracks = self.metadataListViewController.tracks;
    NSMutableIndexSet *indexes = [NSMutableIndexSet new];
    NSMutableData *shared = [NSMutableData dataWithLength:MAX (numtracks, 1)];
    char *isShared = shared.mutableBytes;
    if (trkproperties_find_shared_cue_tracks (tracks, numtracks, isShared) > 0) {
        trkproperties_log_shared_cue_files (tracks, numtracks, isShared);
    }
    for (int i = 0; i < numtracks; i++) {
        if (isShared[i]) {
            [indexes addIndex:i];
        }
    }
    return indexes;
}

- (void)writeChanges {
    int numtracks = self.metadataListViewController.numtracks;
    DB_playItem_t **editedTracks = calloc (MAX (numtracks, 1), sizeof (DB_playItem_t *));
    if (editedTracks == NULL) {
        return;
    }
    for (int i = 0; i < numtracks; i++) {
        editedTracks[i] = deadbeef->pl_item_alloc ();
        deadbeef->pl_item_copy (editedTracks[i], self.metadataListViewController.tracks[i]);
    }
    NSIndexSet *sharedCueTracks = [self findSharedCueTracks];

    deadbeef->pl_lock ();
    NSMutableArray<TrackPropertiesListItem *> *store = self.metadataListViewController.store;

    // delete all metadata properties that are not in the listview
    for (int i = 0; i < self.metadataListViewController.numtracks; i++) {
        DB_metaInfo_t *meta = deadbeef->pl_get_metadata_head (editedTracks[i]);
        while (meta) {
            DB_metaInfo_t *next = meta->next;
            if (meta->key[0] != ':' && meta->key[0] != '!' && meta->key[0] != '_') {
                TrackPropertiesListItem *item;
                for (item in store) {
                    if (!strcasecmp (item.key.UTF8String, meta->key)) {
                        // field found, don't delete
                        break;
                    }
                }

                if (item == NULL) {
                    // field not found, delete
                    deadbeef->pl_delete_metadata (editedTracks[i], meta);
                }
            }
            meta = next;
        }
    }
    // put all metainfo into track
    for (TrackPropertiesListItem *item in store) {
        [self setMetadata:item forTracks:editedTracks];
    }
    deadbeef->pl_unlock ();

    self.progress_aborted = NO;
    self.isWriting = YES;

    [self.window beginSheet:self.progressPanel completionHandler:^(NSModalResponse returnCode) {
    }];

    dispatch_queue_t aQueue = dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0);
    dispatch_async(aQueue, ^{
        [self writeMetaWorker:editedTracks exceptTracks:sharedCueTracks];
    });
}

- (IBAction)cancelWritingAction:(id)sender {
    self.progress_aborted = YES;
}

- (BOOL)windowShouldClose:(id)sender {
    [self.metadataListViewController takeOverTypedText];

    if (self.metadataListViewController.isModified) {
        NSAlert *alert = [NSAlert new];
        [alert addButtonWithTitle:_(@"Yes")];
        [alert addButtonWithTitle:_(@"No")];
        // Escape is set explicitly: AppKit gives it only to a button with the English title "Cancel"
        [alert addButtonWithTitle:_(@"Cancel")].keyEquivalent = @"\033";
        alert.messageText = _(@"Save changes?");
        alert.alertStyle = NSAlertStyleWarning;

        [alert beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse returnCode) {
            if (returnCode == NSAlertFirstButtonReturn) {
                self.close_after_writing = YES;
                [self applyTrackPropertiesAction:alert];
            }
            else if (returnCode == NSAlertSecondButtonReturn){
                self.metadataListViewController.isModified = NO;
                [self.window close];
            }
        }];

        return NO;
    }
    return YES;
}

// FIXME: move to its own windowcontroller
- (IBAction)configureTagWritingAction:(id)sender {
    // init values in the tag writer settings
    // tag writer
    int strip_id3v2 = deadbeef->conf_get_int ("mp3.strip_id3v2", 0);
    int strip_id3v1 = deadbeef->conf_get_int ("mp3.strip_id3v1", 0);
    int strip_apev2 = deadbeef->conf_get_int ("mp3.strip_apev2", 0);
    int write_id3v2 = deadbeef->conf_get_int ("mp3.write_id3v2", 1);
    int write_id3v1 = deadbeef->conf_get_int ("mp3.write_id3v1", 1);
    int write_apev2 = deadbeef->conf_get_int ("mp3.write_apev2", 0);
    int id3v2_version = deadbeef->conf_get_int ("mp3.id3v2_version", 3);
    if (id3v2_version < 3 || id3v2_version > 4) {
        id3v2_version = 3;
    }
    char id3v1_encoding[50];
    deadbeef->conf_get_str ("mp3.id3v1_encoding", "iso8859-1", id3v1_encoding, sizeof (id3v1_encoding));
    int ape_strip_id3v2 = deadbeef->conf_get_int ("ape.strip_id3v2", 0);
    int ape_strip_apev2 = deadbeef->conf_get_int ("ape.strip_apev2", 0);
    int ape_write_id3v2 = deadbeef->conf_get_int ("ape.write_id3v2", 0);
    int ape_write_apev2 = deadbeef->conf_get_int ("ape.write_apev2", 1);
    int wv_strip_apev2 = deadbeef->conf_get_int ("wv.strip_apev2", 0);
    int wv_strip_id3v1 = deadbeef->conf_get_int ("wv.strip_id3v1", 0);
    int wv_write_apev2 = deadbeef->conf_get_int ("wv.write_apev2", 1);
    int wv_write_id3v1 = deadbeef->conf_get_int ("wv.write_id3v1", 0);

    self.mp3WriteID3v2.state = write_id3v2;
    self.mp3WriteID3v1.state = write_id3v1;
    self.mp3WriteAPEv2.state = write_apev2;
    self.mp3StripID3v2.state = strip_id3v2;
    self.mp3StripID3v1.state = strip_id3v1;
    self.mp3StripAPEv2.state = strip_apev2;
    [self.mp3ID3v2Version selectItemAtIndex:id3v2_version-3];
    self.mp3ID3v1Charset.stringValue = @(id3v1_encoding);
    self.apeWriteID3v2.state = ape_write_id3v2;
    self.apeWriteAPEv2.state = ape_write_apev2;
    self.apeStripID3v2.state = ape_strip_id3v2;
    self.apeStripAPEv2.state = ape_strip_apev2;
    self.wvWriteAPEv2.state = wv_write_apev2;
    self.wvWriteID3v1.state = wv_write_id3v1;
    self.wvStripAPEv2.state = wv_strip_apev2;
    self.wvStripID3v1.state = wv_strip_id3v1;

    [self.window beginSheet:self.tagWriterSettingsPanel completionHandler:^(NSModalResponse returnCode) {
    }];
}

- (IBAction)reloadTrackPropertiesAction:(id)sender {
    trkproperties_reload_tags (self.metadataListViewController.tracks, self.metadataListViewController.numtracks);

    deadbeef->pl_save_current();
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
    [self reloadContent];
}

- (IBAction)cancelTrackPropertiesAction:(id)sender {
    if ([self windowShouldClose:sender]) {
        [self close];
    }
}

- (IBAction)okTrackPropertiesAction:(id)sender {
    self.close_after_writing = YES;
    [self applyTrackPropertiesAction:sender];
}


- (IBAction)tagWriterSettingsCloseAction:(id)sender {
    [NSApp endSheet:self.tagWriterSettingsPanel returnCode:NSModalResponseOK];
}

- (IBAction)mp3WriteID3v2Action:(NSButton *)sender {
    deadbeef->conf_set_int ("mp3.write_id3v2", sender.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

- (IBAction)mp3WriteID3v1Action:(NSButton *)sender {
    deadbeef->conf_set_int ("mp3.write_id3v1", sender.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

- (IBAction)mp3WriteAPEv2Action:(NSButton *)sender {
    deadbeef->conf_set_int ("mp3.write_apev2", sender.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

- (IBAction)mp3StripID3v2Action:(NSButton *)sender {
    deadbeef->conf_set_int ("mp3.strip_id3v2", sender.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

- (IBAction)mp3StripID3v1Action:(NSButton *)sender {
    deadbeef->conf_set_int ("mp3.strip_id3v1", sender.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

- (IBAction)mp3StripAPEv2Action:(NSButton *)sender {
    deadbeef->conf_set_int ("mp3.strip_apev2", sender.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

- (IBAction)mp3ID3v2VersionChangeAction:(NSPopUpButton *)sender {
    int ver = (int)sender.indexOfSelectedItem+3;
    deadbeef->conf_set_int ("mp3.id3v2_version", ver);
    deadbeef->conf_save ();
}

- (IBAction)mp3ID3v1CharsetChangeAction:(NSTextField *)sender {
    deadbeef->conf_set_str ("mp3.id3v1_encoding", sender.stringValue.UTF8String);
    deadbeef->conf_save ();
}

- (IBAction)apeWriteID3v2Action:(NSButton *)sender {
    deadbeef->conf_set_int ("ape.write_id3v2", sender.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

- (IBAction)apeWriteAPEv2Action:(NSButton *)sender {
    deadbeef->conf_set_int ("ape.write_apev2", sender.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

- (IBAction)apeStripID3v2Action:(NSButton *)sender {
    deadbeef->conf_set_int ("ape.strip_id3v2", sender.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

- (IBAction)apeStripAPEv2Action:(NSButton *)sender {
    deadbeef->conf_set_int ("ape.strip_apev2", sender.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

- (IBAction)wvWriteAPEv2Action:(NSButton *)sender {
    deadbeef->conf_set_int ("wv.write_apev2", sender.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

- (IBAction)wvWriteID3v1Action:(NSButton *)sender {
    deadbeef->conf_set_int ("wv.write_id3v1", sender.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

- (IBAction)wvStripAPEv2Action:(NSButton *)sender {
    deadbeef->conf_set_int ("wv.strip_apev2", sender.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

- (IBAction)wvStripID3v1Action:(NSButton *)sender {
    deadbeef->conf_set_int ("wv.strip_id3v1", sender.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

@end
