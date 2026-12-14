//
//  PlaybackPreferencesViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/23/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "DdbShared.h"
#import "PlaybackPreferencesViewController.h"
#include <deadbeef/deadbeef.h>

extern DB_functions_t *deadbeef;

@interface PlaybackPreferencesViewController ()

// ReplayGain
@property (weak) IBOutlet NSPopUpButton *rgSourceModePopupButton;
@property (weak) IBOutlet NSPopUpButton *rgProcessingPopupButton;
@property (weak) IBOutlet NSSlider *rgPreampWithRgSlider;
@property (weak) IBOutlet NSTextField *rgPreampWithRgLabel;
@property (weak) IBOutlet NSSlider *rgPreampWithoutRgSlider;
@property (weak) IBOutlet NSTextField *rgPreampWithoutRgLabel;

// Other settings
// 0: default playlist, 1: new playlist for each open operation
@property (weak) IBOutlet NSPopUpButton *cliIncomingPlaylistPopupButton;
@property (weak) IBOutlet NSButton *cliAddToSpecificPlaylistButton;
@property (weak) IBOutlet NSTextField *cliSpecificPlaylistTextField;
@property (weak) IBOutlet NSButton *enqueueIncomingFilesButton;
@property (weak) IBOutlet NSButton *resumeLastSessionButton;
@property (weak) IBOutlet NSButton *alwaysResumeSessionPausedButton;
@property (weak) IBOutlet NSButton *ignoreArchivesButton;
@property (weak) IBOutlet NSButton *stopAfterCurrentResetButton;
@property (weak) IBOutlet NSButton *stopAfterCurrentAlbumResetButton;

@property (weak) IBOutlet NSSlider *visBufferSlider;
@property (weak) IBOutlet NSTextField *visBufferValue;

@end

@implementation PlaybackPreferencesViewController

