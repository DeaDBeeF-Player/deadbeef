//
//  SoundPreferencesViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/25/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "DdbShared.h"
#import "Localization.h"
#import "SoundPreferencesViewController.h"
#include <deadbeef/deadbeef.h>
#include "../../../shared/default_plugins.h"

extern DB_functions_t *deadbeef;

@interface SoundPreferencesViewController ()

@property NSMutableArray<NSString *> *audioDevices; // what goes into the config
@property NSMutableArray<NSString *> *audioDeviceTitles; // what the user sees

@property (weak) IBOutlet NSPopUpButton *outputPluginsPopupButton;
@property (weak) IBOutlet NSPopUpButton *audioDevicesPopupButton;

@property (weak) IBOutlet NSButton *overrideSamplerateButton;
@property (weak) IBOutlet NSTextField *targetSamplerateLabel;
@property (weak) IBOutlet NSComboBox *targetSamplerateComboBox;
@property (weak) IBOutlet NSButton *basedOnInputSamplerateButton;
@property (weak) IBOutlet NSTextField *samplerateForMultiplesOf48Label;
@property (weak) IBOutlet NSComboBox *samplerateForMultiplesOf48ComboBox;
@property (weak) IBOutlet NSTextField *samplerateForMultiplesOf44Label;
@property (weak) IBOutlet NSComboBox *samplerateForMultiplesOf44ComboBox;

@end

@implementation SoundPreferencesViewController

