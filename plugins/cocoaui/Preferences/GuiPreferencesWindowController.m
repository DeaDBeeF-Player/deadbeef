//
//  GuiPreferencesWindowController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/26/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "DdbShared.h"
#import "GuiPreferencesWindowController.h"
#import "Localization.h"
#import "PreferencesFormView.h"
#import "PreferencesPageView.h"
#include <deadbeef/deadbeef.h>
#include "../../../shared/default_plugins.h"
#include "../../../shared/langnames.h"

extern DB_functions_t *deadbeef;

@interface GuiPreferencesWindowController ()

// GUI misc controls
@property (weak) IBOutlet NSButton *enableShiftJISDetectionButton;
@property (weak) IBOutlet NSButton *enableCP1251DetectionButton;
@property (weak) IBOutlet NSButton *enableCP936DetectionButton;
@property (weak) IBOutlet NSButton *id3v2TPE2AlbumArtistButton;
@property (weak) IBOutlet NSTextField *titlebarPlayingTextField;
@property (weak) IBOutlet NSTextField *titlebarStoppedTextField;
@property (weak) IBOutlet NSButton *displaySelectionTimeInStatusBarButton;
// 0: none, 1: folders, 2: tracks, 3: folders and tracks
@property (weak) IBOutlet NSPopUpButton *showMedialibCoversPopupButton;
@property (weak) NSPopUpButton *languagePopupButton;

// GUI Playlist controls
@property (weak) IBOutlet NSButton *mmbDeletePlaylistButton;
@property (weak) IBOutlet NSButton *hideRemoveFromDiskButton;
@property (weak) IBOutlet NSButton *namePlaylistFromFolderButton;

// Delete from Disk controls
@property (weak) IBOutlet NSButton *deleteFromDiskUseBinButton;
@property (weak) IBOutlet NSButton *deleteFromDiskEnableConfirmationDialogButton;
@property (weak) IBOutlet NSButton *deleteFromDiskSkipDeletedTracksButton;

// Only created if more than one GUI plugin is available
@property (weak) NSPopUpButton *guiPluginPopupButton;
@property (nonatomic) NSArray<NSString *> *guiPluginNames;

// Only created where a tray icon is supported
@property (weak) NSButton *trayIconButton;
@property (weak) NSButton *closeToTrayButton;

@property (nonatomic, readwrite) NSView *appearancePaneContainerView;

@end

@implementation GuiPreferencesWindowController

// Names of the installed ddb_gui_<name> plugins, as expected by the "gui_plugin" config variable.
- (NSArray<NSString *> *)availableGuiPluginNames {
    NSMutableArray<NSString *> *result = [NSMutableArray new];
    const char **names = deadbeef->plug_get_gui_names ();
    for (int i = 0; names && names[i]; i++) {
        [result addObject:@(names[i])];
    }
    return result;
}

