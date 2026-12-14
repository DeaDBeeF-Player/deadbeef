//
//  GuiPreferencesWindowController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/26/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "DdbShared.h"
#import "GuiPreferencesWindowController.h"
#include <deadbeef/deadbeef.h>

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

// GUI Playlist controls
@property (weak) IBOutlet NSButton *mmbDeletePlaylistButton;
@property (weak) IBOutlet NSButton *hideRemoveFromDiskButton;
@property (weak) IBOutlet NSButton *namePlaylistFromFolderButton;

// Delete from Disk controls
@property (weak) IBOutlet NSButton *deleteFromDiskUseBinButton;
@property (weak) IBOutlet NSButton *deleteFromDiskEnableConfirmationDialogButton;
@property (weak) IBOutlet NSButton *deleteFromDiskSkipDeletedTracksButton;

@end

@implementation GuiPreferencesWindowController

- (void)viewDidLoad {
    [super viewDidLoad];

    // gui/misc -> player
    self.enableShiftJISDetectionButton.state = deadbeef->conf_get_int ("junk.enable_shift_jis_detection", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.enableCP1251DetectionButton.state = deadbeef->conf_get_int ("junk.enable_cp1251_detection", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.enableCP936DetectionButton.state = deadbeef->conf_get_int ("junk.enable_cp936_detection", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.id3v2TPE2AlbumArtistButton.state = deadbeef->conf_get_int ("junk.id3v2_tpe2_album_artist", 1) ? NSControlStateValueOn : NSControlStateValueOff;
    self.titlebarPlayingTextField.stringValue = conf_get_nsstr ("cocoaui.titlebar_playing", DEFAULT_TITLEBAR_PLAYING_VALUE);
    self.titlebarStoppedTextField.stringValue = conf_get_nsstr ("cocoaui.titlebar_stopped", DEFAULT_TITLEBAR_STOPPED_VALUE);
    self.displaySelectionTimeInStatusBarButton.state = deadbeef->conf_get_int ("cocoaui.statusbar_seltime", 0) ? NSControlStateValueOn : NSControlStateValueOff;

    NSInteger showMedialibCovers = deadbeef->conf_get_int ("cocoaui.show_medialib_covers", 1);
    if (showMedialibCovers < 0 || showMedialibCovers > 3) {
        showMedialibCovers = 1;
    }
    [self.showMedialibCoversPopupButton selectItemAtIndex:showMedialibCovers];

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
