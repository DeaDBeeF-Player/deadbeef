/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2026 Oleksiy Yakovenko and other contributors

    This software is provided 'as-is', without any express or implied
    warranty.  In no event will the authors be held liable for any damages
    arising from the use of this software.

    Permission is granted to anyone to use this software for any purpose,
    including commercial applications, and to alter it and redistribute it
    freely, subject to the following restrictions:

    1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.

    2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

#import "Localization.h"
#import "SpectrogramPreferencesViewController.h"
#import "VisualizationSettingsUtil.h"

static const int kMinScrollSpeed = 10;
static const int kMaxScrollSpeed = 400;
static const int kMinDbBound = -200;
static const int kMaxDbBound = 60;
static const int kMinFrequencyBound = 1;
static const int kMaxFrequencyBound = 192000;
static const CGFloat kPadding = 16;

@interface SpectrogramPreferencesViewController () <NSTextFieldDelegate>

@property (nonatomic) NSPopUpButton *paletteButton;
@property (nonatomic) NSPopUpButton *scaleButton;
@property (nonatomic) NSSlider *scrollSpeedSlider;
@property (nonatomic) NSTextField *scrollSpeedLabel;
@property (nonatomic) NSTextField *minFrequencyField;
@property (nonatomic) NSTextField *maxFrequencyField;
@property (nonatomic) NSTextField *dbLowerBoundField;
@property (nonatomic) NSTextField *dbUpperBoundField;
@property (nonatomic) NSButton *useCustomBackgroundColorButton;
@property (nonatomic) NSColorWell *customBackgroundColorWell;

@end

@implementation SpectrogramPreferencesViewController

#pragma mark - View construction

- (NSTextField *)labelWithString:(NSString *)string {
    NSTextField *label = [NSTextField labelWithString:string];
    label.alignment = NSTextAlignmentRight;
    return label;
}

- (NSTextField *)numberField {
    NSTextField *field = [NSTextField textFieldWithString:@""];
    field.alignment = NSTextAlignmentRight;
    field.delegate = self;
    field.target = self;
    [field.widthAnchor constraintEqualToConstant:70].active = YES;
    return field;
}

- (NSStackView *)rangeRowWithFirst:(NSTextField *)first second:(NSTextField *)second unit:(NSString *)unit {
    NSStackView *row = [NSStackView stackViewWithViews:@[first, [NSTextField labelWithString:@"–"], second, [NSTextField labelWithString:unit]]];
    row.orientation = NSUserInterfaceLayoutOrientationHorizontal;
    row.spacing = 6;
    return row;
}