- (void)loadView {
    // --- Tab 1: Player ---
    PreferencesFormView *form = [PreferencesFormView new];

    self.enableShiftJISDetectionButton = [form addCheckboxWithTitle:_(@"Enable Japanese SHIFT-JIS detection and recoding") target:self action:@selector(enableShiftJISDetectionAction:)];
    self.enableCP1251DetectionButton = [form addCheckboxWithTitle:_(@"Enable cyrillic CP1251 detection and recoding") target:self action:@selector(enableCP1251DetectionAction:)];
    self.enableCP936DetectionButton = [form addCheckboxWithTitle:_(@"Enable Chinese CP936 detection and recoding") target:self action:@selector(enableCP936DetectionAction:)];
    self.id3v2TPE2AlbumArtistButton = [form addCheckboxWithTitle:_(@"Treat ID3v2 TPE2 frame as album artist instead of band") target:self action:@selector(id3v2TPE2AlbumArtistAction:)];
    self.displaySelectionTimeInStatusBarButton = [form addCheckboxWithTitle:_(@"Display selection playback time in status bar") target:self action:@selector(displaySelectionTimeInStatusBarAction:)];

    [form addSeparator];

    if (DdbTrayIconSupported) {
        self.trayIconButton = [form addCheckboxWithTitle:_(@"Show icon in the system tray") target:self action:@selector(trayIconAction:)];
        self.closeToTrayButton = [form addDependentCheckboxWithTitle:_(@"Close to the system tray") target:self action:@selector(closeToTrayAction:)];
        self.closeToTrayButton.toolTip = _(@"Closing the main window hides it, and playback goes on");

        [form addSeparator];
    }

    self.titlebarPlayingTextField = [form addTextFieldWithLabel:_(@"Titlebar text while playing") target:self action:@selector(titlebarPlayingAction:)];
    self.titlebarStoppedTextField = [form addTextFieldWithLabel:_(@"Titlebar text while stopped") target:self action:@selector(titlebarStoppedAction:)];

    [form addSeparator];

    self.showMedialibCoversPopupButton = [form addPopUpButtonWithLabel:_(@"Show album art in media library")
                                                                titles:@[_(@"None"), _(@"Folders"), _(@"Tracks"), _(@"Folders and tracks")]
                                                                target:self
                                                                action:@selector(showMedialibCoversAction:)];

#if ENABLE_NLS
    [form addSeparator];

    // The first item is the language of the system, the others are the entries of the languages array
    NSMutableArray<NSString *> *languageTitles = [NSMutableArray arrayWithObject:_(@"System Default")];
    for (int i = 0; languages[i].code != NULL; i++) {
        [languageTitles addObject:@(languages[i].name)];
    }
    self.languagePopupButton = [form addPopUpButtonWithLabel:_(@"Language") titles:languageTitles target:self action:@selector(languageAction:)];
    self.languagePopupButton.toolTip = _(@"Takes effect after restarting the player");
#endif

    // The GUI plugin selector only makes sense if there's more than one GUI plugin to choose from.
    self.guiPluginNames = [self availableGuiPluginNames];
    if (self.guiPluginNames.count > 1) {
        if (self.languagePopupButton == nil) {
            [form addSeparator];
        }
        self.guiPluginPopupButton = [form addPopUpButtonWithLabel:_(@"GUI plugin") titles:self.guiPluginNames target:self action:@selector(guiPluginAction:)];
        self.guiPluginPopupButton.toolTip = _(@"Takes effect after restarting the player");
    }

    PreferencesPageView *root = [[PreferencesPageView alloc] initWithForm:form tabLabel:_(@"Player")];
    root.identifier = @"GUI_Misc";
    NSTabView *tabView = root.tabView;

    // --- Tab 2: Playlist ---
    NSView *playlistView = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 474, 185)];

    NSButton *mmbDelete = [NSButton checkboxWithTitle:_(@"Close playlist tabs with middle mouse button") target:self action:@selector(mmbDeletePlaylistAction:)];
    mmbDelete.translatesAutoresizingMaskIntoConstraints = NO;
    self.mmbDeletePlaylistButton = mmbDelete;

    NSButton *hideRemove = [NSButton checkboxWithTitle:_(@"Hide \"Delete from Disk\" context menu item") target:self action:@selector(hideRemoveFromDiskAction:)];
    hideRemove.translatesAutoresizingMaskIntoConstraints = NO;
    self.hideRemoveFromDiskButton = hideRemove;

    NSButton *nameFromFolder = [NSButton checkboxWithTitle:_(@"Auto-name playlists when adding a single folder") target:self action:@selector(namePlaylistFromFolderAction:)];
    nameFromFolder.translatesAutoresizingMaskIntoConstraints = NO;
    self.namePlaylistFromFolderButton = nameFromFolder;

    NSBox *separator = [[NSBox alloc] initWithFrame:NSZeroRect];
    separator.translatesAutoresizingMaskIntoConstraints = NO;
    separator.boxType = NSBoxSeparator;

    NSTextField *deleteHeader = [NSTextField labelWithString:_(@"Delete from Disk")];
    deleteHeader.translatesAutoresizingMaskIntoConstraints = NO;
    deleteHeader.font = [NSFont boldSystemFontOfSize:NSFont.systemFontSize];

    NSButton *useBin = [NSButton checkboxWithTitle:_(DdbUseTrashTitle) target:self action:@selector(deleteFromDiskUseBinAction:)];
    useBin.translatesAutoresizingMaskIntoConstraints = NO;
    self.deleteFromDiskUseBinButton = useBin;

    NSButton *confirmDialog = [NSButton checkboxWithTitle:_(@"Display confirmation dialog") target:self action:@selector(deleteFromDiskEnableConfirmationDialogAction:)];
    confirmDialog.translatesAutoresizingMaskIntoConstraints = NO;
    self.deleteFromDiskEnableConfirmationDialogButton = confirmDialog;

    NSButton *skipDeleted = [NSButton checkboxWithTitle:_(@"Skip the currently playing track if it's deleted") target:self action:@selector(deleteFromDiskSkipDeletedTracksAction:)];
    skipDeleted.translatesAutoresizingMaskIntoConstraints = NO;
    self.deleteFromDiskSkipDeletedTracksButton = skipDeleted;

    [playlistView addSubview:mmbDelete];
    [playlistView addSubview:hideRemove];
    [playlistView addSubview:nameFromFolder];
    [playlistView addSubview:separator];
    [playlistView addSubview:deleteHeader];
    [playlistView addSubview:useBin];
    [playlistView addSubview:confirmDialog];
    [playlistView addSubview:skipDeleted];

    [NSLayoutConstraint activateConstraints:@[
        [mmbDelete.topAnchor constraintEqualToAnchor:playlistView.topAnchor constant:4],
        [mmbDelete.leadingAnchor constraintEqualToAnchor:playlistView.leadingAnchor constant:20],
        [mmbDelete.trailingAnchor constraintEqualToAnchor:playlistView.trailingAnchor constant:-20],

        [hideRemove.topAnchor constraintEqualToAnchor:mmbDelete.bottomAnchor constant:6],
        [hideRemove.leadingAnchor constraintEqualToAnchor:mmbDelete.leadingAnchor],
        [hideRemove.trailingAnchor constraintEqualToAnchor:mmbDelete.trailingAnchor],

        [nameFromFolder.topAnchor constraintEqualToAnchor:hideRemove.bottomAnchor constant:6],
        [nameFromFolder.leadingAnchor constraintEqualToAnchor:mmbDelete.leadingAnchor],
        [nameFromFolder.trailingAnchor constraintEqualToAnchor:mmbDelete.trailingAnchor],

        [separator.topAnchor constraintEqualToAnchor:nameFromFolder.bottomAnchor constant:8],
        [separator.leadingAnchor constraintEqualToAnchor:mmbDelete.leadingAnchor],
        [separator.trailingAnchor constraintEqualToAnchor:mmbDelete.trailingAnchor],

        [deleteHeader.topAnchor constraintEqualToAnchor:separator.bottomAnchor constant:8],
        [deleteHeader.leadingAnchor constraintEqualToAnchor:mmbDelete.leadingAnchor],

        [useBin.topAnchor constraintEqualToAnchor:deleteHeader.bottomAnchor constant:8],
        [useBin.leadingAnchor constraintEqualToAnchor:mmbDelete.leadingAnchor],
        [useBin.trailingAnchor constraintEqualToAnchor:mmbDelete.trailingAnchor],

        [confirmDialog.topAnchor constraintEqualToAnchor:useBin.bottomAnchor constant:6],
        [confirmDialog.leadingAnchor constraintEqualToAnchor:mmbDelete.leadingAnchor],
        [confirmDialog.trailingAnchor constraintEqualToAnchor:mmbDelete.trailingAnchor],

        [skipDeleted.topAnchor constraintEqualToAnchor:confirmDialog.bottomAnchor constant:6],
        [skipDeleted.leadingAnchor constraintEqualToAnchor:mmbDelete.leadingAnchor],
        [skipDeleted.trailingAnchor constraintEqualToAnchor:mmbDelete.trailingAnchor],
        [skipDeleted.bottomAnchor constraintLessThanOrEqualToAnchor:playlistView.bottomAnchor constant:-20],
    ]];

    NSTabViewItem *playlistTab = [[NSTabViewItem alloc] initWithIdentifier:@"2"];
    playlistTab.label = _(@"Playlist");
    playlistTab.view = playlistView;
    [tabView addTabViewItem:playlistTab];

    // --- Tab 3: Appearance ---
    NSView *appearanceContainer = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 474, 185)];
    self.appearancePaneContainerView = appearanceContainer;

    NSTabViewItem *appearanceTab = [[NSTabViewItem alloc] initWithIdentifier:@"Appearance"];
    appearanceTab.label = _(@"Appearance");
    appearanceTab.view = appearanceContainer;
    [tabView addTabViewItem:appearanceTab];

    self.view = root;
}

