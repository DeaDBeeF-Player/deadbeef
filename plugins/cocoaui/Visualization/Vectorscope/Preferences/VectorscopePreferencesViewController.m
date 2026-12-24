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
#import "VectorscopePreferencesViewController.h"
#import "VisualizationSettingsUtil.h"

static const float kMinGain = 0.25f;
static const float kMaxGain = 8.f;
static const int kMinPersistenceTime = 50;
static const int kMaxPersistenceTime = 2000;
static const int kMaxLineWidth = 8;
static const CGFloat kPadding = 16;

@interface VectorscopePreferencesViewController ()

@property (nonatomic) NSPopUpButton *modeButton;
@property (nonatomic) NSSlider *gainSlider;
@property (nonatomic) NSTextField *gainLabel;
@property (nonatomic) NSButton *persistenceButton;
@property (nonatomic) NSSlider *persistenceTimeSlider;
@property (nonatomic) NSTextField *persistenceTimeLabel;
@property (nonatomic) NSSlider *lineWidthSlider;
@property (nonatomic) NSTextField *lineWidthLabel;
@property (nonatomic) NSButton *showGraticuleButton;
@property (nonatomic) NSButton *showCorrelationButton;
@property (nonatomic) NSButton *useCustomTraceColorButton;
@property (nonatomic) NSColorWell *customTraceColorWell;
@property (nonatomic) NSButton *useCustomBackgroundColorButton;
@property (nonatomic) NSColorWell *customBackgroundColorWell;

@end

@implementation VectorscopePreferencesViewController

#pragma mark - View construction

- (NSTextField *)labelWithString:(NSString *)string {
    NSTextField *label = [NSTextField labelWithString:string];
    label.alignment = NSTextAlignmentRight;
    return label;
}

- (NSStackView *)rowWithViews:(NSArray<NSView *> *)views spacing:(CGFloat)spacing {
    NSStackView *row = [NSStackView stackViewWithViews:views];
    row.orientation = NSUserInterfaceLayoutOrientationHorizontal;
    row.spacing = spacing;
    return row;
}

- (NSColorWell *)colorWellWithAction:(SEL)action {
    NSColorWell *well = [NSColorWell new];
    well.target = self;
    well.action = action;
    [well.widthAnchor constraintEqualToConstant:44].active = YES;
    [well.heightAnchor constraintEqualToConstant:23].active = YES;
    return well;
}

