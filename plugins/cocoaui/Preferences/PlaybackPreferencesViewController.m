//
//  PlaybackPreferencesViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/23/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "DdbShared.h"
#import "Localization.h"
#import "PlaybackPreferencesViewController.h"
#import "PreferencesFormView.h"
#import "PreferencesPageView.h"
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

- (NSString *)textForPreamp:(float)value {
    return [NSString stringWithFormat:@"%s%0.2f dB", value >= 0 ? "+" : "", value];
}

- (NSString *)textForVisBuffer:(int)value {
    return [NSString stringWithFormat:@"%d ms", value];
}

- (NSSlider *)preampSliderWithAction:(SEL)action {
    NSSlider *slider = [NSSlider sliderWithValue:0 minValue:-12 maxValue:12 target:self action:action];
    slider.continuous = YES;
    slider.numberOfTickMarks = 25;
    slider.tickMarkPosition = NSTickMarkPositionBelow;
    return slider;
}

- (void)loadView {
    PreferencesFormView *form = [PreferencesFormView new];

    // All sliders end at the same edge
    NSArray<NSString *> *widestValues = @[[self textForPreamp:-12], [self textForPreamp:12], [self textForVisBuffer:1000]];

    // ReplayGain
    [form addHeaderWithTitle:_(@"ReplayGain")];

    self.rgSourceModePopupButton = [form addPopUpButtonWithLabel:_(@"Source mode")
                                                          titles:@[_(@"By playback order"), _(@"Track"), _(@"Album")]
                                                          target:self
                                                          action:@selector(rgSourceModeAction:)];

    self.rgProcessingPopupButton = [form addPopUpButtonWithLabel:_(@"Processing")
                                                          titles:@[
                                                              _(@"None"),
                                                              _(@"Apply gain"),
                                                              _(@"Apply gain and prevent clipping according to peak"),
                                                              _(@"Only prevent clipping"),
                                                          ]
                                                          target:self
                                                          action:@selector(rgProcessingAction:)];

    NSSlider *preampWithSlider = [self preampSliderWithAction:@selector(rgPreampWithRgAction:)];
    self.rgPreampWithRgLabel = [form addSlider:preampWithSlider label:_(@"Preamp with RG info") widestValues:widestValues];
    self.rgPreampWithRgSlider = preampWithSlider;

    NSSlider *preampWithoutSlider = [self preampSliderWithAction:@selector(rgPreampWithoutRgAction:)];
    self.rgPreampWithoutRgLabel = [form addSlider:preampWithoutSlider label:_(@"Preamp without RG info") widestValues:widestValues];
    self.rgPreampWithoutRgSlider = preampWithoutSlider;

    [form addSeparator];

    // Incoming files
    self.cliIncomingPlaylistPopupButton = [form addPopUpButtonWithLabel:_(@"Incoming files playlist")
                                                                 titles:@[
                                                                     _(@"Default playlist specified below"),
                                                                     _(@"Create new playlist each time"),
                                                                 ]
                                                                 target:self
                                                                 action:@selector(cliIncomingPlaylistAction:)];
    self.cliAddToSpecificPlaylistButton = [form addCheckboxWithTitle:_(@"Default playlist name") target:self action:@selector(cliAddToSpecificPlaylistAction:)];
    self.cliSpecificPlaylistTextField = [form addTextFieldWithLabel:nil target:self action:@selector(cliSpecificPlaylistAction:)];
    self.enqueueIncomingFilesButton = [form addCheckboxWithTitle:_(@"Enqueue incoming files by default") target:self action:@selector(enqueueIncomingFilesAction:)];

    [form addSeparator];

    // Session & playback
    self.resumeLastSessionButton = [form addCheckboxWithTitle:_(@"Resume previous session on startup") target:self action:@selector(resumeLastSessionAction:)];
    self.alwaysResumeSessionPausedButton = [form addCheckboxWithTitle:_(@"Always resume session in paused state") target:self action:@selector(alwaysResumeSessionPausedAction:)];
    self.ignoreArchivesButton = [form addCheckboxWithTitle:_(@"Don't add from archives when adding folders") target:self action:@selector(ignoreArchivesAction:)];
    self.stopAfterCurrentResetButton = [form addCheckboxWithTitle:_(@"\"Stop After Current Track\" option will switch off after triggering") target:self action:@selector(stopAfterCurrentResetAction:)];
    self.stopAfterCurrentAlbumResetButton = [form addCheckboxWithTitle:_(@"\"Stop After Current Album\" option will switch off after triggering") target:self action:@selector(stopAfterCurrentAlbumResetAction:)];

    [form addSeparator];

    // Visualization buffer
    NSSlider *visSlider = [NSSlider sliderWithValue:100 minValue:100 maxValue:1000 target:self action:@selector(visBufferSliderAction:)];
    visSlider.continuous = YES;
    visSlider.numberOfTickMarks = 10;
    visSlider.tickMarkPosition = NSTickMarkPositionBelow;
    self.visBufferValue = [form addSlider:visSlider label:_(@"Visualization buffer size") widestValues:widestValues];
    self.visBufferSlider = visSlider;

    self.view = [[PreferencesPageView alloc] initWithForm:form];
    self.view.identifier = @"Playback";
}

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
    self.cliSpecificPlaylistTextField.stringValue = conf_get_nsstr ("cli_add_playlist_name", _("Default"));
    [self updateCliSpecificPlaylistEnabled];

    self.enqueueIncomingFilesButton.state = deadbeef->conf_get_int ("cli_enqueue_incoming_files", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.resumeLastSessionButton.state = deadbeef->conf_get_int ("resume_last_session", 1) ? NSControlStateValueOn : NSControlStateValueOff;
    self.alwaysResumeSessionPausedButton.state = deadbeef->conf_get_int ("resume_always_paused", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.ignoreArchivesButton.state = deadbeef->conf_get_int ("ignore_archives", 1) ? NSControlStateValueOn : NSControlStateValueOff;
    self.stopAfterCurrentResetButton.state = deadbeef->conf_get_int ("playlist.stop_after_current_reset", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.stopAfterCurrentAlbumResetButton.state = deadbeef->conf_get_int ("playlist.stop_after_album_reset", 0) ? NSControlStateValueOn : NSControlStateValueOff;

    int value = deadbeef->conf_get_int ("playback.vis_buffer", 1000);
    self.visBufferSlider.intValue = value;
    self.visBufferValue.stringValue = [self textForVisBuffer:value];
}

#pragma mark - ReplayGain

- (void)updateRGLabels {
    self.rgPreampWithRgLabel.stringValue = [self textForPreamp:self.rgPreampWithRgSlider.floatValue];
    self.rgPreampWithoutRgLabel.stringValue = [self textForPreamp:self.rgPreampWithoutRgSlider.floatValue];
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
    self.visBufferValue.stringValue = [self textForVisBuffer:sender.intValue];
    deadbeef->conf_set_int ("playback.vis_buffer", sender.intValue);
    deadbeef->sendmessage(DB_EV_CONFIGCHANGED, 0, 0, 0);
}


@end