- (void)loadView {
    self.paletteButton = [NSPopUpButton new];
    for (int i = 0; i < DDB_SPECTROGRAM_PALETTE_COUNT; i++) {
        [self.paletteButton addItemWithTitle:[SpectrogramSettings titleForPalette:(ddb_spectrogram_palette_t)i]];
    }
    self.paletteButton.target = self;
    self.paletteButton.action = @selector(paletteAction:);

    self.scaleButton = [NSPopUpButton new];
    [self.scaleButton addItemsWithTitles:@[_(@"Logarithmic"), _(@"Linear")]];
    self.scaleButton.target = self;
    self.scaleButton.action = @selector(scaleAction:);

    self.scrollSpeedSlider = [NSSlider sliderWithValue:100 minValue:kMinScrollSpeed maxValue:kMaxScrollSpeed target:self action:@selector(scrollSpeedAction:)];
    [self.scrollSpeedSlider.widthAnchor constraintEqualToConstant:120].active = YES;
    self.scrollSpeedLabel = [NSTextField labelWithString:@""];
    [self.scrollSpeedLabel.widthAnchor constraintEqualToConstant:70].active = YES;
    NSStackView *scrollSpeedRow = [NSStackView stackViewWithViews:@[self.scrollSpeedSlider, self.scrollSpeedLabel]];
    scrollSpeedRow.orientation = NSUserInterfaceLayoutOrientationHorizontal;
    scrollSpeedRow.spacing = 6;

    self.minFrequencyField = [self numberField];
    self.minFrequencyField.action = @selector(frequencyRangeAction:);
    self.maxFrequencyField = [self numberField];
    self.maxFrequencyField.action = @selector(frequencyRangeAction:);
    self.dbLowerBoundField = [self numberField];
    self.dbLowerBoundField.action = @selector(dbRangeAction:);
    self.dbUpperBoundField = [self numberField];
    self.dbUpperBoundField.action = @selector(dbRangeAction:);

    self.useCustomBackgroundColorButton = [NSButton checkboxWithTitle:_(@"Use custom") target:self action:@selector(useCustomBackgroundColorAction:)];
    self.customBackgroundColorWell = [NSColorWell new];
    self.customBackgroundColorWell.target = self;
    self.customBackgroundColorWell.action = @selector(customBackgroundColorWellAction:);
    [self.customBackgroundColorWell.widthAnchor constraintEqualToConstant:44].active = YES;
    [self.customBackgroundColorWell.heightAnchor constraintEqualToConstant:23].active = YES;
    NSStackView *backgroundColorRow = [NSStackView stackViewWithViews:@[self.useCustomBackgroundColorButton, self.customBackgroundColorWell]];
    backgroundColorRow.orientation = NSUserInterfaceLayoutOrientationHorizontal;
    backgroundColorRow.spacing = 8;

    NSButton *doneButton = [NSButton buttonWithTitle:_(@"Done") target:self action:@selector(doneButtonAction:)];
    doneButton.keyEquivalent = @"\r";
    NSButton *resetButton = [NSButton buttonWithTitle:_(@"Reset to Defaults") target:self action:@selector(resetButtonAction:)];
    NSStackView *buttonsRow = [NSStackView stackViewWithViews:@[resetButton, doneButton]];
    buttonsRow.orientation = NSUserInterfaceLayoutOrientationHorizontal;
    buttonsRow.spacing = 8;

    NSGridView *grid = [NSGridView gridViewWithViews:@[
        @[[self labelWithString:_(@"Palette:")], self.paletteButton],
        @[[self labelWithString:_(@"Frequency scale:")], self.scaleButton],
        @[[self labelWithString:_(@"Scroll speed:")], scrollSpeedRow],
        @[[self labelWithString:_(@"Frequency range:")], [self rangeRowWithFirst:self.minFrequencyField second:self.maxFrequencyField unit:@"Hz"]],
        @[[self labelWithString:_(@"Level range:")], [self rangeRowWithFirst:self.dbLowerBoundField second:self.dbUpperBoundField unit:@"dB"]],
        @[[self labelWithString:_(@"Background color:")], backgroundColorRow],
        @[NSGridCell.emptyContentView, buttonsRow],
    ]];
    grid.rowSpacing = 10;
    grid.columnSpacing = 8;
    grid.yPlacement = NSGridCellPlacementCenter;
    grid.translatesAutoresizingMaskIntoConstraints = NO;
    [grid columnAtIndex:0].xPlacement = NSGridCellPlacementTrailing;
    [grid columnAtIndex:1].xPlacement = NSGridCellPlacementLeading;
    [grid cellForView:buttonsRow].xPlacement = NSGridCellPlacementTrailing;

    NSView *container = [NSView new];
    [container addSubview:grid];
    [NSLayoutConstraint activateConstraints:@[
        [grid.leadingAnchor constraintEqualToAnchor:container.leadingAnchor constant:kPadding],
        [grid.trailingAnchor constraintEqualToAnchor:container.trailingAnchor constant:-kPadding],
        [grid.topAnchor constraintEqualToAnchor:container.topAnchor constant:kPadding],
        [grid.bottomAnchor constraintEqualToAnchor:container.bottomAnchor constant:-kPadding],
    ]];

    // the popover takes its size from the initial frame of the view
    NSSize size = grid.fittingSize;
    container.frame = NSMakeRect (0, 0, size.width + kPadding * 2, size.height + kPadding * 2);

    self.view = container;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    [self updateFromSettings];
}

- (void)setSettings:(SpectrogramSettings *)settings {
    _settings = settings;
    if (self.isViewLoaded) {
        [self updateFromSettings];
    }
}

#pragma mark - Settings

