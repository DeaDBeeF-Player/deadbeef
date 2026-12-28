//
//  EqualizerWindowController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 1/29/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "DdbShared.h"
#import "EqualizerWindowController.h"
#import "Localization.h"
#import "PropertySheetViewController.h"
#import "PropertySheetContentView.h"
#include <deadbeef/deadbeef.h>
#include "eqpreset.h"

extern DB_functions_t *deadbeef;

@interface EQPropertySheetDataSource : NSObject<PropertySheetDataSource>

@property (nonatomic,unsafe_unretained,readonly) ddb_dsp_context_t *supereq;

- (void)setParam:(int)param value:(const char *)value;
/// Saves the playing chain, and tells the DSP page of the preferences about the change
- (void)chainDidChange;

@end

@implementation EQPropertySheetDataSource

- (NSString *)propertySheet:(PropertySheetViewController *)vc configForItem:(id)item {
    return @"property \"\" hbox[19] hmg fill expand border=0 spacing=8 height=200 width=600 noclip itemwidth=30;\n"
    "property \"Preamp\" vscale[20,-20,0.5] vert 0 0;\n"
    "property \"55\" vscale[20,-20,0.5] vert 1 0;\n"
    "property \"77\" vscale[20,-20,0.5] vert 2 0;\n"
    "property \"110\" vscale[20,-20,0.5] vert 3 0;\n"
    "property \"156\" vscale[20,-20,0.5] vert 4 0;\n"
    "property \"220\" vscale[20,-20,0.5] vert 5 0;\n"
    "property \"311\" vscale[20,-20,0.5] vert 6 0;\n"
    "property \"440\" vscale[20,-20,0.5] vert 7 0;\n"
    "property \"622\" vscale[20,-20,0.5] vert 8 0;\n"
    "property \"880\" vscale[20,-20,0.5] vert 9 0;\n"
    "property \"1.2K\" vscale[20,-20,0.5] vert 10 0;\n"
    "property \"1.8K\" vscale[20,-20,0.5] vert 11 0;\n"
    "property \"2.5K\" vscale[20,-20,0.5] vert 12 0;\n"
    "property \"3.5K\" vscale[20,-20,0.5] vert 13 0;\n"
    "property \"5K\" vscale[20,-20,0.5] vert 14 0;\n"
    "property \"7K\" vscale[20,-20,0.5] vert 15 0;\n"
    "property \"10K\" vscale[20,-20,0.5] vert 16 0;\n"
    "property \"14K\" vscale[20,-20,0.5] vert 17 0;\n"
    "property \"20K\" vscale[20,-20,0.5] vert 18 0;\n";
}

- (ddb_dsp_context_t *)supereq {
    ddb_dsp_context_t *dsp = deadbeef->streamer_get_dsp_chain ();
    while (dsp) {
        if (!strcmp (dsp->plugin->plugin.id, "supereq")) {
            return dsp;
        }
        dsp = dsp->next;
    }

    return NULL;
}

- (NSString *)propertySheet:(PropertySheetViewController *)vc valueForKey:(NSString *)key def:(NSString *)def item:(id)item {
    ddb_dsp_context_t *eq = self.supereq;
    if (!eq) {
        return def;
    }

    char str[200];
    eq->plugin->get_param (eq, key.intValue, str, sizeof (str));
    return @(str);
}

- (void)setParam:(int)param value:(const char *)value {
    ddb_dsp_context_t *eq = self.supereq;
    if (eq) {
        eq->plugin->set_param (eq, param, value);
    }
}

- (void)chainDidChange {
    deadbeef->streamer_dsp_chain_save ();
    [NSNotificationCenter.defaultCenter postNotificationName:@"DSPChainDidChange" object:self];
}

- (void)propertySheet:(PropertySheetViewController *)vc setValue:(NSString *)value forKey:(NSString *)key item:(id)item {
    [self setParam:key.intValue value:value.UTF8String];
    [self chainDidChange];
}

- (void)propertySheetBeginChanges {
}

- (void)propertySheetCommitChanges {
}

@end

#pragma mark -

@interface EqualizerWindowController () <NSWindowDelegate>

@property (strong) PropertySheetViewController *propertySheetViewController;

@property (nonatomic) EQPropertySheetDataSource *propertySheetDataSource;

@property (weak) NSButton *enableButton;
@property (strong) NSMenu *presetsMenu;

@end

@implementation EqualizerWindowController

- (NSNibName)windowNibName {
    return @"";
}

