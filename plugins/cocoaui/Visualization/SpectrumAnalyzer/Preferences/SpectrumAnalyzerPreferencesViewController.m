//
//  SpectrumAnalyzerPreferencesViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 14/11/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import "Localization.h"
#import "SpectrumAnalyzerPreferencesViewController.h"
#import "SpectrumAnalyzerSettings.h"
#import "VisualizationSettingsUtil.h"

@interface SpectrumAnalyzerPreferencesViewController ()
@property (weak) IBOutlet NSButton *useCustomPeakColorButton;
@property (weak) IBOutlet NSButton *useCustomBarColorButton;
@property (weak) IBOutlet NSButton *useCustomBackgroundColorButton;


@property (weak) IBOutlet NSColorWell *peakColorWell;
@property (weak) IBOutlet NSColorWell *barColorWell;
@property (weak) IBOutlet NSColorWell *backgroundColorWell;

@end

@implementation SpectrumAnalyzerPreferencesViewController

- (void)loadView {
    NSView *rootView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 349, 135)];

    NSTextField *titleLabel = [NSTextField labelWithString:_(@"Spectrum Analyzer Preferences")];
    titleLabel.translatesAutoresizingMaskIntoConstraints = NO;
    titleLabel.font = [NSFont preferredFontForTextStyle:NSFontTextStyleTitle3 options:@{}];
    [titleLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [titleLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *useCustomPeakColorButton = [NSButton checkboxWithTitle:_(@"Use custom peak color") target:self action:@selector(useCustomPeakColorButtonAction:)];
    useCustomPeakColorButton.translatesAutoresizingMaskIntoConstraints = NO;
    [useCustomPeakColorButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSColorWell *peakColorWell = [[NSColorWell alloc] initWithFrame:NSZeroRect];
    peakColorWell.translatesAutoresizingMaskIntoConstraints = NO;
    peakColorWell.target = self;
    peakColorWell.action = @selector(peakColorWellAction:);

    NSButton *useCustomBarColorButton = [NSButton checkboxWithTitle:_(@"Use custom bar color") target:self action:@selector(useCustomBarColorButtonAction:)];
    useCustomBarColorButton.translatesAutoresizingMaskIntoConstraints = NO;
    [useCustomBarColorButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSColorWell *barColorWell = [[NSColorWell alloc] initWithFrame:NSZeroRect];
    barColorWell.translatesAutoresizingMaskIntoConstraints = NO;
    barColorWell.target = self;
    barColorWell.action = @selector(barColorWellAction:);

    NSButton *useCustomBackgroundColorButton = [NSButton checkboxWithTitle:_(@"Use custom background color") target:self action:@selector(useCustomBackgroundButtonAction:)];
    useCustomBackgroundColorButton.translatesAutoresizingMaskIntoConstraints = NO;
    [useCustomBackgroundColorButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSColorWell *backgroundColorWell = [[NSColorWell alloc] initWithFrame:NSZeroRect];
    backgroundColorWell.translatesAutoresizingMaskIntoConstraints = NO;
    backgroundColorWell.target = self;
    backgroundColorWell.action = @selector(backgroundColorWellAction:);

    NSButton *resetButton = [NSButton buttonWithTitle:_(@"Reset to Defaults") target:self action:@selector(resetButtonAction:)];
    resetButton.translatesAutoresizingMaskIntoConstraints = NO;
    [resetButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *doneButton = [NSButton buttonWithTitle:_(@"Done") target:self action:@selector(doneButtonAction:)];
    doneButton.translatesAutoresizingMaskIntoConstraints = NO;
    [doneButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    [rootView addSubview:titleLabel];
    [rootView addSubview:useCustomPeakColorButton];
    [rootView addSubview:peakColorWell];
    [rootView addSubview:useCustomBarColorButton];
    [rootView addSubview:barColorWell];
    [rootView addSubview:useCustomBackgroundColorButton];
    [rootView addSubview:backgroundColorWell];
    [rootView addSubview:resetButton];
    [rootView addSubview:doneButton];

    [NSLayoutConstraint activateConstraints:@[
        [titleLabel.topAnchor constraintEqualToAnchor:rootView.topAnchor constant:8],
        [titleLabel.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor constant:8],
        [titleLabel.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-8],

        [useCustomPeakColorButton.topAnchor constraintEqualToAnchor:titleLabel.bottomAnchor constant:8],
        [useCustomPeakColorButton.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor constant:8],

        [peakColorWell.leadingAnchor constraintGreaterThanOrEqualToAnchor:useCustomPeakColorButton.trailingAnchor constant:20],
        [peakColorWell.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-8],
        [peakColorWell.centerYAnchor constraintEqualToAnchor:useCustomPeakColorButton.centerYAnchor],
        [peakColorWell.widthAnchor constraintEqualToConstant:44],
        [peakColorWell.heightAnchor constraintEqualToConstant:23],

        [useCustomBarColorButton.topAnchor constraintEqualToAnchor:useCustomPeakColorButton.bottomAnchor constant:6],
        [useCustomBarColorButton.leadingAnchor constraintEqualToAnchor:useCustomPeakColorButton.leadingAnchor],
        [useCustomBarColorButton.trailingAnchor constraintEqualToAnchor:useCustomPeakColorButton.trailingAnchor],

        [barColorWell.leadingAnchor constraintEqualToAnchor:peakColorWell.leadingAnchor],
        [barColorWell.trailingAnchor constraintEqualToAnchor:peakColorWell.trailingAnchor],
        [barColorWell.centerYAnchor constraintEqualToAnchor:useCustomBarColorButton.centerYAnchor],
        [barColorWell.heightAnchor constraintEqualToConstant:23],

        [useCustomBackgroundColorButton.topAnchor constraintEqualToAnchor:useCustomBarColorButton.bottomAnchor constant:6],
        [useCustomBackgroundColorButton.leadingAnchor constraintEqualToAnchor:useCustomBarColorButton.leadingAnchor],
        [useCustomBackgroundColorButton.trailingAnchor constraintEqualToAnchor:useCustomBarColorButton.trailingAnchor],

        [backgroundColorWell.leadingAnchor constraintEqualToAnchor:barColorWell.leadingAnchor],
        [backgroundColorWell.trailingAnchor constraintEqualToAnchor:barColorWell.trailingAnchor],
        [backgroundColorWell.centerYAnchor constraintEqualToAnchor:useCustomBackgroundColorButton.centerYAnchor],
        [backgroundColorWell.heightAnchor constraintEqualToConstant:23],

        [doneButton.topAnchor constraintEqualToAnchor:backgroundColorWell.bottomAnchor constant:8],
        [doneButton.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-8],
        [doneButton.bottomAnchor constraintEqualToAnchor:rootView.bottomAnchor constant:-8],
        [doneButton.leadingAnchor constraintEqualToAnchor:resetButton.trailingAnchor constant:8],

        [resetButton.centerYAnchor constraintEqualToAnchor:doneButton.centerYAnchor],
        [resetButton.leadingAnchor constraintGreaterThanOrEqualToAnchor:rootView.leadingAnchor constant:8],
    ]];

    self.useCustomPeakColorButton = useCustomPeakColorButton;
    self.peakColorWell = peakColorWell;
    self.useCustomBarColorButton = useCustomBarColorButton;
    self.barColorWell = barColorWell;
    self.useCustomBackgroundColorButton = useCustomBackgroundColorButton;
    self.backgroundColorWell = backgroundColorWell;
    self.view = rootView;
}

- (void)viewDidLoad {
    [super viewDidLoad];

    if (self.settings != nil) {
        [self updateFromSettings];
    }
}

- (void)setSettings:(SpectrumAnalyzerSettings *)settings {
    _settings = settings;
    [self updateFromSettings];
}

- (void)updateFromSettings {
    if (self.settings.customPeakColor != nil) {
        self.peakColorWell.color = self.settings.customPeakColor;
    }
    else {
        self.peakColorWell.color = VisualizationSettingsUtil.shared.defaultBaseColor;
    }
    if (self.settings.customBarColor != nil) {
        self.barColorWell.color = self.settings.customBarColor;
    }
    else {
        self.barColorWell.color = VisualizationSettingsUtil.shared.defaultBaseColor;
    }
    if (self.settings.customBackgroundColor != nil) {
        self.backgroundColorWell.color = self.settings.customBackgroundColor;
    }
    else {
        self.backgroundColorWell.color = VisualizationSettingsUtil.shared.defaultBackgroundColor;
    }

    [self updateUseCustomPeakColor:self.settings.useCustomPeakColor];
    [self updateUseCustomBarColor:self.settings.useCustomBarColor];
    [self updateUseCustomBackgroundColor:self.settings.useCustomBackgroundColor];
}

- (void)updateUseCustomPeakColor:(BOOL)enabled {
    self.peakColorWell.enabled = enabled;
    self.useCustomPeakColorButton.state = enabled ? NSControlStateValueOn : NSControlStateValueOff;
}

- (void)updateUseCustomBarColor:(BOOL)enabled {
    self.barColorWell.enabled = enabled;
    self.useCustomBarColorButton.state = enabled ? NSControlStateValueOn : NSControlStateValueOff;
}

- (void)updateUseCustomBackgroundColor:(BOOL)enabled {
    self.backgroundColorWell.enabled = enabled;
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

- (IBAction)useCustomPeakColorButtonAction:(NSButton *)sender {
    self.settings.useCustomPeakColor = sender.state == NSControlStateValueOn;
    [self updateUseCustomPeakColor:sender.state == NSControlStateValueOn];
}

- (IBAction)useCustomBarColorButtonAction:(NSButton *)sender {
    self.settings.useCustomBarColor = sender.state == NSControlStateValueOn;
    [self updateUseCustomBarColor:sender.state == NSControlStateValueOn];
}

- (IBAction)useCustomBackgroundButtonAction:(NSButton *)sender {
    self.settings.useCustomBackgroundColor = sender.state == NSControlStateValueOn;
    [self updateUseCustomBackgroundColor:sender.state == NSControlStateValueOn];

}

- (IBAction)peakColorWellAction:(NSColorWell *)sender {
    self.settings.customPeakColor = sender.color;
}

- (IBAction)barColorWellAction:(NSColorWell *)sender {
    self.settings.customBarColor = sender.color;
}

- (IBAction)backgroundColorWellAction:(NSColorWell *)sender {
    self.settings.customBackgroundColor = sender.color;
}

@end
