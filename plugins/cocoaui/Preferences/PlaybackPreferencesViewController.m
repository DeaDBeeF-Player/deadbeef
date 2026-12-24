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

- (void)loadView {
    NSView *root = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 520, 405)];
    root.identifier = @"Playback";

    // ReplayGain section
    NSTextField *rgHeader = [NSTextField labelWithString:_(@"ReplayGain")];
    rgHeader.translatesAutoresizingMaskIntoConstraints = NO;
    rgHeader.font = [NSFont boldSystemFontOfSize:NSFont.systemFontSize];

    NSTextField *rgSourceLabel = [NSTextField labelWithString:_(@"Source mode:")];
    rgSourceLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [rgSourceLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSPopUpButton *rgSourcePopup = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    rgSourcePopup.translatesAutoresizingMaskIntoConstraints = NO;
    [rgSourcePopup addItemsWithTitles:@[_(@"By playback order"), _(@"Track"), _(@"Album")]];
    rgSourcePopup.target = self;
    rgSourcePopup.action = @selector(rgSourceModeAction:);
    self.rgSourceModePopupButton = rgSourcePopup;

    NSTextField *rgProcessingLabel = [NSTextField labelWithString:_(@"Processing:")];
    rgProcessingLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [rgProcessingLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSPopUpButton *rgProcessingPopup = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    rgProcessingPopup.translatesAutoresizingMaskIntoConstraints = NO;
    [rgProcessingPopup addItemsWithTitles:@[
        _(@"None"),
        _(@"Apply gain"),
        _(@"Apply gain and prevent clipping according to peak"),
        _(@"Only prevent clipping"),
    ]];
    rgProcessingPopup.target = self;
    rgProcessingPopup.action = @selector(rgProcessingAction:);
    self.rgProcessingPopupButton = rgProcessingPopup;

    NSTextField *preampWithLabel = [NSTextField labelWithString:_(@"Preamp with RG info:")];
    preampWithLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [preampWithLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSSlider *preampWithSlider = [NSSlider sliderWithValue:0 minValue:-12 maxValue:12 target:self action:@selector(rgPreampWithRgAction:)];
    preampWithSlider.translatesAutoresizingMaskIntoConstraints = NO;
    preampWithSlider.continuous = YES;
    preampWithSlider.numberOfTickMarks = 25;
    preampWithSlider.tickMarkPosition = NSTickMarkPositionBelow;
    self.rgPreampWithRgSlider = preampWithSlider;

    NSTextField *preampWithValue = [NSTextField labelWithString:@"+0dB"];
    preampWithValue.translatesAutoresizingMaskIntoConstraints = NO;
    preampWithValue.font = [NSFont labelFontOfSize:11];
    [preampWithValue setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];
    self.rgPreampWithRgLabel = preampWithValue;

    NSTextField *preampWithoutLabel = [NSTextField labelWithString:_(@"Preamp without RG info:")];
    preampWithoutLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [preampWithoutLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSSlider *preampWithoutSlider = [NSSlider sliderWithValue:0 minValue:-12 maxValue:12 target:self action:@selector(rgPreampWithoutRgAction:)];
    preampWithoutSlider.translatesAutoresizingMaskIntoConstraints = NO;
    preampWithoutSlider.continuous = YES;
    preampWithoutSlider.numberOfTickMarks = 25;
    preampWithoutSlider.tickMarkPosition = NSTickMarkPositionBelow;
    self.rgPreampWithoutRgSlider = preampWithoutSlider;

    NSTextField *preampWithoutValue = [NSTextField labelWithString:@"+0dB"];
    preampWithoutValue.translatesAutoresizingMaskIntoConstraints = NO;
    preampWithoutValue.font = [NSFont labelFontOfSize:11];
    [preampWithoutValue setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];
    self.rgPreampWithoutRgLabel = preampWithoutValue;

    NSBox *sep1 = [[NSBox alloc] initWithFrame:NSZeroRect];
    sep1.translatesAutoresizingMaskIntoConstraints = NO;
    sep1.boxType = NSBoxSeparator;

    // Incoming files section
    NSTextField *incomingLabel = [NSTextField labelWithString:_(@"Incoming files playlist:")];
    incomingLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [incomingLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSPopUpButton *incomingPopup = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    incomingPopup.translatesAutoresizingMaskIntoConstraints = NO;
    [incomingPopup addItemsWithTitles:@[
        _(@"Default playlist specified below"),
        _(@"Create new playlist each time"),
    ]];
    incomingPopup.target = self;
    incomingPopup.action = @selector(cliIncomingPlaylistAction:);
    self.cliIncomingPlaylistPopupButton = incomingPopup;

    NSButton *defaultPlaylistButton = [NSButton checkboxWithTitle:_(@"Default playlist name:") target:self action:@selector(cliAddToSpecificPlaylistAction:)];
    defaultPlaylistButton.translatesAutoresizingMaskIntoConstraints = NO;
    [defaultPlaylistButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];
    self.cliAddToSpecificPlaylistButton = defaultPlaylistButton;

    NSTextField *defaultPlaylistField = [NSTextField textFieldWithString:@""];
    defaultPlaylistField.translatesAutoresizingMaskIntoConstraints = NO;
    defaultPlaylistField.target = self;
    defaultPlaylistField.action = @selector(cliSpecificPlaylistAction:);
    self.cliSpecificPlaylistTextField = defaultPlaylistField;

    NSButton *enqueueButton = [NSButton checkboxWithTitle:_(@"Enqueue incoming files by default") target:self action:@selector(enqueueIncomingFilesAction:)];
    enqueueButton.translatesAutoresizingMaskIntoConstraints = NO;
    self.enqueueIncomingFilesButton = enqueueButton;

    NSBox *sep2 = [[NSBox alloc] initWithFrame:NSZeroRect];
    sep2.translatesAutoresizingMaskIntoConstraints = NO;
    sep2.boxType = NSBoxSeparator;

    // Session & playback checkboxes
    NSButton *resumeButton = [NSButton checkboxWithTitle:_(@"Resume previous session on startup") target:self action:@selector(resumeLastSessionAction:)];
    resumeButton.translatesAutoresizingMaskIntoConstraints = NO;
    self.resumeLastSessionButton = resumeButton;

    NSButton *resumePausedButton = [NSButton checkboxWithTitle:_(@"Always resume session in paused state") target:self action:@selector(alwaysResumeSessionPausedAction:)];
    resumePausedButton.translatesAutoresizingMaskIntoConstraints = NO;
    self.alwaysResumeSessionPausedButton = resumePausedButton;

    NSButton *ignoreArchivesButton = [NSButton checkboxWithTitle:_(@"Don't add from archives when adding folders") target:self action:@selector(ignoreArchivesAction:)];
    ignoreArchivesButton.translatesAutoresizingMaskIntoConstraints = NO;
    self.ignoreArchivesButton = ignoreArchivesButton;

    NSButton *stopCurrentButton = [NSButton checkboxWithTitle:_(@"\"Stop After Current Track\" option will switch off after triggering") target:self action:@selector(stopAfterCurrentResetAction:)];
    stopCurrentButton.translatesAutoresizingMaskIntoConstraints = NO;
    self.stopAfterCurrentResetButton = stopCurrentButton;

    NSButton *stopAlbumButton = [NSButton checkboxWithTitle:_(@"\"Stop After Current Album\" option will switch off after triggering") target:self action:@selector(stopAfterCurrentAlbumResetAction:)];
    stopAlbumButton.translatesAutoresizingMaskIntoConstraints = NO;
    self.stopAfterCurrentAlbumResetButton = stopAlbumButton;

    NSBox *sep3 = [[NSBox alloc] initWithFrame:NSZeroRect];
    sep3.translatesAutoresizingMaskIntoConstraints = NO;
    sep3.boxType = NSBoxSeparator;

    // Visualization buffer
    NSTextField *visLabel = [NSTextField labelWithString:_(@"Visualization buffer size:")];
    visLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [visLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSSlider *visSlider = [NSSlider sliderWithValue:100 minValue:100 maxValue:1000 target:self action:@selector(visBufferSliderAction:)];
    visSlider.translatesAutoresizingMaskIntoConstraints = NO;
    visSlider.continuous = YES;
    visSlider.numberOfTickMarks = 10;
    visSlider.tickMarkPosition = NSTickMarkPositionAbove;
    self.visBufferSlider = visSlider;

    NSTextField *visValue = [NSTextField labelWithString:@""];
    visValue.translatesAutoresizingMaskIntoConstraints = NO;
    visValue.alignment = NSTextAlignmentRight;
    visValue.placeholderString = @"100ms";
    [visValue setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];
    self.visBufferValue = visValue;

    for (NSView *v in @[
        rgHeader, rgSourceLabel, rgSourcePopup, rgProcessingLabel, rgProcessingPopup,
        preampWithLabel, preampWithSlider, preampWithValue,
        preampWithoutLabel, preampWithoutSlider, preampWithoutValue,
        sep1, incomingLabel, incomingPopup, defaultPlaylistButton, defaultPlaylistField, enqueueButton,
        sep2, resumeButton, resumePausedButton, ignoreArchivesButton, stopCurrentButton, stopAlbumButton,
        sep3, visLabel, visSlider, visValue
    ]) {
        [root addSubview:v];
    }

    [NSLayoutConstraint activateConstraints:@[
        [rgHeader.topAnchor constraintEqualToAnchor:root.topAnchor constant:20],
        [rgHeader.leadingAnchor constraintEqualToAnchor:root.leadingAnchor constant:20],

        [rgSourcePopup.topAnchor constraintEqualToAnchor:rgHeader.bottomAnchor constant:8],
        [rgSourceLabel.leadingAnchor constraintEqualToAnchor:rgHeader.leadingAnchor constant:16],
        [rgSourceLabel.firstBaselineAnchor constraintEqualToAnchor:rgSourcePopup.firstBaselineAnchor],
        [rgSourcePopup.leadingAnchor constraintEqualToAnchor:rgSourceLabel.trailingAnchor constant:8],
        [rgSourcePopup.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-20],

        [rgProcessingPopup.topAnchor constraintEqualToAnchor:rgSourcePopup.bottomAnchor constant:7],
        [rgProcessingLabel.leadingAnchor constraintEqualToAnchor:rgSourceLabel.leadingAnchor],
        [rgProcessingLabel.firstBaselineAnchor constraintEqualToAnchor:rgProcessingPopup.firstBaselineAnchor],
        [rgProcessingPopup.leadingAnchor constraintEqualToAnchor:rgProcessingLabel.trailingAnchor constant:8],
        [rgProcessingPopup.trailingAnchor constraintEqualToAnchor:rgSourcePopup.trailingAnchor],

        [preampWithSlider.topAnchor constraintEqualToAnchor:rgProcessingPopup.bottomAnchor constant:8],
        [preampWithLabel.leadingAnchor constraintEqualToAnchor:rgProcessingLabel.leadingAnchor],
        [preampWithLabel.trailingAnchor constraintEqualToAnchor:preampWithoutLabel.trailingAnchor],
        [preampWithLabel.firstBaselineAnchor constraintEqualToAnchor:preampWithSlider.firstBaselineAnchor],
        [preampWithValue.leadingAnchor constraintEqualToAnchor:preampWithSlider.trailingAnchor constant:2],
        [preampWithValue.trailingAnchor constraintEqualToAnchor:rgSourcePopup.trailingAnchor],
        [preampWithValue.firstBaselineAnchor constraintEqualToAnchor:preampWithSlider.firstBaselineAnchor],

        [preampWithoutSlider.topAnchor constraintEqualToAnchor:preampWithSlider.bottomAnchor constant:8],
        [preampWithoutLabel.leadingAnchor constraintEqualToAnchor:preampWithLabel.leadingAnchor],
        [preampWithoutLabel.firstBaselineAnchor constraintEqualToAnchor:preampWithoutSlider.firstBaselineAnchor],
        [preampWithoutSlider.leadingAnchor constraintEqualToAnchor:preampWithoutLabel.trailingAnchor constant:8],
        [preampWithoutSlider.leadingAnchor constraintEqualToAnchor:preampWithSlider.leadingAnchor],
        [preampWithoutValue.leadingAnchor constraintEqualToAnchor:preampWithoutSlider.trailingAnchor constant:2],
        [preampWithoutValue.trailingAnchor constraintEqualToAnchor:rgSourcePopup.trailingAnchor],
        [preampWithoutValue.firstBaselineAnchor constraintEqualToAnchor:preampWithoutSlider.firstBaselineAnchor],

        [sep1.topAnchor constraintEqualToAnchor:preampWithoutSlider.bottomAnchor constant:8],
        [sep1.leadingAnchor constraintEqualToAnchor:root.leadingAnchor constant:8],
        [sep1.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-8],

        [incomingPopup.topAnchor constraintEqualToAnchor:sep1.bottomAnchor constant:8],
        [incomingLabel.leadingAnchor constraintEqualToAnchor:rgHeader.leadingAnchor],
        [incomingLabel.firstBaselineAnchor constraintEqualToAnchor:incomingPopup.firstBaselineAnchor],
        [incomingPopup.leadingAnchor constraintEqualToAnchor:incomingLabel.trailingAnchor constant:8],
        [incomingPopup.trailingAnchor constraintEqualToAnchor:rgSourcePopup.trailingAnchor],

        [defaultPlaylistField.topAnchor constraintEqualToAnchor:incomingPopup.bottomAnchor constant:8],
        [defaultPlaylistButton.leadingAnchor constraintEqualToAnchor:rgHeader.leadingAnchor],
        [defaultPlaylistButton.firstBaselineAnchor constraintEqualToAnchor:defaultPlaylistField.firstBaselineAnchor],
        [defaultPlaylistField.leadingAnchor constraintEqualToAnchor:defaultPlaylistButton.trailingAnchor constant:8],
        [defaultPlaylistField.trailingAnchor constraintEqualToAnchor:rgSourcePopup.trailingAnchor],

        [enqueueButton.topAnchor constraintEqualToAnchor:defaultPlaylistField.bottomAnchor constant:8],
        [enqueueButton.leadingAnchor constraintEqualToAnchor:rgHeader.leadingAnchor],
        [enqueueButton.trailingAnchor constraintEqualToAnchor:rgSourcePopup.trailingAnchor],

        [sep2.topAnchor constraintEqualToAnchor:enqueueButton.bottomAnchor constant:8],
        [sep2.leadingAnchor constraintEqualToAnchor:sep1.leadingAnchor],
        [sep2.trailingAnchor constraintEqualToAnchor:sep1.trailingAnchor],

        [resumeButton.topAnchor constraintEqualToAnchor:sep2.bottomAnchor constant:8],
        [resumeButton.leadingAnchor constraintEqualToAnchor:rgHeader.leadingAnchor],
        [resumeButton.trailingAnchor constraintEqualToAnchor:rgSourcePopup.trailingAnchor],

        [resumePausedButton.topAnchor constraintEqualToAnchor:resumeButton.bottomAnchor constant:11],
        [resumePausedButton.leadingAnchor constraintEqualToAnchor:rgHeader.leadingAnchor],
        [resumePausedButton.trailingAnchor constraintEqualToAnchor:rgSourcePopup.trailingAnchor],

        [ignoreArchivesButton.topAnchor constraintEqualToAnchor:resumePausedButton.bottomAnchor constant:11],
        [ignoreArchivesButton.leadingAnchor constraintEqualToAnchor:rgHeader.leadingAnchor],
        [ignoreArchivesButton.trailingAnchor constraintEqualToAnchor:rgSourcePopup.trailingAnchor],

        [stopCurrentButton.topAnchor constraintEqualToAnchor:ignoreArchivesButton.bottomAnchor constant:11],
        [stopCurrentButton.leadingAnchor constraintEqualToAnchor:rgHeader.leadingAnchor],
        [stopCurrentButton.trailingAnchor constraintEqualToAnchor:rgSourcePopup.trailingAnchor],

        [stopAlbumButton.topAnchor constraintEqualToAnchor:stopCurrentButton.bottomAnchor constant:11],
        [stopAlbumButton.leadingAnchor constraintEqualToAnchor:rgHeader.leadingAnchor],
        [stopAlbumButton.trailingAnchor constraintEqualToAnchor:rgSourcePopup.trailingAnchor],

        [sep3.topAnchor constraintEqualToAnchor:stopAlbumButton.bottomAnchor constant:8],
        [sep3.leadingAnchor constraintEqualToAnchor:sep1.leadingAnchor],
        [sep3.trailingAnchor constraintEqualToAnchor:sep1.trailingAnchor],

        [visSlider.topAnchor constraintEqualToAnchor:sep3.bottomAnchor constant:8],
        [visLabel.leadingAnchor constraintEqualToAnchor:rgHeader.leadingAnchor],
        [visLabel.firstBaselineAnchor constraintEqualToAnchor:visSlider.firstBaselineAnchor],
        [visSlider.leadingAnchor constraintEqualToAnchor:visLabel.trailingAnchor constant:8],
        [visValue.leadingAnchor constraintEqualToAnchor:visSlider.trailingAnchor constant:8],
        [visValue.trailingAnchor constraintEqualToAnchor:rgSourcePopup.trailingAnchor],
        [visValue.firstBaselineAnchor constraintEqualToAnchor:visSlider.firstBaselineAnchor],
        [visValue.widthAnchor constraintGreaterThanOrEqualToConstant:70],
        [visSlider.bottomAnchor constraintEqualToAnchor:root.bottomAnchor constant:-20],
    ]];

    self.view = root;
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
