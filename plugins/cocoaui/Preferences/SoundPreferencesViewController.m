//
//  SoundPreferencesViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/25/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "DdbShared.h"
#import "Localization.h"
#import "PreferencesFormView.h"
#import "PreferencesPageView.h"
#import "SoundPreferencesViewController.h"
#include <deadbeef/deadbeef.h>
#include "../../../shared/default_plugins.h"

extern DB_functions_t *deadbeef;

@interface SoundPreferencesViewController ()

@property NSMutableArray<NSString *> *audioDevices; // what goes into the config
@property NSMutableArray<NSString *> *audioDeviceTitles; // what the user sees

@property (weak) PreferencesFormView *form;

@property (weak) IBOutlet NSPopUpButton *outputPluginsPopupButton;
@property (weak) IBOutlet NSPopUpButton *audioDevicesPopupButton;

@property (weak) IBOutlet NSButton *overrideSamplerateButton;
@property (weak) IBOutlet NSComboBox *targetSamplerateComboBox;
@property (weak) IBOutlet NSButton *basedOnInputSamplerateButton;
@property (weak) IBOutlet NSComboBox *samplerateForMultiplesOf48ComboBox;
@property (weak) IBOutlet NSComboBox *samplerateForMultiplesOf44ComboBox;

@end

@implementation SoundPreferencesViewController

- (void)loadView {
    PreferencesFormView *form = [PreferencesFormView new];
    self.form = form;

    // The items are added in initializeAudioTab and initAudioDeviceList
    self.outputPluginsPopupButton = [form addPopUpButtonWithLabel:_(@"Output plugin") titles:@[] target:self action:@selector(outputPluginAction:)];
    self.audioDevicesPopupButton = [form addPopUpButtonWithLabel:_(@"Output device") titles:@[] target:self action:@selector(outputDeviceAction:)];

    [form addSeparator];

    NSArray<NSString *> *samplerateValues = @[@"44100", @"48000", @"88200", @"96000", @"176400", @"192000"];

    self.overrideSamplerateButton = [form addCheckboxWithTitle:_(@"Override samplerate") target:self action:@selector(overrideSamplerateAction:)];
    self.targetSamplerateComboBox = [form addComboBoxWithLabel:_(@"Target samplerate") values:samplerateValues target:self action:@selector(targetSamplerateAction:)];
    self.basedOnInputSamplerateButton = [form addCheckboxWithTitle:_(@"Based on input samplerate") target:self action:@selector(basedOnInputSamplerateAction:)];
    self.samplerateForMultiplesOf48ComboBox = [form addDependentComboBoxWithLabel:_(@"For multiples of 48 kHz (96, 192, …)")
                                                                           values:samplerateValues
                                                                           target:self
                                                                           action:@selector(samplerateForMultiplesOf48Action:)];
    self.samplerateForMultiplesOf44ComboBox = [form addDependentComboBoxWithLabel:_(@"For multiples of 44.1 kHz (88.2, 176.4, …)")
                                                                           values:samplerateValues
                                                                           target:self
                                                                           action:@selector(samplerateForMultiplesOf44Action:)];

    self.view = [[PreferencesPageView alloc] initWithForm:form];
    self.view.identifier = @"Sound";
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

    [self.form setComboBox:self.targetSamplerateComboBox enabled:overrideEnabled];
    self.basedOnInputSamplerateButton.enabled = overrideEnabled;
    [self.form setComboBox:self.samplerateForMultiplesOf48ComboBox enabled:dependentEnabled];
    [self.form setComboBox:self.samplerateForMultiplesOf44ComboBox enabled:dependentEnabled];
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