- (void)loadWindow {
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
    NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect (196, 240, 609, 180)
                                                   styleMask:styleMask
                                                     backing:NSBackingStoreBuffered
                                                       defer:NO];
    window.title = _(@"Equalizer");
    window.allowsToolTipsWhenApplicationIsInactive = NO;
    window.autorecalculatesKeyViewLoop = NO;
    window.releasedWhenClosed = NO;
    window.frameAutosaveName = @"EqualizerWindow";
    DdbOpenWindowCentered (window);
    window.delegate = self;

    NSView *contentView = window.contentView;

    NSButton *enableButton = [NSButton checkboxWithTitle:_(@"Enable") target:self action:@selector(enableButtonAction:)];
    enableButton.translatesAutoresizingMaskIntoConstraints = NO;
    [enableButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *zeroAllButton = [NSButton buttonWithTitle:_(@"Zero All") target:self action:@selector(zeroAllAction:)];
    zeroAllButton.translatesAutoresizingMaskIntoConstraints = NO;
    [zeroAllButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *zeroPreampButton = [NSButton buttonWithTitle:_(@"Zero Preamp") target:self action:@selector(zeroPreampAction:)];
    zeroPreampButton.translatesAutoresizingMaskIntoConstraints = NO;
    [zeroPreampButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *zeroBandsButton = [NSButton buttonWithTitle:_(@"Zero Bands") target:self action:@selector(zeroBandsAction:)];
    zeroBandsButton.translatesAutoresizingMaskIntoConstraints = NO;
    [zeroBandsButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *presetsButton = [NSButton buttonWithTitle:_(@"Presets") target:self action:@selector(presetsButtonAction:)];
    presetsButton.translatesAutoresizingMaskIntoConstraints = NO;
    [presetsButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    PropertySheetContentView *sheetContentView = [[PropertySheetContentView alloc] initWithFrame:NSMakeRect (20, 20, 569, 115)];
    sheetContentView.translatesAutoresizingMaskIntoConstraints = NO;
    [sheetContentView setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];
    [sheetContentView setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    PropertySheetViewController *sheetVC = [PropertySheetViewController new];
    sheetVC.contentView = sheetContentView;
    sheetVC.view = sheetContentView;

    NSMenu *presetsMenu = [[NSMenu alloc] initWithTitle:@""];
    NSMenuItem *loadItem = [[NSMenuItem alloc] initWithTitle:_(@"Load Preset") action:@selector(loadPresetAction:) keyEquivalent:@""];
    loadItem.target = self;
    [presetsMenu addItem:loadItem];
    NSMenuItem *saveItem = [[NSMenuItem alloc] initWithTitle:_(@"Save Preset") action:@selector(savePresetAction:) keyEquivalent:@""];
    saveItem.target = self;
    [presetsMenu addItem:saveItem];
    NSMenuItem *importItem = [[NSMenuItem alloc] initWithTitle:_(@"Import Foobar2000 Preset") action:@selector(importFoobar2000PresetAction:) keyEquivalent:@""];
    importItem.target = self;
    [presetsMenu addItem:importItem];

    [contentView addSubview:sheetContentView];
    [contentView addSubview:enableButton];
    [contentView addSubview:zeroAllButton];
    [contentView addSubview:zeroPreampButton];
    [contentView addSubview:zeroBandsButton];
    [contentView addSubview:presetsButton];

    [NSLayoutConstraint activateConstraints:@[
        [enableButton.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [enableButton.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:20],

        [zeroAllButton.leadingAnchor constraintEqualToAnchor:enableButton.trailingAnchor constant:6],
        [zeroAllButton.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:17],

        [zeroPreampButton.leadingAnchor constraintEqualToAnchor:zeroAllButton.trailingAnchor constant:12],
        [zeroPreampButton.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:17],

        [zeroBandsButton.leadingAnchor constraintEqualToAnchor:zeroPreampButton.trailingAnchor constant:12],
        [zeroBandsButton.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:17],

        [presetsButton.leadingAnchor constraintEqualToAnchor:zeroBandsButton.trailingAnchor constant:12],
        [presetsButton.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:17],
        [presetsButton.trailingAnchor constraintLessThanOrEqualToAnchor:contentView.trailingAnchor constant:-20],

        [sheetContentView.topAnchor constraintEqualToAnchor:zeroAllButton.bottomAnchor constant:8],
        [sheetContentView.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [sheetContentView.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [sheetContentView.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-20],
    ]];

    self.enableButton = enableButton;
    self.propertySheetViewController = sheetVC;
    self.presetsMenu = presetsMenu;
    self.window = window;
}

- (void)windowDidLoad {
    [super windowDidLoad];

    self.propertySheetViewController.labelFontSize = 10;
    self.propertySheetViewController.contentFontSize = 11;
    self.propertySheetViewController.unitSpacing = 4;
    self.propertySheetViewController.autoAlignLabels = NO;
    self.propertySheetViewController.labelFixedWidth = 50;
    self.propertySheetDataSource = [EQPropertySheetDataSource new];
    self.propertySheetViewController.dataSource = self.propertySheetDataSource;

    self.enableButton.state = self.enabled ? NSControlStateValueOn : NSControlStateValueOff;

    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(dspChainDidChange:) name:@"DSPChainDidChange" object:nil];
}

- (void)dealloc {
    [NSNotificationCenter.defaultCenter removeObserver:self];
}

- (void)dspChainDidChange:(NSNotification *)notification {
    if (notification.object != self.propertySheetDataSource) {
        [self reloadValues];
    }
}

- (void)reloadValues {
    [self.propertySheetViewController reload];
    self.enableButton.state = self.enabled ? NSControlStateValueOn : NSControlStateValueOff;
}

- (IBAction)enableButtonAction:(NSButton *)sender {
    self.enabled = (sender.state == NSControlStateValueOn);
}

- (void)setEnabled:(BOOL)enabled {
    ddb_dsp_context_t *eq = self.propertySheetDataSource.supereq;
    if (!eq) {
        return;
    }

    eq->enabled = enabled;
    // the streamer skips the whole chain when all plugins are switched off, and must look again
    deadbeef->streamer_dsp_refresh ();
    [self.propertySheetDataSource chainDidChange];
}

- (BOOL)enabled {
    ddb_dsp_context_t *eq = self.propertySheetDataSource.supereq;
    if (!eq) {
        return NO;
    }

    return eq->enabled;
}

- (void)applyPresetWithPreamp:(float)preamp bands:(float[18])bands {
    // apply and save config
    ddb_dsp_context_t *eq = self.propertySheetDataSource.supereq;
    if (!eq) {
        return;
    }

    char str[50];
    snprintf (str, sizeof(str), "%f", preamp);
    eq->plugin->set_param(eq, 0, str);

    for (int i = 0; i < 18; i++) {
        snprintf (str, sizeof(str), "%f", bands[i]);
        eq->plugin->set_param(eq, i+1, str);
    }
    [self.propertySheetViewController reload];
    [self.propertySheetDataSource chainDidChange];
}

#pragma mark - Button actions

- (void)zeroParamsFrom:(int)first to:(int)last {
    for (int i = first; i <= last; i++) {
        [self.propertySheetDataSource setParam:i value:"0"];
    }
    [self.propertySheetViewController reload];
    [self.propertySheetDataSource chainDidChange];
}

- (IBAction)zeroAllAction:(id)sender {
    [self zeroParamsFrom:0 to:18];
}

- (IBAction)zeroPreampAction:(id)sender {
    [self zeroParamsFrom:0 to:0];
}

- (IBAction)zeroBandsAction:(id)sender {
    [self zeroParamsFrom:1 to:18];
}


- (IBAction)presetsButtonAction:(id)sender {
    [NSMenu popUpContextMenu:self.presetsMenu withEvent:NSApplication.sharedApplication.currentEvent forView:sender];
}

- (IBAction)loadPresetAction:(id)sender {
    NSOpenPanel* panel = [NSOpenPanel openPanel];
    panel.canChooseFiles = YES;
    panel.allowsMultipleSelection = NO;
    panel.canChooseDirectories = NO;
    panel.allowedFileTypes = @[@"ddbeq"];
    if ([panel runModal] == NSModalResponseOK)
    {
        NSString *fileName = panel.URLs.firstObject.path;
        float preamp;
        float bands[18];
        if (!eq_preset_load(fileName.UTF8String, &preamp, bands)) {
            [self applyPresetWithPreamp:preamp bands:bands];
        }
    }
}

- (IBAction)savePresetAction:(id)sender {
    NSSavePanel *panel = [NSSavePanel savePanel];
    panel.title = _(@"Save DeaDBeeF EQ Preset");
    panel.canCreateDirectories = YES;
    panel.extensionHidden = NO;
    panel.allowedFileTypes = @[@"ddbeq"];
    panel.allowsOtherFileTypes = NO;

    if ([panel runModal] == NSModalResponseOK) {
        NSString *fname = panel.URL.path;
        if (fname && eq_preset_save (fname.UTF8String) != 0) {
            NSAlert *alert = [NSAlert new];
            alert.alertStyle = NSAlertStyleCritical;
            // A C string, as %s of NSString doesn't take UTF-8
            char text[PATH_MAX + 1000];
            snprintf (text, sizeof (text), _("Couldn't write to %s"), fname.UTF8String);
            alert.messageText = @(text) ?: @"";
            [alert addButtonWithTitle:_(@"OK")];
            [alert runModal];
        }
    }
}

- (IBAction)importFoobar2000PresetAction:(id)sender {
    NSOpenPanel* panel = [NSOpenPanel openPanel];
    panel.canChooseFiles = YES;
    panel.allowsMultipleSelection = NO;
    panel.canChooseDirectories = NO;
    panel.allowedFileTypes = @[@"feq"];
    if ([panel runModal] == NSModalResponseOK)
    {
        NSString *fileName = panel.URLs.firstObject.path;
        float bands[18];
        if (!eq_preset_load_fb2k (fileName.UTF8String, bands)) {
            [self applyPresetWithPreamp:0 bands:bands];
        }
    }
}

@end