- (void)viewDidLoad {
    [super viewDidLoad];

    // ReplayGain
    [self.rgSourceModePopupButton selectItemAtIndex:deadbeef->conf_get_int ("replaygain.source_mode", 0)];

    NSUInteger processing_idx = 0;
    ddb_rg_processing_t processing_flags = deadbeef->conf_get_int ("replaygain.processing_flags", 0);
    if (processing_flags == DDB_RG_PROCESSING_GAIN) {
        processing_idx = 1;
    }
    else if (processing_flags == (DDB_RG_PROCESSING_GAIN|DDB_RG_PROCESSING_PREVENT_CLIPPING)) {
        processing_idx = 2;
    }
    else if (processing_flags == DDB_RG_PROCESSING_PREVENT_CLIPPING) {
        processing_idx = 3;
    }
    [self.rgProcessingPopupButton selectItemAtIndex:processing_idx];

    self.rgPreampWithRgSlider.floatValue = deadbeef->conf_get_float ("replaygain.preamp_with_rg", 0);
    self.rgPreampWithoutRgSlider.floatValue = deadbeef->conf_get_float ("replaygain.preamp_without_rg", 0);
    [self updateRGLabels];

    // Other settings
    NSString *incomingPlaylist = conf_get_nsstr ("cli_incoming_playlist", "default");
    [self.cliIncomingPlaylistPopupButton selectItemAtIndex:[incomingPlaylist isEqualToString:@"new"] ? 1 : 0];
    self.cliAddToSpecificPlaylistButton.state = deadbeef->conf_get_int ("cli_add_to_specific_playlist", 1) ? NSControlStateValueOn : NSControlStateValueOff;
    self.cliSpecificPlaylistTextField.stringValue = conf_get_nsstr ("cli_add_playlist_name", "Default");
    [self updateCliSpecificPlaylistEnabled];

    self.enqueueIncomingFilesButton.state = deadbeef->conf_get_int ("cli_enqueue_incoming_files", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.resumeLastSessionButton.state = deadbeef->conf_get_int ("resume_last_session", 1) ? NSControlStateValueOn : NSControlStateValueOff;
    self.alwaysResumeSessionPausedButton.state = deadbeef->conf_get_int ("resume_always_paused", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.ignoreArchivesButton.state = deadbeef->conf_get_int ("ignore_archives", 1) ? NSControlStateValueOn : NSControlStateValueOff;
    self.stopAfterCurrentResetButton.state = deadbeef->conf_get_int ("playlist.stop_after_current_reset", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.stopAfterCurrentAlbumResetButton.state = deadbeef->conf_get_int ("playlist.stop_after_album_reset", 0) ? NSControlStateValueOn : NSControlStateValueOff;

    int value = deadbeef->conf_get_int ("playback.vis_buffer", 1000);
    self.visBufferSlider.intValue = value;
    self.visBufferValue.stringValue = [NSString stringWithFormat:@"%d ms", value];
}

#pragma mark - ReplayGain

- (void)updateRGLabels {
    float value = self.rgPreampWithRgSlider.floatValue;
    self.rgPreampWithRgLabel.stringValue = [NSString stringWithFormat:@"%s%0.2fdB", value >= 0 ? "+" : "", value];

    value = self.rgPreampWithoutRgSlider.floatValue;
    self.rgPreampWithoutRgLabel.stringValue = [NSString stringWithFormat:@"%s%0.2fdB", value >= 0 ? "+" : "", value];
}

- (IBAction)rgPreampWithRgAction:(NSSlider *)sender {
    deadbeef->conf_set_float ("replaygain.preamp_with_rg", sender.floatValue);
    [self updateRGLabels];
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)rgPreampWithoutRgAction:(NSSlider *)sender {
    deadbeef->conf_set_float ("replaygain.preamp_without_rg", sender.floatValue);
    [self updateRGLabels];
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)rgSourceModeAction:(NSPopUpButton *)sender {
    deadbeef->conf_set_int ("replaygain.source_mode", (int)sender.indexOfSelectedItem);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)rgProcessingAction:(NSPopUpButton *)sender {
    NSInteger idx = sender.indexOfSelectedItem;
    uint32_t flags = 0;
    if (idx == 1) {
        flags = DDB_RG_PROCESSING_GAIN;
    }
    else if (idx == 2) {
        flags = DDB_RG_PROCESSING_GAIN | DDB_RG_PROCESSING_PREVENT_CLIPPING;
    }
    else if (idx == 3) {
        flags = DDB_RG_PROCESSING_PREVENT_CLIPPING;
    }

    deadbeef->conf_set_int ("replaygain.processing_flags", flags);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

#pragma mark - Other settings

- (void)updateCliSpecificPlaylistEnabled {
    BOOL enabled = (self.cliIncomingPlaylistPopupButton.indexOfSelectedItem == 0);
    self.cliAddToSpecificPlaylistButton.enabled = enabled;
    self.cliSpecificPlaylistTextField.enabled = enabled;
}

- (IBAction)cliIncomingPlaylistAction:(NSPopUpButton *)sender {
    conf_set_nsstr ("cli_incoming_playlist", sender.indexOfSelectedItem == 1 ? @"new" : @"default");
    [self updateCliSpecificPlaylistEnabled];
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)cliAddToSpecificPlaylistAction:(NSButton *)sender {
    deadbeef->conf_set_int ("cli_add_to_specific_playlist", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)cliSpecificPlaylistAction:(NSTextField *)sender {
    conf_set_nsstr ("cli_add_playlist_name", sender.stringValue);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)enqueueIncomingFilesAction:(NSButton *)sender {
    deadbeef->conf_set_int ("cli_enqueue_incoming_files", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)ignoreArchivesAction:(NSButton *)sender {
    deadbeef->conf_set_int ("ignore_archives", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)resumeLastSessionAction:(NSButton *)sender {
    deadbeef->conf_set_int ("resume_last_session", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)alwaysResumeSessionPausedAction:(NSButton *)sender {
    deadbeef->conf_set_int ("resume_always_paused", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)stopAfterCurrentResetAction:(NSButton *)sender {
    deadbeef->conf_set_int ("playlist.stop_after_current_reset", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)stopAfterCurrentAlbumResetAction:(NSButton *)sender {
    deadbeef->conf_set_int ("playlist.stop_after_album_reset", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)visBufferSliderAction:(NSSlider *)sender {
    self.visBufferValue.stringValue = [NSString stringWithFormat:@"%d ms", sender.intValue];
    deadbeef->conf_set_int ("playback.vis_buffer", sender.intValue);
    deadbeef->sendmessage(DB_EV_CONFIGCHANGED, 0, 0, 0);
}


@end