- (void)viewDidLoad {
    [super viewDidLoad];

    // gui/misc -> player
    self.enableShiftJISDetectionButton.state = deadbeef->conf_get_int ("junk.enable_shift_jis_detection", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.enableCP1251DetectionButton.state = deadbeef->conf_get_int ("junk.enable_cp1251_detection", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.enableCP936DetectionButton.state = deadbeef->conf_get_int ("junk.enable_cp936_detection", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.id3v2TPE2AlbumArtistButton.state = deadbeef->conf_get_int ("junk.id3v2_tpe2_album_artist", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.titlebarPlayingTextField.stringValue = conf_get_nsstr ("cocoaui.titlebar_playing", DEFAULT_TITLEBAR_PLAYING_VALUE);
    self.titlebarStoppedTextField.stringValue = conf_get_nsstr ("cocoaui.titlebar_stopped", DEFAULT_TITLEBAR_STOPPED_VALUE);
    self.displaySelectionTimeInStatusBarButton.state = deadbeef->conf_get_int ("cocoaui.statusbar_seltime", 0) ? NSControlStateValueOn : NSControlStateValueOff;

    NSInteger showMedialibCovers = deadbeef->conf_get_int ("cocoaui.show_medialib_covers", 1);
    if (showMedialibCovers < 0 || showMedialibCovers > 3) {
        showMedialibCovers = 1;
    }
    [self.showMedialibCoversPopupButton selectItemAtIndex:showMedialibCovers];

#if ENABLE_NLS
    // The same rule as in main.c: "language", or the settings of gtkui when it doesn't exist
    NSString *language = conf_get_nsstr ("language", "unset");
    if ([language isEqualToString:@"unset"]) {
        language = deadbeef->conf_get_int ("gtkui.override_language", 0) ? conf_get_nsstr ("gtkui.language", "") : @"";
    }
    [self.languagePopupButton selectItemAtIndex:0];
    for (int i = 0; languages[i].code != NULL; i++) {
        if ([language caseInsensitiveCompare:@(languages[i].code)] == NSOrderedSame) {
            [self.languagePopupButton selectItemAtIndex:i + 1];
        }
    }
#endif

    if (self.guiPluginPopupButton != nil) {
        NSString *current = conf_get_nsstr ("gui_plugin", DDB_DEFAULT_GUI_PLUGIN);
        NSUInteger index = [self.guiPluginNames indexOfObject:current];
        if (index != NSNotFound) {
            [self.guiPluginPopupButton selectItemAtIndex:index];
        }
        // else: the core falls back to the first available plugin, which is the first item
    }

    BOOL trayIcon = deadbeef->conf_get_int ("cocoaui.tray_icon", 0) != 0;
    self.trayIconButton.state = trayIcon ? NSControlStateValueOn : NSControlStateValueOff;
    self.closeToTrayButton.state = deadbeef->conf_get_int ("close_send_to_tray", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.closeToTrayButton.enabled = trayIcon;

    // gui/misc -> playlist
    self.mmbDeletePlaylistButton.state = deadbeef->conf_get_int ("cocoaui.mmb_delete_playlist", 1) ? NSControlStateValueOn : NSControlStateValueOff;
    self.hideRemoveFromDiskButton.state = deadbeef->conf_get_int ("cocoaui.hide_remove_from_disk", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.namePlaylistFromFolderButton.state = deadbeef->conf_get_int ("cocoaui.name_playlist_from_folder", 1) ? NSControlStateValueOn : NSControlStateValueOff;

    // delete from disk
    self.deleteFromDiskUseBinButton.state = deadbeef->conf_get_int ("cocoaui.delete_use_bin", 1) ? NSControlStateValueOn : NSControlStateValueOff;
    self.deleteFromDiskEnableConfirmationDialogButton.state = deadbeef->conf_get_int ("cocoaui.delete_files_confirm", 1) ? NSControlStateValueOn : NSControlStateValueOff;
    self.deleteFromDiskSkipDeletedTracksButton.state = deadbeef->conf_get_int ("cocoaui.skip_deleted_tracks", 0) ? NSControlStateValueOn : NSControlStateValueOff;
}

- (IBAction)enableShiftJISDetectionAction:(NSButton *)sender {
    deadbeef->conf_set_int ("junk.enable_shift_jis_detection", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)enableCP1251DetectionAction:(NSButton *)sender {
    deadbeef->conf_set_int ("junk.enable_cp1251_detection", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)enableCP936DetectionAction:(NSButton *)sender {
    deadbeef->conf_set_int ("junk.enable_cp936_detection", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)id3v2TPE2AlbumArtistAction:(NSButton *)sender {
    deadbeef->conf_set_int ("junk.id3v2_tpe2_album_artist", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)titlebarPlayingAction:(NSTextField *)sender {
    conf_set_nsstr ("cocoaui.titlebar_playing", sender.stringValue);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)titlebarStoppedAction:(NSTextField *)sender {
    conf_set_nsstr ("cocoaui.titlebar_stopped", sender.stringValue);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)displaySelectionTimeInStatusBarAction:(NSButton *)sender {
    deadbeef->conf_set_int ("cocoaui.statusbar_seltime", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)showMedialibCoversAction:(NSPopUpButton *)sender {
    deadbeef->conf_set_int ("cocoaui.show_medialib_covers", (int)sender.indexOfSelectedItem);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

#if ENABLE_NLS
- (void)languageAction:(NSPopUpButton *)sender {
    NSInteger index = sender.indexOfSelectedItem;
    deadbeef->conf_set_str ("language", index > 0 ? languages[index - 1].code : "");
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}
#endif

- (IBAction)guiPluginAction:(NSPopUpButton *)sender {
    NSInteger index = sender.indexOfSelectedItem;
    if (index < 0 || index >= (NSInteger)self.guiPluginNames.count) {
        return;
    }
    conf_set_nsstr ("gui_plugin", self.guiPluginNames[index]);
}

- (void)trayIconAction:(NSButton *)sender {
    BOOL trayIcon = sender.state == NSControlStateValueOn;
    self.closeToTrayButton.enabled = trayIcon;
    deadbeef->conf_set_int ("cocoaui.tray_icon", trayIcon);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (void)closeToTrayAction:(NSButton *)sender {
    deadbeef->conf_set_int ("close_send_to_tray", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)mmbDeletePlaylistAction:(NSButton *)sender {
    deadbeef->conf_set_int ("cocoaui.mmb_delete_playlist", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)hideRemoveFromDiskAction:(NSButton *)sender {
    deadbeef->conf_set_int ("cocoaui.hide_remove_from_disk", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)namePlaylistFromFolderAction:(NSButton *)sender {
    deadbeef->conf_set_int ("cocoaui.name_playlist_from_folder", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)deleteFromDiskUseBinAction:(NSButton *)sender {
    deadbeef->conf_set_int ("cocoaui.delete_use_bin", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)deleteFromDiskEnableConfirmationDialogAction:(NSButton *)sender {
    deadbeef->conf_set_int ("cocoaui.delete_files_confirm", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)deleteFromDiskSkipDeletedTracksAction:(NSButton *)sender {
    deadbeef->conf_set_int ("cocoaui.skip_deleted_tracks", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

@end