- (void)loadView {
    self.modeButton = [NSPopUpButton new];
    for (int mode = DDB_VECTORSCOPE_LISSAJOUS; mode <= DDB_VECTORSCOPE_GONIOMETER; mode++) {
        [self.modeButton addItemWithTitle:[VectorscopeSettings titleForMode:(ddb_vectorscope_mode_t)mode]];
    }
    self.modeButton.target = self;
    self.modeButton.action = @selector(modeAction:);

    self.gainSlider = [NSSlider sliderWithValue:1 minValue:kMinGain maxValue:kMaxGain target:self action:@selector(gainAction:)];
    [self.gainSlider.widthAnchor constraintEqualToConstant:120].active = YES;
    self.gainLabel = [NSTextField labelWithString:@""];
    [self.gainLabel.widthAnchor constraintEqualToConstant:70].active = YES;

    self.persistenceButton = [NSButton checkboxWithTitle:_(@"Enabled") target:self action:@selector(persistenceAction:)];
    self.persistenceTimeSlider = [NSSlider sliderWithValue:300
                                                  minValue:kMinPersistenceTime
                                                  maxValue:kMaxPersistenceTime
                                                    target:self
                                                    action:@selector(persistenceTimeAction:)];
    [self.persistenceTimeSlider.widthAnchor constraintEqualToConstant:120].active = YES;
    self.persistenceTimeLabel = [NSTextField labelWithString:@""];
    [self.persistenceTimeLabel.widthAnchor constraintEqualToConstant:70].active = YES;

    // 0 is Auto, the rest is the width in pixels
    self.lineWidthSlider = [NSSlider sliderWithValue:0 minValue:0 maxValue:kMaxLineWidth target:self action:@selector(lineWidthAction:)];
    self.lineWidthSlider.numberOfTickMarks = kMaxLineWidth + 1;
    self.lineWidthSlider.allowsTickMarkValuesOnly = YES;
    [self.lineWidthSlider.widthAnchor constraintEqualToConstant:120].active = YES;
    self.lineWidthLabel = [NSTextField labelWithString:@""];
    [self.lineWidthLabel.widthAnchor constraintEqualToConstant:90].active = YES;

    self.showGraticuleButton = [NSButton checkboxWithTitle:_(@"Graticule") target:self action:@selector(showGraticuleAction:)];
    self.showCorrelationButton = [NSButton checkboxWithTitle:_(@"Correlation meter") target:self action:@selector(showCorrelationAction:)];

    self.useCustomTraceColorButton = [NSButton checkboxWithTitle:_(@"Use custom") target:self action:@selector(useCustomTraceColorAction:)];
    self.customTraceColorWell = [self colorWellWithAction:@selector(customTraceColorWellAction:)];

    self.useCustomBackgroundColorButton = [NSButton checkboxWithTitle:_(@"Use custom") target:self action:@selector(useCustomBackgroundColorAction:)];
    self.customBackgroundColorWell = [self colorWellWithAction:@selector(customBackgroundColorWellAction:)];

    NSButton *doneButton = [NSButton buttonWithTitle:_(@"Done") target:self action:@selector(doneButtonAction:)];
    doneButton.keyEquivalent = @"\r";
    NSButton *resetButton = [NSButton buttonWithTitle:_(@"Reset to Defaults") target:self action:@selector(resetButtonAction:)];
    NSStackView *buttonsRow = [self rowWithViews:@[resetButton, doneButton] spacing:8];

    NSGridView *grid = [NSGridView gridViewWithViews:@[
        @[[self labelWithString:_(@"Mode:")], self.modeButton],
        @[[self labelWithString:_(@"Gain:")], [self rowWithViews:@[self.gainSlider, self.gainLabel] spacing:6]],
        @[[self labelWithString:_(@"Persistence:")], self.persistenceButton],
        @[[self labelWithString:_(@"Persistence time:")], [self rowWithViews:@[self.persistenceTimeSlider, self.persistenceTimeLabel] spacing:6]],
        @[[self labelWithString:_(@"Line width:")], [self rowWithViews:@[self.lineWidthSlider, self.lineWidthLabel] spacing:6]],
        @[[self labelWithString:_(@"Show:")], [self rowWithViews:@[self.showGraticuleButton, self.showCorrelationButton] spacing:12]],
        @[[self labelWithString:_(@"Trace color:")], [self rowWithViews:@[self.useCustomTraceColorButton, self.customTraceColorWell] spacing:8]],
        @[[self labelWithString:_(@"Background color:")], [self rowWithViews:@[self.useCustomBackgroundColorButton, self.customBackgroundColorWell] spacing:8]],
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

- (void)setSettings:(VectorscopeSettings *)settings {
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
    [self.modeButton selectItemAtIndex:self.settings.mode];
    self.gainSlider.floatValue = self.settings.gain;
    [self updateGainLabel];
    self.persistenceButton.state = self.settings.persistence ? NSControlStateValueOn : NSControlStateValueOff;
    self.persistenceTimeSlider.intValue = self.settings.persistenceTime;
    [self updatePersistenceControls];
    self.lineWidthSlider.intValue = self.settings.lineWidth;
    [self updateLineWidthLabel];
    self.showGraticuleButton.state = self.settings.showGraticule ? NSControlStateValueOn : NSControlStateValueOff;
    self.showCorrelationButton.state = self.settings.showCorrelation ? NSControlStateValueOn : NSControlStateValueOff;
    [self updateColorControls];
}

- (void)updateGainLabel {
    self.gainLabel.stringValue = [NSString stringWithFormat:@"%.2gx", self.settings.gain];
}

- (void)updateLineWidthLabel {
    if (self.settings.lineWidth > 0) {
        self.lineWidthLabel.stringValue = [NSString stringWithFormat:@"%d px", self.settings.lineWidth];
        return;
    }

    // Auto is 1 point: show what it comes to on this display
    CGFloat scale = self.view.window.backingScaleFactor > 0 ? self.view.window.backingScaleFactor : NSScreen.mainScreen.backingScaleFactor;
    self.lineWidthLabel.stringValue = [NSString stringWithFormat:_(@"Auto (%d px)"), (int)lround (scale)];
}

- (void)updatePersistenceControls {
    self.persistenceTimeSlider.enabled = self.settings.persistence;
    self.persistenceTimeLabel.stringValue = [NSString stringWithFormat:@"%d ms", self.settings.persistenceTime];
}

- (void)updateColorControls {
    self.useCustomTraceColorButton.state = self.settings.useCustomTraceColor ? NSControlStateValueOn : NSControlStateValueOff;
    self.customTraceColorWell.enabled = self.settings.useCustomTraceColor;
    self.customTraceColorWell.color = self.settings.customTraceColor ?: VisualizationSettingsUtil.shared.baseColor;

    self.useCustomBackgroundColorButton.state = self.settings.useCustomBackgroundColor ? NSControlStateValueOn : NSControlStateValueOff;
    self.customBackgroundColorWell.enabled = self.settings.useCustomBackgroundColor;
    self.customBackgroundColorWell.color = self.settings.customBackgroundColor ?: VisualizationSettingsUtil.shared.defaultBackgroundColor;
}

#pragma mark - Actions

- (IBAction)modeAction:(NSPopUpButton *)sender {
    self.settings.mode = (ddb_vectorscope_mode_t)sender.indexOfSelectedItem;
}

- (IBAction)gainAction:(NSSlider *)sender {
    // keep the values round, the slider is not precise enough for more
    float gain = roundf (sender.floatValue * 4) / 4;
    self.settings.gain = MAX (kMinGain, MIN (kMaxGain, gain));
    [self updateGainLabel];
}

- (IBAction)persistenceAction:(NSButton *)sender {
    self.settings.persistence = sender.state == NSControlStateValueOn;
    [self updatePersistenceControls];
}

- (IBAction)persistenceTimeAction:(NSSlider *)sender {
    self.settings.persistenceTime = sender.intValue;
    [self updatePersistenceControls];
}

- (IBAction)lineWidthAction:(NSSlider *)sender {
    self.settings.lineWidth = sender.intValue;
    [self updateLineWidthLabel];
}

- (IBAction)showGraticuleAction:(NSButton *)sender {
    self.settings.showGraticule = sender.state == NSControlStateValueOn;
}

- (IBAction)showCorrelationAction:(NSButton *)sender {
    self.settings.showCorrelation = sender.state == NSControlStateValueOn;
}

- (IBAction)useCustomTraceColorAction:(NSButton *)sender {
    self.settings.useCustomTraceColor = sender.state == NSControlStateValueOn;
    [self updateColorControls];
}

- (IBAction)customTraceColorWellAction:(NSColorWell *)sender {
    self.settings.customTraceColor = sender.color;
}

- (IBAction)useCustomBackgroundColorAction:(NSButton *)sender {
    self.settings.useCustomBackgroundColor = sender.state == NSControlStateValueOn;
    [self updateColorControls];
}

- (IBAction)customBackgroundColorWellAction:(NSColorWell *)sender {
    self.settings.customBackgroundColor = sender.color;
}

- (IBAction)resetButtonAction:(id)sender {
    [self.settings resetToDefaults];
    [self updateFromSettings];
}

- (IBAction)doneButtonAction:(id)sender {
    [self.popover close];
}

@end
