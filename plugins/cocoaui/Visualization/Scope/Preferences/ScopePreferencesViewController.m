//
//  ScopePreferencesViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 14/11/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import "Localization.h"
#import "ScopePreferencesViewController.h"
#import "ScopeSettings.h"
#import "VisualizationSettingsUtil.h"

@interface ScopePreferencesViewController ()
@property (weak) IBOutlet NSButton *useCustomColorButton;
@property (weak) IBOutlet NSButton *useCustomBackgroundColorButton;

@property (weak) IBOutlet NSColorWell *customColorWell;
@property (weak) IBOutlet NSColorWell *customBackgroundColorWell;

@end

@implementation ScopePreferencesViewController

- (void)loadView {
    NSView *rootView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 282, 113)];

    NSTextField *titleLabel = [NSTextField labelWithString:_(@"Oscilloscope Settings")];
    titleLabel.translatesAutoresizingMaskIntoConstraints = NO;
    titleLabel.font = [NSFont preferredFontForTextStyle:NSFontTextStyleTitle3 options:@{}];
    [titleLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [titleLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *useCustomColorButton = [NSButton checkboxWithTitle:_(@"Use custom color") target:self action:@selector(useCustomColorButtonAction:)];
    useCustomColorButton.translatesAutoresizingMaskIntoConstraints = NO;
    [useCustomColorButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSColorWell *customColorWell = [[NSColorWell alloc] initWithFrame:NSZeroRect];
    customColorWell.translatesAutoresizingMaskIntoConstraints = NO;
    customColorWell.target = self;
    customColorWell.action = @selector(customColorWellAction:);

    NSButton *useCustomBackgroundColorButton = [NSButton checkboxWithTitle:_(@"Use custom background color") target:self action:@selector(useCustomBackgroundColorAction:)];
    useCustomBackgroundColorButton.translatesAutoresizingMaskIntoConstraints = NO;
    [useCustomBackgroundColorButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSColorWell *customBackgroundColorWell = [[NSColorWell alloc] initWithFrame:NSZeroRect];
    customBackgroundColorWell.translatesAutoresizingMaskIntoConstraints = NO;
    customBackgroundColorWell.target = self;
    customBackgroundColorWell.action = @selector(customBackgroundColorWellAction:);

    NSButton *resetButton = [NSButton buttonWithTitle:_(@"Reset to Defaults") target:self action:@selector(resetButtonAction:)];
    resetButton.translatesAutoresizingMaskIntoConstraints = NO;
    [resetButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *doneButton = [NSButton buttonWithTitle:_(@"Done") target:self action:@selector(doneButtonAction:)];
    doneButton.translatesAutoresizingMaskIntoConstraints = NO;
    [doneButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    [rootView addSubview:titleLabel];
    [rootView addSubview:useCustomColorButton];
    [rootView addSubview:customColorWell];
    [rootView addSubview:useCustomBackgroundColorButton];
    [rootView addSubview:customBackgroundColorWell];
    [rootView addSubview:resetButton];
    [rootView addSubview:doneButton];

    [NSLayoutConstraint activateConstraints:@[
        [titleLabel.topAnchor constraintEqualToAnchor:rootView.topAnchor constant:8],
        [titleLabel.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor constant:8],
        [titleLabel.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-8],

        [useCustomColorButton.topAnchor constraintEqualToAnchor:titleLabel.bottomAnchor constant:8],
        [useCustomColorButton.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor constant:8],

        [customColorWell.leadingAnchor constraintGreaterThanOrEqualToAnchor:useCustomColorButton.trailingAnchor constant:8],
        [customColorWell.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-8],
        [customColorWell.centerYAnchor constraintEqualToAnchor:useCustomColorButton.centerYAnchor],
        [customColorWell.widthAnchor constraintEqualToConstant:44],
        [customColorWell.heightAnchor constraintEqualToConstant:23],

        [useCustomBackgroundColorButton.topAnchor constraintEqualToAnchor:useCustomColorButton.bottomAnchor constant:6],
        [useCustomBackgroundColorButton.leadingAnchor constraintEqualToAnchor:useCustomColorButton.leadingAnchor],
        [useCustomBackgroundColorButton.trailingAnchor constraintEqualToAnchor:useCustomColorButton.trailingAnchor],

        [customBackgroundColorWell.leadingAnchor constraintGreaterThanOrEqualToAnchor:useCustomBackgroundColorButton.trailingAnchor constant:8],
        [customBackgroundColorWell.trailingAnchor constraintEqualToAnchor:customColorWell.trailingAnchor],
        [customBackgroundColorWell.centerYAnchor constraintEqualToAnchor:useCustomBackgroundColorButton.centerYAnchor],
        [customBackgroundColorWell.widthAnchor constraintEqualToConstant:44],
        [customBackgroundColorWell.heightAnchor constraintEqualToConstant:23],

        [doneButton.topAnchor constraintEqualToAnchor:customBackgroundColorWell.bottomAnchor constant:8],
        [doneButton.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-8],
        [doneButton.bottomAnchor constraintEqualToAnchor:rootView.bottomAnchor constant:-8],
        [doneButton.leadingAnchor constraintEqualToAnchor:resetButton.trailingAnchor constant:8],

        [resetButton.centerYAnchor constraintEqualToAnchor:doneButton.centerYAnchor],
        [resetButton.leadingAnchor constraintGreaterThanOrEqualToAnchor:rootView.leadingAnchor constant:8],
    ]];

    self.useCustomColorButton = useCustomColorButton;
    self.customColorWell = customColorWell;
    self.useCustomBackgroundColorButton = useCustomBackgroundColorButton;
    self.customBackgroundColorWell = customBackgroundColorWell;
    self.view = rootView;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    if (self.settings != nil) {
        [self updateFromSettings];
    }
}

- (void)setSettings:(ScopeSettings *)settings {
    _settings = settings;
    [self updateFromSettings];
}

- (void)updateFromSettings {
    if (self.settings.customColor != nil) {
        self.customColorWell.color = self.settings.customColor;
    }
    else {
        self.customColorWell.color = VisualizationSettingsUtil.shared.defaultBaseColor;
    }
    if (self.settings.customBackgroundColor != nil) {
        self.customBackgroundColorWell.color = self.settings.customBackgroundColor;
    }
    else {
        self.customBackgroundColorWell.color = VisualizationSettingsUtil.shared.defaultBackgroundColor;
    }
    [self updateUseCustomColor:self.settings.useCustomColor];
    [self updateUseCustomBackgroundColor:self.settings.useCustomBackgroundColor];
}

- (void)updateUseCustomColor:(BOOL)enabled {
    self.customColorWell.enabled = enabled;
    self.useCustomColorButton.state = enabled ? NSControlStateValueOn : NSControlStateValueOff;
}

- (void)updateUseCustomBackgroundColor:(BOOL)enabled {
    self.customBackgroundColorWell.enabled = enabled;
    self.useCustomBackgroundColorButton.state = enabled ? NSControlStateValueOn : NSControlStateValueOff;
}

- (IBAction)resetButtonAction:(id)sender {
    [self.settings resetColorsToDefaults];
    [self updateFromSettings];
}

- (IBAction)doneButtonAction:(id)sender {
    if (self.popover == nil) {
        [NSApp endSheet:self.view.window returnCode:NSModalResponseOK];
    }
    else {
        [self.popover close];
    }
}

- (IBAction)useCustomColorButtonAction:(NSButton *)sender {
    self.settings.useCustomColor = sender.state == NSControlStateValueOn;
    [self updateUseCustomColor:sender.state == NSControlStateValueOn];
}

- (IBAction)useCustomBackgroundColorAction:(NSButton *)sender {
    self.settings.useCustomBackgroundColor = sender.state == NSControlStateValueOn;
    [self updateUseCustomBackgroundColor:sender.state == NSControlStateValueOn];
}

- (IBAction)customColorWellAction:(NSColorWell *)sender {
    self.settings.customColor = sender.color;
}

- (IBAction)customBackgroundColorWellAction:(NSColorWell *)sender {
    self.settings.customBackgroundColor = sender.color;
}



@end
