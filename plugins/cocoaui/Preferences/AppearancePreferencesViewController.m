//
//  AppearancePreferencesViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 13/11/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import "AppearancePreferencesViewController.h"
#import "Localization.h"
#import "VisualizationSettingsUtil.h"
#include <deadbeef/deadbeef.h>

extern DB_functions_t *deadbeef;

@interface AppearancePreferencesViewController ()

@property (weak) IBOutlet NSButton *overrideColorButton;
@property (weak) IBOutlet NSColorWell *colorWell;

@property (weak) IBOutlet NSButton *overrideBackgroundColorButton;
@property (weak) IBOutlet NSColorWell *backgroundColorWell;

@end

@implementation AppearancePreferencesViewController

- (void)loadView {
    NSView *rootView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 357, 178)];
    rootView.translatesAutoresizingMaskIntoConstraints = NO;

    NSButton *overrideColorButton = [NSButton checkboxWithTitle:_(@"Custom visualization base color") target:self action:@selector(overrideBaseColorButtonAction:)];
    overrideColorButton.translatesAutoresizingMaskIntoConstraints = NO;
    [overrideColorButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSColorWell *colorWell = [[NSColorWell alloc] initWithFrame:NSZeroRect];
    colorWell.translatesAutoresizingMaskIntoConstraints = NO;
    colorWell.target = self;
    colorWell.action = @selector(colorWellAction:);

    NSButton *overrideBackgroundColorButton = [NSButton checkboxWithTitle:_(@"Custom visualization background color") target:self action:@selector(overrideBackgroundColorButtonAction:)];
    overrideBackgroundColorButton.translatesAutoresizingMaskIntoConstraints = NO;
    [overrideBackgroundColorButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSColorWell *backgroundColorWell = [[NSColorWell alloc] initWithFrame:NSZeroRect];
    backgroundColorWell.translatesAutoresizingMaskIntoConstraints = NO;
    backgroundColorWell.target = self;
    backgroundColorWell.action = @selector(backgroundColorWellAction:);

    [rootView addSubview:overrideColorButton];
    [rootView addSubview:colorWell];
    [rootView addSubview:overrideBackgroundColorButton];
    [rootView addSubview:backgroundColorWell];

    [NSLayoutConstraint activateConstraints:@[
        [overrideColorButton.topAnchor constraintEqualToAnchor:rootView.topAnchor constant:20],
        [overrideColorButton.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor constant:20],

        [colorWell.leadingAnchor constraintEqualToAnchor:overrideColorButton.trailingAnchor constant:8],
        [colorWell.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-20],
        [colorWell.centerYAnchor constraintEqualToAnchor:overrideColorButton.centerYAnchor],
        [colorWell.widthAnchor constraintGreaterThanOrEqualToConstant:50],
        [colorWell.heightAnchor constraintEqualToConstant:23],

        [overrideBackgroundColorButton.topAnchor constraintEqualToAnchor:overrideColorButton.bottomAnchor constant:6],
        [overrideBackgroundColorButton.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor constant:20],
        [overrideBackgroundColorButton.trailingAnchor constraintEqualToAnchor:overrideColorButton.trailingAnchor],

        [backgroundColorWell.leadingAnchor constraintEqualToAnchor:colorWell.leadingAnchor],
        [backgroundColorWell.trailingAnchor constraintEqualToAnchor:colorWell.trailingAnchor],
        [backgroundColorWell.centerYAnchor constraintEqualToAnchor:overrideBackgroundColorButton.centerYAnchor],
        [backgroundColorWell.heightAnchor constraintEqualToConstant:23],
    ]];

    self.overrideColorButton = overrideColorButton;
    self.colorWell = colorWell;
    self.overrideBackgroundColorButton = overrideBackgroundColorButton;
    self.backgroundColorWell = backgroundColorWell;
    self.view = rootView;
}

- (void)viewDidLoad {
    [super viewDidLoad];

    self.colorWell.color = VisualizationSettingsUtil.shared.baseColor;
    self.backgroundColorWell.color = VisualizationSettingsUtil.shared.backgroundColor;

    [self updateOverrideColor:deadbeef->conf_get_int ("cocoaui.vis.override_base_color", 0)];
    [self updateOverrideBackgroundColor:deadbeef->conf_get_int ("cocoaui.vis.override_background_color", 0)];
}

- (void)updateOverrideColor:(BOOL)enable {
    self.overrideColorButton.state = enable ? NSControlStateValueOn : NSControlStateValueOff;
    self.colorWell.enabled = enable;
}

- (void)updateOverrideBackgroundColor:(BOOL)enable {
    self.overrideBackgroundColorButton.state = enable ? NSControlStateValueOn : NSControlStateValueOff;
    self.backgroundColorWell.enabled = enable;
}

- (IBAction)overrideBaseColorButtonAction:(NSButton *)sender {
    int newValue = sender.state == NSControlStateValueOff ? 0 : 1;
    deadbeef->conf_set_int ("cocoaui.vis.override_base_color", newValue);
    [self updateOverrideColor:newValue];

    deadbeef->sendmessage(DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)colorWellAction:(NSColorWell *)sender {
    VisualizationSettingsUtil.shared.baseColor = sender.color;
}

- (IBAction)overrideBackgroundColorButtonAction:(NSButton *)sender {
    int newValue = sender.state == NSControlStateValueOff ? 0 : 1;
    deadbeef->conf_set_int ("cocoaui.vis.override_background_color", newValue);
    [self updateOverrideBackgroundColor:newValue];

    deadbeef->sendmessage(DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)backgroundColorWellAction:(NSColorWell *)sender {
    VisualizationSettingsUtil.shared.backgroundColor = sender.color;
}

@end