- (void)loadView {
    NSView *root = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 520, 250)];

    NSTextField *outputPluginLabel = [NSTextField labelWithString:_(@"Output plugin:")];
    outputPluginLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [outputPluginLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSPopUpButton *outputPluginsPopup = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    outputPluginsPopup.translatesAutoresizingMaskIntoConstraints = NO;
    outputPluginsPopup.target = self;
    outputPluginsPopup.action = @selector(outputPluginAction:);
    self.outputPluginsPopupButton = outputPluginsPopup;

    NSTextField *outputDeviceLabel = [NSTextField labelWithString:_(@"Output device:")];
    outputDeviceLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [outputDeviceLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSPopUpButton *audioDevicesPopup = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    audioDevicesPopup.translatesAutoresizingMaskIntoConstraints = NO;
    audioDevicesPopup.target = self;
    audioDevicesPopup.action = @selector(outputDeviceAction:);
    self.audioDevicesPopupButton = audioDevicesPopup;

    NSBox *separator = [[NSBox alloc] initWithFrame:NSZeroRect];
    separator.translatesAutoresizingMaskIntoConstraints = NO;
    separator.boxType = NSBoxSeparator;

    NSButton *overrideButton = [NSButton checkboxWithTitle:_(@"Override samplerate") target:self action:@selector(overrideSamplerateAction:)];
    overrideButton.translatesAutoresizingMaskIntoConstraints = NO;
    self.overrideSamplerateButton = overrideButton;

    NSArray<NSString *> *samplerateValues = @[@"44100", @"48000", @"88200", @"96000", @"176400", @"192000"];

    NSTextField *targetLabel = [NSTextField labelWithString:_(@"Target samplerate:")];
    targetLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [targetLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];
    self.targetSamplerateLabel = targetLabel;

    NSComboBox *targetCombo = [[NSComboBox alloc] initWithFrame:NSZeroRect];
    targetCombo.translatesAutoresizingMaskIntoConstraints = NO;
    targetCombo.completes = NO;
    targetCombo.numberOfVisibleItems = 5;
    [targetCombo addItemsWithObjectValues:samplerateValues];
    targetCombo.target = self;
    targetCombo.action = @selector(targetSamplerateAction:);
    self.targetSamplerateComboBox = targetCombo;

    NSButton *basedOnInputButton = [NSButton checkboxWithTitle:_(@"Based on input samplerate") target:self action:@selector(basedOnInputSamplerateAction:)];
    basedOnInputButton.translatesAutoresizingMaskIntoConstraints = NO;
    self.basedOnInputSamplerateButton = basedOnInputButton;

    NSTextField *mult48Label = [NSTextField labelWithString:_(@"For multiples of 48 kHz (96, 192, …):")];
    mult48Label.translatesAutoresizingMaskIntoConstraints = NO;
    [mult48Label setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];
    self.samplerateForMultiplesOf48Label = mult48Label;

    NSComboBox *mult48Combo = [[NSComboBox alloc] initWithFrame:NSZeroRect];
    mult48Combo.translatesAutoresizingMaskIntoConstraints = NO;
    mult48Combo.completes = NO;
    mult48Combo.numberOfVisibleItems = 5;
    [mult48Combo addItemsWithObjectValues:samplerateValues];
    mult48Combo.target = self;
    mult48Combo.action = @selector(samplerateForMultiplesOf48Action:);
    self.samplerateForMultiplesOf48ComboBox = mult48Combo;

    NSTextField *mult44Label = [NSTextField labelWithString:_(@"For multiples of 44.1 kHz (88.2, 176.4, …):")];
    mult44Label.translatesAutoresizingMaskIntoConstraints = NO;
    [mult44Label setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];
    self.samplerateForMultiplesOf44Label = mult44Label;

    NSComboBox *mult44Combo = [[NSComboBox alloc] initWithFrame:NSZeroRect];
    mult44Combo.translatesAutoresizingMaskIntoConstraints = NO;
    mult44Combo.completes = NO;
    mult44Combo.numberOfVisibleItems = 5;
    [mult44Combo addItemsWithObjectValues:samplerateValues];
    mult44Combo.target = self;
    mult44Combo.action = @selector(samplerateForMultiplesOf44Action:);
    self.samplerateForMultiplesOf44ComboBox = mult44Combo;

    [root addSubview:outputPluginLabel];
    [root addSubview:outputPluginsPopup];
    [root addSubview:outputDeviceLabel];
    [root addSubview:audioDevicesPopup];
    [root addSubview:separator];
    [root addSubview:overrideButton];
    [root addSubview:targetLabel];
    [root addSubview:targetCombo];
    [root addSubview:basedOnInputButton];
    [root addSubview:mult48Label];
    [root addSubview:mult48Combo];
    [root addSubview:mult44Label];
    [root addSubview:mult44Combo];

    [NSLayoutConstraint activateConstraints:@[
        [outputPluginLabel.topAnchor constraintEqualToAnchor:root.topAnchor constant:20],
        [outputPluginLabel.leadingAnchor constraintEqualToAnchor:root.leadingAnchor constant:20],
        [outputPluginLabel.firstBaselineAnchor constraintEqualToAnchor:outputPluginsPopup.firstBaselineAnchor],
        [outputPluginsPopup.leadingAnchor constraintEqualToAnchor:outputPluginLabel.trailingAnchor constant:8],
        [outputPluginsPopup.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-20],

        [audioDevicesPopup.topAnchor constraintEqualToAnchor:outputPluginsPopup.bottomAnchor constant:7],
        [outputDeviceLabel.leadingAnchor constraintEqualToAnchor:outputPluginLabel.leadingAnchor],
        [outputDeviceLabel.firstBaselineAnchor constraintEqualToAnchor:audioDevicesPopup.firstBaselineAnchor],
        [audioDevicesPopup.leadingAnchor constraintEqualToAnchor:outputDeviceLabel.trailingAnchor constant:8],
        [audioDevicesPopup.trailingAnchor constraintEqualToAnchor:outputPluginsPopup.trailingAnchor],

        [separator.topAnchor constraintEqualToAnchor:audioDevicesPopup.bottomAnchor constant:8],
        [separator.leadingAnchor constraintEqualToAnchor:root.leadingAnchor constant:8],
        [separator.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-8],

        [overrideButton.topAnchor constraintEqualToAnchor:separator.bottomAnchor constant:8],
        [overrideButton.leadingAnchor constraintEqualToAnchor:outputDeviceLabel.leadingAnchor],
        [overrideButton.trailingAnchor constraintEqualToAnchor:audioDevicesPopup.trailingAnchor],

        [targetCombo.topAnchor constraintEqualToAnchor:overrideButton.bottomAnchor constant:10],
        [targetLabel.leadingAnchor constraintEqualToAnchor:overrideButton.leadingAnchor constant:16],
        [targetLabel.firstBaselineAnchor constraintEqualToAnchor:targetCombo.firstBaselineAnchor],
        [targetCombo.leadingAnchor constraintEqualToAnchor:targetLabel.trailingAnchor constant:8],
        [targetCombo.trailingAnchor constraintEqualToAnchor:overrideButton.trailingAnchor],

        [basedOnInputButton.topAnchor constraintEqualToAnchor:targetCombo.bottomAnchor constant:9],
        [basedOnInputButton.leadingAnchor constraintEqualToAnchor:targetLabel.leadingAnchor],
        [basedOnInputButton.trailingAnchor constraintEqualToAnchor:targetCombo.trailingAnchor],

        [mult48Combo.topAnchor constraintEqualToAnchor:basedOnInputButton.bottomAnchor constant:10],
        [mult48Label.leadingAnchor constraintEqualToAnchor:basedOnInputButton.leadingAnchor constant:16],
        [mult48Label.firstBaselineAnchor constraintEqualToAnchor:mult48Combo.firstBaselineAnchor],
        [mult48Combo.leadingAnchor constraintEqualToAnchor:mult48Label.trailingAnchor constant:8],
        [mult48Combo.trailingAnchor constraintEqualToAnchor:basedOnInputButton.trailingAnchor],

        [mult44Combo.topAnchor constraintEqualToAnchor:mult48Combo.bottomAnchor constant:8],
        [mult44Label.leadingAnchor constraintEqualToAnchor:mult48Label.leadingAnchor],
        [mult44Label.firstBaselineAnchor constraintEqualToAnchor:mult44Combo.firstBaselineAnchor],
        [mult44Combo.leadingAnchor constraintEqualToAnchor:mult44Label.trailingAnchor constant:8],
        [mult44Combo.trailingAnchor constraintEqualToAnchor:mult48Combo.trailingAnchor],
        [mult44Combo.bottomAnchor constraintEqualToAnchor:root.bottomAnchor constant:-20],
    ]];

    self.view = root;
}

- (void)viewDidLoad {
    [super viewDidLoad];

    self.overrideSamplerateButton.state = deadbeef->conf_get_int ("streamer.override_samplerate", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.targetSamplerateComboBox.stringValue = @(deadbeef->conf_get_int ("streamer.samplerate", 44100)).stringValue;

    self.basedOnInputSamplerateButton.state = deadbeef->conf_get_int ("streamer.use_dependent_samplerate", 0) ? NSControlStateValueOn : NSControlStateValueOff;

    self.samplerateForMultiplesOf48ComboBox.stringValue = @(deadbeef->conf_get_int ("streamer.samplerate_mult_48", 48000)).stringValue;
    self.samplerateForMultiplesOf44ComboBox.stringValue = @(deadbeef->conf_get_int ("streamer.samplerate_mult_44", 44100)).stringValue;

    [self updateSamplerateControlsEnabled];
    [self initializeAudioTab];
}

- (void)updateSamplerateControlsEnabled {
    BOOL overrideEnabled = (self.overrideSamplerateButton.state == NSControlStateValueOn);
    BOOL dependentEnabled = overrideEnabled && (self.basedOnInputSamplerateButton.state == NSControlStateValueOn);

    self.targetSamplerateLabel.enabled = overrideEnabled;
    self.targetSamplerateComboBox.enabled = overrideEnabled;
    self.basedOnInputSamplerateButton.enabled = overrideEnabled;
    self.samplerateForMultiplesOf48Label.enabled = dependentEnabled;
    self.samplerateForMultiplesOf48ComboBox.enabled = dependentEnabled;
    self.samplerateForMultiplesOf44Label.enabled = dependentEnabled;
    self.samplerateForMultiplesOf44ComboBox.enabled = dependentEnabled;
}

- (void)outputDeviceChanged {
    [self initAudioDeviceList];
}

static void
ca_enum_callback (const char *s, const char *d, void *userdata) {
    SoundPreferencesViewController *controller = (__bridge SoundPreferencesViewController *)userdata;

    // some plugins (e.g. PortAudio) identify a device by a number, and have its name in the description
    [controller.audioDevices addObject:@(s)];
    NSString *name = @(d != NULL && *d ? d : s);
    NSString *title = name;
    // -[NSPopUpButton addItemWithTitle:] would merge two devices of the same name
    for (int i = 2; [controller.audioDeviceTitles containsObject:title]; i++) {
        title = [NSString stringWithFormat:@"%@ (%d)", name, i];
    }
    [controller.audioDeviceTitles addObject:title];
}

- (void)initAudioDeviceList {
    DB_output_t *output = deadbeef->get_output ();

    self.audioDevices = [NSMutableArray new];
    // the value which the output plugins take for the default device, or do not find among the devices
    [self.audioDevices addObject:@"default"];
    self.audioDeviceTitles = [NSMutableArray arrayWithObject:_(@"Default Audio Device")];

    if (output->enum_soundcards) {
        output->enum_soundcards (ca_enum_callback, (__bridge void *)self);
    }

    NSString *conf_name = [@(output->plugin.id) stringByAppendingString:@"_soundcard"];
    char curdev[200];
    deadbeef->conf_get_str (conf_name.UTF8String, "", curdev, sizeof (curdev));
    NSUInteger selectedIndex = 0;
    NSUInteger index = 0;
    [self.audioDevicesPopupButton removeAllItems];
    for (NSString *dev in self.audioDevices) {
        if (!strcmp (dev.UTF8String, curdev)) {
            selectedIndex = index;
        }
        index++;
    }
    for (NSString *title in self.audioDeviceTitles) {
        [self.audioDevicesPopupButton addItemWithTitle:title];
    }
    [self.audioDevicesPopupButton selectItemAtIndex:selectedIndex];
}

- (void)initializeAudioTab {
    // output plugins

    [self.outputPluginsPopupButton removeAllItems];

    char curplug[200];
    deadbeef->conf_get_str ("output_plugin", DDB_DEFAULT_OUTPUT_PLUGIN, curplug, sizeof (curplug));
    DB_output_t **o = deadbeef->plug_get_output_list ();
    NSUInteger selectedIndex = 0;
    for (NSUInteger index = 0; o[index]; index++) {
        [self.outputPluginsPopupButton addItemWithTitle:@(o[index]->plugin.name)];
        if (!strcmp (o[index]->plugin.id, curplug) || !strcmp (o[index]->plugin.name, curplug)) {
            selectedIndex = index;
        }
    }
    if (self.outputPluginsPopupButton.numberOfItems > 0) {
        [self.outputPluginsPopupButton selectItemAtIndex:selectedIndex];
    }

    // audio devices
    [self initAudioDeviceList];
}

- (IBAction)outputPluginAction:(NSPopUpButton *)sender {
    NSInteger outputPluginsIndex = sender.indexOfSelectedItem;
    if (outputPluginsIndex < 0) {
        return;
    }
    DB_output_t **o = deadbeef->plug_get_output_list ();
    deadbeef->conf_set_str ("output_plugin", o[outputPluginsIndex]->plugin.id);
    deadbeef->sendmessage (DB_EV_REINIT_SOUND, 0, 0, 0);
}

- (IBAction)outputDeviceAction:(NSPopUpButton *)sender {
    NSInteger audioDevicesIndex = sender.indexOfSelectedItem;
    if (audioDevicesIndex < 0 || audioDevicesIndex >= (NSInteger)self.audioDevices.count) {
        return;
    }
    NSString *title = self.audioDevices[audioDevicesIndex];
    DB_output_t *output = deadbeef->get_output ();
    NSString *dev = [@(output->plugin.id) stringByAppendingString:@"_soundcard"];
    deadbeef->conf_set_str (dev.UTF8String, title.UTF8String);
    deadbeef->sendmessage (DB_EV_REINIT_SOUND, 0, 0, 0);
}

- (IBAction)overrideSamplerateAction:(NSButton *)sender {
    deadbeef->conf_set_int ("streamer.override_samplerate", sender.state == NSControlStateValueOn);
    [self updateSamplerateControlsEnabled];
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

static NSUInteger
clamp_samplerate (NSUInteger val) {
    if (val < 8000) {
        return 8000;
    }
    else if (val > 768000) {
        return 768000;
    }
    return val;
}

- (IBAction)targetSamplerateAction:(NSComboBox *)sender {
    NSUInteger samplerate = clamp_samplerate (atoi(sender.stringValue.UTF8String));
    sender.stringValue = @(samplerate).stringValue;
    deadbeef->conf_set_int ("streamer.samplerate", (int)samplerate);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)basedOnInputSamplerateAction:(NSButton *)sender {
    deadbeef->conf_set_int ("streamer.use_dependent_samplerate", sender.state == NSControlStateValueOn);
    [self updateSamplerateControlsEnabled];
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)samplerateForMultiplesOf48Action:(NSComboBox *)sender {
    NSUInteger samplerate = clamp_samplerate (atoi(sender.stringValue.UTF8String));
    sender.stringValue = @(samplerate).stringValue;
    deadbeef->conf_set_int ("streamer.samplerate_mult_48", (int)samplerate);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)samplerateForMultiplesOf44Action:(NSComboBox *)sender {
    NSUInteger samplerate = clamp_samplerate (atoi(sender.stringValue.UTF8String));
    sender.stringValue = @(samplerate).stringValue;
    deadbeef->conf_set_int ("streamer.samplerate_mult_44", (int)samplerate);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

@end