- (void)updateFromSettings {
    if (self.settings == nil) {
        return;
    }
    [self.paletteButton selectItemAtIndex:self.settings.palette];
    [self.scaleButton selectItemAtIndex:self.settings.logarithmicScale ? 0 : 1];
    self.scrollSpeedSlider.intValue = self.settings.scrollSpeed;
    [self updateScrollSpeedLabel];
    [self updateFrequencyFields];
    [self updateDbFields];
    [self updateBackgroundColorControls];
}

- (void)updateBackgroundColorControls {
    self.useCustomBackgroundColorButton.state = self.settings.useCustomBackgroundColor ? NSControlStateValueOn : NSControlStateValueOff;
    self.customBackgroundColorWell.enabled = self.settings.useCustomBackgroundColor;
    self.customBackgroundColorWell.color = self.settings.customBackgroundColor ?: VisualizationSettingsUtil.shared.defaultBackgroundColor;
}

- (void)updateScrollSpeedLabel {
    self.scrollSpeedLabel.stringValue = [NSString stringWithFormat:@"%d pt/s", self.settings.scrollSpeed];
}

- (void)updateFrequencyFields {
    self.minFrequencyField.intValue = self.settings.minFrequency;
    self.maxFrequencyField.intValue = self.settings.maxFrequency;
}

- (void)updateDbFields {
    self.dbLowerBoundField.intValue = self.settings.dbLowerBound;
    self.dbUpperBoundField.intValue = self.settings.dbUpperBound;
}

#pragma mark - Actions

- (IBAction)paletteAction:(NSPopUpButton *)sender {
    self.settings.palette = (ddb_spectrogram_palette_t)sender.indexOfSelectedItem;
}

- (IBAction)scaleAction:(NSPopUpButton *)sender {
    self.settings.logarithmicScale = sender.indexOfSelectedItem == 0;
}

- (IBAction)scrollSpeedAction:(NSSlider *)sender {
    self.settings.scrollSpeed = sender.intValue;
    [self updateScrollSpeedLabel];
}

/// Apply the new range only if it makes sense, otherwise restore the fields
- (IBAction)frequencyRangeAction:(id)sender {
    int minFrequency = self.minFrequencyField.intValue;
    int maxFrequency = self.maxFrequencyField.intValue;
    if (minFrequency >= kMinFrequencyBound && minFrequency < maxFrequency && maxFrequency <= kMaxFrequencyBound) {
        self.settings.minFrequency = minFrequency;
        self.settings.maxFrequency = maxFrequency;
    }
    [self updateFrequencyFields];
}

- (IBAction)dbRangeAction:(id)sender {
    int lower = self.dbLowerBoundField.intValue;
    int upper = self.dbUpperBoundField.intValue;
    if (lower >= kMinDbBound && lower < upper && upper <= kMaxDbBound) {
        self.settings.dbLowerBound = lower;
        self.settings.dbUpperBound = upper;
    }
    [self updateDbFields];
}

- (IBAction)useCustomBackgroundColorAction:(NSButton *)sender {
    self.settings.useCustomBackgroundColor = sender.state == NSControlStateValueOn;
    [self updateBackgroundColorControls];
}

- (IBAction)customBackgroundColorWellAction:(NSColorWell *)sender {
    self.settings.customBackgroundColor = sender.color;
}

- (IBAction)resetButtonAction:(id)sender {
    // drop the edit in progress, so that it doesn't overwrite the defaults
    [self.view.window makeFirstResponder:nil];
    [self.settings resetToDefaults];
    [self updateFromSettings];
}

- (IBAction)doneButtonAction:(id)sender {
    // commit the field being edited
    [self.view.window makeFirstResponder:nil];
    [self.popover close];
}

#pragma mark - NSTextFieldDelegate

- (void)controlTextDidEndEditing:(NSNotification *)notification {
    NSTextField *field = notification.object;
    if (field == self.minFrequencyField || field == self.maxFrequencyField) {
        [self frequencyRangeAction:field];
    }
    else if (field == self.dbLowerBoundField || field == self.dbUpperBoundField) {
        [self dbRangeAction:field];
    }
}

@end
