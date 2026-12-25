/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2015 Oleksiy Yakovenko and other contributors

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

#import "ConverterWindowController.h"
#import "DdbShared.h"
#import "DdbTitleFormattingHelpButton.h"
#import "Localization.h"
#import "ScriptableErrorViewer.h"
#import "ScriptableTableDataSource.h"
#import "ScriptableSelectViewController.h"
#import "scriptable_dsp.h"
#import "scriptable_encoder.h"
#include "../converter/converter.h"
#include <deadbeef/deadbeef.h>

extern DB_functions_t *deadbeef;
static NSString *default_format = @"[%tracknumber%. ][%artist% - ]%title%";

#ifdef _WIN32
// The limit of Windows is in UTF-16 units, and each of them can need 3 bytes in UTF-8
#define OUTPUT_PATH_MAX (PATH_MAX * 3)
#else
#define OUTPUT_PATH_MAX PATH_MAX
#endif

static BOOL
_isPathSeparator (char c) {
#ifdef _WIN32
    return c == '/' || c == '\\';
#else
    return c == '/';
#endif
}

// Returns whether the file exists. The input path can be of the same file.
static BOOL
_outputFileExists (const char *outpath, const char *inpath, BOOL *isSameFile) {
#ifdef _WIN32
    *isSameFile = win_same_file (outpath, inpath);
    return win_path_exists (outpath);
#else
    *isSameFile = NO;
    char *real_out = realpath (outpath, NULL);
    if (!real_out) {
        return NO;
    }
    char *real_in = realpath (inpath, NULL);
    *isSameFile = real_in && !strcmp (real_in, real_out);
    free (real_in);
    free (real_out);
    return YES;
#endif
}

static void
_deleteOutputFile (const char *outpath) {
#ifdef _WIN32
    win_unlink (outpath);
#else
    unlink (outpath);
#endif
}

static NSString *
_homeFolder (void) {
#ifdef _WIN32
    char home[OUTPUT_PATH_MAX];
    win_home_dir (home, sizeof (home));
    return @(home);
#else
    return @(getenv ("HOME"));
#endif
}

@interface ConverterWindowController () <ScriptableSelectDelegate,NSTextFieldDelegate,NSTableViewDataSource>

@property (nonatomic) ddb_converter_t *converter_plugin;

@property (nonatomic) NSCondition *overwritePromptCondition;

// conversion context
@property (nonatomic) NSString *outfolder;
@property (nonatomic) NSString *outfile;
@property (nonatomic) int preserve_folder_structure;
@property (nonatomic) int write_to_source_folder;
@property (nonatomic) int output_bps;
@property (nonatomic) int output_is_float;
@property (nonatomic) int overwrite_action;
@property (nonatomic) int cancelled;
@property (nonatomic) NSInteger overwritePromptResult;
@property (nonatomic) BOOL working;
@property (nonatomic) NSInteger bypassSameFormatState;
@property (nonatomic) NSInteger retagAfterCopyState;


@property (nonatomic) ddb_playItem_t **convert_items;
@property (nonatomic) ddb_playlist_t *convert_playlist;
@property (nonatomic) NSInteger convert_items_count;

@property (nonatomic,unsafe_unretained) ddb_dsp_preset_t *dsp_preset;
@property (nonatomic,unsafe_unretained) ddb_encoder_preset_t *encoder_preset;

@property (nonatomic) ScriptableSelectViewController *dspSelectViewController;
@property (nonatomic) ScriptableTableDataSource *dspPresetsDataSource;
@property (weak) IBOutlet NSView *dspPresetSelectorContainer;

@property (nonatomic) ScriptableSelectViewController *encoderSelectViewController;
@property (nonatomic) ScriptableTableDataSource *encoderPresetsDataSource;
@property (weak) IBOutlet NSView *encoderPresetSelectorContainer;

@property (unsafe_unretained) IBOutlet NSTextField *outputFolder;
@property (unsafe_unretained) IBOutlet NSButton *writeToSourceFolder;
@property (unsafe_unretained) IBOutlet NSButton *preserveFolderStructure;
@property (unsafe_unretained) IBOutlet NSButton *bypassSameFormat;
@property (weak) IBOutlet NSButton *retagAfterCopy;
@property (unsafe_unretained) IBOutlet NSTextField *outputFileName;
@property (weak) IBOutlet NSTableView *filenamePreviewTableView;
@property (nonatomic) NSArray<NSString *> *filenamePreviewItems;
@property (unsafe_unretained) IBOutlet NSPopUpButton *outputFormat;
@property (unsafe_unretained) IBOutlet NSPopUpButton *fileExistsAction;
- (IBAction)cancelAction:(id)sender;
- (IBAction)okAction:(id)sender;

- (IBAction)openOutputFolderAction:(id)sender;

- (IBAction)writeToSourceFolderChanged:(id)sender;
- (IBAction)preserveFolderStructureChanged:(id)sender;
- (IBAction)bypassSameFormatChanged:(id)sender;
- (IBAction)retagAfterCopyChanged:(id)sender;
- (IBAction)overwritePromptChanged:(id)sender;
- (IBAction)outputFormatChanged:(id)sender;

@property (strong) IBOutlet NSPanel *progressPanel;
@property (unsafe_unretained) IBOutlet NSTextField *progressText;
@property (unsafe_unretained) IBOutlet NSTextField *progressOutText;
@property (unsafe_unretained) IBOutlet NSTextField *progressNumeric;

@property (unsafe_unretained) IBOutlet NSProgressIndicator *progressBar;
- (IBAction)progressCancelAction:(id)sender;



@end

static NSMutableArray *g_converterControllers;

@implementation ConverterWindowController

- (NSTextField *)converterLabel:(NSString *)text {
    NSTextField *label = [NSTextField labelWithString:text];
    label.translatesAutoresizingMaskIntoConstraints = NO;
    label.alignment = NSTextAlignmentRight;
    label.font = [NSFont systemFontOfSize:10];
    [label setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [label setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];
    return label;
}

- (NSButton *)converterCheckbox:(NSString *)title action:(SEL)action {
    NSButton *button = [NSButton checkboxWithTitle:title target:self action:action];
    button.translatesAutoresizingMaskIntoConstraints = NO;
    button.font = [NSFont systemFontOfSize:10];
    return button;
}

- (NSNibName)windowNibName {
    return @"";
}

- (void)loadWindow {
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
    NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect (196, 240, 625, 303)
                                                   styleMask:styleMask
                                                     backing:NSBackingStoreBuffered
                                                       defer:NO];
    window.title = _(@"Converter");
    window.allowsToolTipsWhenApplicationIsInactive = NO;
    window.autorecalculatesKeyViewLoop = NO;
    window.frameAutosaveName = @"converter";
    DdbOpenWindowCentered (window);
    window.contentMinSize = NSMakeSize (625, 303);

    NSView *contentView = window.contentView;

    // Left column labels
    NSTextField *outputFolderLabel = [self converterLabel:_(@"Output folder:")];
    NSTextField *outputPathLabel = [self converterLabel:_(@"Output path format:")];
    NSTextField *encoderLabel = [self converterLabel:_(@"Encoder:")];
    NSTextField *dspPresetLabel = [self converterLabel:_(@"DSP preset:")];
    NSTextField *outputSampleFormatLabel = [self converterLabel:_(@"Output sample format:")];
    NSTextField *whenFileExistsLabel = [self converterLabel:_(@"When file exists:")];

    NSTextField *outputFolder = [NSTextField textFieldWithString:@""];
    outputFolder.translatesAutoresizingMaskIntoConstraints = NO;
    outputFolder.lineBreakMode = NSLineBreakByClipping;
    outputFolder.cell.scrollable = YES;
    outputFolder.cell.sendsActionOnEndEditing = YES;
    outputFolder.delegate = self;

    NSButton *browseButton = [NSButton buttonWithImage:[NSImage imageNamed:@"btnBrowseTemplate"] target:self action:@selector(openOutputFolderAction:)];
    browseButton.translatesAutoresizingMaskIntoConstraints = NO;
    browseButton.bezelStyle = NSBezelStyleRegularSquare;
    browseButton.bordered = NO;
    browseButton.imagePosition = NSImageOnly;
    browseButton.imageScaling = NSImageScaleProportionallyDown;

    NSButton *writeToSourceFolder = [self converterCheckbox:_(@"Write to source track folder") action:@selector(writeToSourceFolderChanged:)];
    NSButton *preserveFolderStructure = [self converterCheckbox:_(@"Preserve folder structure") action:@selector(preserveFolderStructureChanged:)];
    NSButton *bypassSameFormat = [self converterCheckbox:_(@"Copy if the format is not changing") action:@selector(bypassSameFormatChanged:)];
    NSButton *retagAfterCopy = [self converterCheckbox:_(@"Re-tag after copy") action:@selector(retagAfterCopyChanged:)];

    NSTextField *outputFileName = [NSTextField textFieldWithString:@""];
    outputFileName.translatesAutoresizingMaskIntoConstraints = NO;
    outputFileName.placeholderString = @"[%tracknumber%. ][%artist% - ]%title%";
    outputFileName.toolTip = [NSString stringWithFormat:_(@"Default value: %@"), @"[%tracknumber%. ]%artist% - %title%"];
    outputFileName.lineBreakMode = NSLineBreakByClipping;
    outputFileName.cell.scrollable = YES;
    outputFileName.cell.sendsActionOnEndEditing = YES;
    outputFileName.delegate = self;

    DdbTitleFormattingHelpButton *helpButton = [[DdbTitleFormattingHelpButton alloc] initWithFrame:NSZeroRect];
    helpButton.translatesAutoresizingMaskIntoConstraints = NO;

    NSView *encoderPresetSelectorContainer = [[NSView alloc] initWithFrame:NSMakeRect (134, 126, 205, 22)];
    encoderPresetSelectorContainer.translatesAutoresizingMaskIntoConstraints = NO;

    NSView *dspPresetSelectorContainer = [[NSView alloc] initWithFrame:NSMakeRect (134, 100, 205, 22)];
    dspPresetSelectorContainer.translatesAutoresizingMaskIntoConstraints = NO;

    NSPopUpButton *outputFormat = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    outputFormat.translatesAutoresizingMaskIntoConstraints = NO;
    [outputFormat addItemsWithTitles:@[
        _(@"Keep source format"),
        _(@"8-bit signed int"),
        _(@"16-bit signed int"),
        _(@"24-bit signed int"),
        _(@"32-bit signed int"),
        _(@"32-bit float"),
    ]];
    outputFormat.target = self;
    outputFormat.action = @selector(outputFormatChanged:);

    NSPopUpButton *fileExistsAction = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    fileExistsAction.translatesAutoresizingMaskIntoConstraints = NO;
    [fileExistsAction addItemsWithTitles:@[_(@"Skip"), _(@"Prompt"), _(@"Overwrite")]];
    fileExistsAction.target = self;
    fileExistsAction.action = @selector(overwritePromptChanged:);

    // Preview table
    NSScrollView *previewScrollView = [[NSScrollView alloc] initWithFrame:NSMakeRect (350, 52, 255, 233)];
    previewScrollView.translatesAutoresizingMaskIntoConstraints = NO;
    previewScrollView.hasVerticalScroller = YES;
    previewScrollView.hasHorizontalScroller = YES;
    previewScrollView.autohidesScrollers = YES;
    previewScrollView.borderType = NSBezelBorder;

    NSTableView *previewTableView = [[NSTableView alloc] initWithFrame:NSMakeRect (0, 0, 253, 215)];
    previewTableView.columnAutoresizingStyle = NSTableViewFirstColumnOnlyAutoresizingStyle;
    previewTableView.usesAlternatingRowBackgroundColors = YES;
    previewTableView.allowsColumnReordering = NO;
    previewTableView.allowsMultipleSelection = NO;
    previewTableView.rowHeight = 17;
    previewTableView.rowSizeStyle = NSTableViewRowSizeStyleCustom;
    previewTableView.intercellSpacing = NSMakeSize (3, 2);
    previewTableView.dataSource = self;

    NSTableColumn *previewCol = [[NSTableColumn alloc] initWithIdentifier:@"preview"];
    previewCol.title = _(@"Preview");
    previewCol.editable = NO;
    previewCol.width = 250;
    previewCol.minWidth = 40;
    previewCol.maxWidth = 1000;
    previewCol.resizingMask = NSTableColumnAutoresizingMask | NSTableColumnUserResizingMask;
    [previewTableView addTableColumn:previewCol];

    previewScrollView.documentView = previewTableView;

    NSButton *cancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(cancelAction:)];
    cancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    cancelButton.keyEquivalent = @"\033";

    NSButton *convertButton = [NSButton buttonWithTitle:_(@"Convert") target:self action:@selector(okAction:)];
    convertButton.translatesAutoresizingMaskIntoConstraints = NO;
    convertButton.keyEquivalent = @"\r";

    [contentView addSubview:previewScrollView];
    [contentView addSubview:convertButton];
    [contentView addSubview:cancelButton];
    [contentView addSubview:outputFolderLabel];
    [contentView addSubview:outputFolder];
    [contentView addSubview:browseButton];
    [contentView addSubview:writeToSourceFolder];
    [contentView addSubview:preserveFolderStructure];
    [contentView addSubview:bypassSameFormat];
    [contentView addSubview:retagAfterCopy];
    [contentView addSubview:outputPathLabel];
    [contentView addSubview:outputFileName];
    [contentView addSubview:helpButton];
    [contentView addSubview:encoderLabel];
    [contentView addSubview:encoderPresetSelectorContainer];
    [contentView addSubview:dspPresetLabel];
    [contentView addSubview:dspPresetSelectorContainer];
    [contentView addSubview:outputSampleFormatLabel];
    [contentView addSubview:outputFormat];
    [contentView addSubview:whenFileExistsLabel];
    [contentView addSubview:fileExistsAction];

    NSLayoutConstraint *splitBalance = [previewScrollView.leadingAnchor constraintEqualToAnchor:contentView.centerXAnchor constant:10];
    splitBalance.priority = NSLayoutPriorityDefaultLow;

    [NSLayoutConstraint activateConstraints:@[
        [outputFolderLabel.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [outputFolderLabel.widthAnchor constraintEqualToConstant:110],
        [outputFolderLabel.firstBaselineAnchor constraintEqualToAnchor:outputFolder.firstBaselineAnchor],

        [outputFolder.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:18],
        [outputFolder.leadingAnchor constraintEqualToAnchor:outputFolderLabel.trailingAnchor constant:8],
        [outputFolder.widthAnchor constraintGreaterThanOrEqualToConstant:200],

        [browseButton.centerYAnchor constraintEqualToAnchor:outputFolder.centerYAnchor],
        [browseButton.trailingAnchor constraintEqualToAnchor:helpButton.trailingAnchor],

        [writeToSourceFolder.topAnchor constraintEqualToAnchor:outputFolder.bottomAnchor constant:9],
        [writeToSourceFolder.leadingAnchor constraintEqualToAnchor:outputFolder.leadingAnchor],
        [writeToSourceFolder.trailingAnchor constraintEqualToAnchor:outputFolder.trailingAnchor],

        [preserveFolderStructure.topAnchor constraintEqualToAnchor:writeToSourceFolder.bottomAnchor constant:7],
        [preserveFolderStructure.leadingAnchor constraintEqualToAnchor:writeToSourceFolder.leadingAnchor],
        [preserveFolderStructure.trailingAnchor constraintEqualToAnchor:writeToSourceFolder.trailingAnchor],

        [bypassSameFormat.topAnchor constraintEqualToAnchor:preserveFolderStructure.bottomAnchor constant:6],
        [bypassSameFormat.leadingAnchor constraintEqualToAnchor:preserveFolderStructure.leadingAnchor],
        [bypassSameFormat.trailingAnchor constraintEqualToAnchor:preserveFolderStructure.trailingAnchor],

        [retagAfterCopy.topAnchor constraintEqualToAnchor:bypassSameFormat.bottomAnchor constant:6],
        [retagAfterCopy.leadingAnchor constraintEqualToAnchor:bypassSameFormat.leadingAnchor constant:20],
        [retagAfterCopy.trailingAnchor constraintEqualToAnchor:bypassSameFormat.trailingAnchor],

        [outputFileName.topAnchor constraintEqualToAnchor:retagAfterCopy.bottomAnchor constant:8],
        [outputFileName.leadingAnchor constraintEqualToAnchor:outputFolder.leadingAnchor],
        [outputFileName.trailingAnchor constraintEqualToAnchor:outputFolder.trailingAnchor],
        [outputPathLabel.leadingAnchor constraintEqualToAnchor:outputFolderLabel.leadingAnchor],
        [outputPathLabel.trailingAnchor constraintEqualToAnchor:outputFolderLabel.trailingAnchor],
        [outputPathLabel.firstBaselineAnchor constraintEqualToAnchor:outputFileName.firstBaselineAnchor],

        [helpButton.leadingAnchor constraintEqualToAnchor:outputFileName.trailingAnchor constant:4],
        [helpButton.centerYAnchor constraintEqualToAnchor:outputFileName.centerYAnchor],

        [encoderPresetSelectorContainer.topAnchor constraintEqualToAnchor:outputFileName.bottomAnchor constant:3],
        [encoderPresetSelectorContainer.leadingAnchor constraintEqualToAnchor:outputFileName.leadingAnchor],
        [encoderPresetSelectorContainer.trailingAnchor constraintEqualToAnchor:helpButton.trailingAnchor],
        [encoderPresetSelectorContainer.heightAnchor constraintEqualToConstant:22],
        [encoderLabel.leadingAnchor constraintEqualToAnchor:outputFolderLabel.leadingAnchor],
        [encoderLabel.trailingAnchor constraintEqualToAnchor:outputFolderLabel.trailingAnchor],
        [encoderLabel.centerYAnchor constraintEqualToAnchor:encoderPresetSelectorContainer.centerYAnchor],

        [dspPresetSelectorContainer.topAnchor constraintEqualToAnchor:encoderPresetSelectorContainer.bottomAnchor constant:4],
        [dspPresetSelectorContainer.leadingAnchor constraintEqualToAnchor:encoderPresetSelectorContainer.leadingAnchor],
        [dspPresetSelectorContainer.trailingAnchor constraintEqualToAnchor:encoderPresetSelectorContainer.trailingAnchor],
        [dspPresetSelectorContainer.heightAnchor constraintEqualToConstant:22],
        [dspPresetLabel.leadingAnchor constraintEqualToAnchor:outputFolderLabel.leadingAnchor],
        [dspPresetLabel.trailingAnchor constraintEqualToAnchor:outputFolderLabel.trailingAnchor],
        [dspPresetLabel.centerYAnchor constraintEqualToAnchor:dspPresetSelectorContainer.centerYAnchor],

        [outputFormat.topAnchor constraintEqualToAnchor:dspPresetSelectorContainer.bottomAnchor constant:4],
        [outputFormat.leadingAnchor constraintEqualToAnchor:outputFolder.leadingAnchor],
        [outputSampleFormatLabel.leadingAnchor constraintEqualToAnchor:outputFolderLabel.leadingAnchor],
        [outputSampleFormatLabel.trailingAnchor constraintEqualToAnchor:outputFolderLabel.trailingAnchor],
        [outputSampleFormatLabel.firstBaselineAnchor constraintEqualToAnchor:outputFormat.firstBaselineAnchor],

        [fileExistsAction.topAnchor constraintEqualToAnchor:outputFormat.bottomAnchor constant:4],
        [fileExistsAction.leadingAnchor constraintEqualToAnchor:outputFormat.leadingAnchor],
        [fileExistsAction.trailingAnchor constraintEqualToAnchor:outputFormat.trailingAnchor],
        [whenFileExistsLabel.leadingAnchor constraintEqualToAnchor:outputFolderLabel.leadingAnchor],
        [whenFileExistsLabel.trailingAnchor constraintEqualToAnchor:outputFolderLabel.trailingAnchor],
        [whenFileExistsLabel.firstBaselineAnchor constraintEqualToAnchor:fileExistsAction.firstBaselineAnchor],

        [previewScrollView.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:18],
        [previewScrollView.leadingAnchor constraintEqualToAnchor:helpButton.trailingAnchor constant:11],
        [previewScrollView.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [previewScrollView.widthAnchor constraintGreaterThanOrEqualToConstant:220],
        splitBalance,

        [convertButton.topAnchor constraintEqualToAnchor:previewScrollView.bottomAnchor constant:11],
        [convertButton.trailingAnchor constraintEqualToAnchor:previewScrollView.trailingAnchor],
        [convertButton.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-20],
        [convertButton.leadingAnchor constraintEqualToAnchor:cancelButton.trailingAnchor constant:12],

        [cancelButton.topAnchor constraintEqualToAnchor:convertButton.topAnchor],
    ]];

    // Progress Panel
    NSWindowStyleMask panelStyleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable | NSWindowStyleMaskUtilityWindow;
    NSPanel *progressPanel = [[NSPanel alloc] initWithContentRect:NSMakeRect (560, 411, 397, 104)
                                                        styleMask:panelStyleMask
                                                          backing:NSBackingStoreBuffered
                                                            defer:NO];
    progressPanel.title = _(@"Converting…");
    progressPanel.allowsToolTipsWhenApplicationIsInactive = NO;
    progressPanel.autorecalculatesKeyViewLoop = NO;
    progressPanel.hidesOnDeactivate = YES;
    progressPanel.releasedWhenClosed = NO;
    progressPanel.frameAutosaveName = @"converterProgress";
    DdbOpenWindowCentered (progressPanel);
    progressPanel.contentMinSize = NSMakeSize (397, 104);

    NSView *panelContent = progressPanel.contentView;

    NSTextField *progressText = [NSTextField textFieldWithString:@""];
    progressText.translatesAutoresizingMaskIntoConstraints = NO;
    progressText.editable = NO;
    progressText.font = [NSFont systemFontOfSize:9];
    progressText.lineBreakMode = NSLineBreakByTruncatingHead;
    progressText.usesSingleLineMode = YES;
    progressText.allowsEditingTextAttributes = NO;

    NSTextField *progressOutText = [NSTextField textFieldWithString:@""];
    progressOutText.translatesAutoresizingMaskIntoConstraints = NO;
    progressOutText.editable = NO;
    progressOutText.font = [NSFont systemFontOfSize:9];
    progressOutText.lineBreakMode = NSLineBreakByTruncatingHead;
    progressOutText.usesSingleLineMode = YES;
    progressOutText.allowsEditingTextAttributes = NO;

    NSButton *progressCancelButton = [NSButton buttonWithImage:[NSImage imageNamed:NSImageNameStopProgressTemplate] target:self action:@selector(progressCancelAction:)];
    progressCancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    progressCancelButton.bezelStyle = NSBezelStyleInline;
    progressCancelButton.imagePosition = NSImageOnly;
    progressCancelButton.keyEquivalent = @"\033";

    NSProgressIndicator *progressBar = [[NSProgressIndicator alloc] initWithFrame:NSZeroRect];
    progressBar.translatesAutoresizingMaskIntoConstraints = NO;
    progressBar.style = NSProgressIndicatorStyleBar;
    progressBar.indeterminate = NO;
    progressBar.minValue = 0;
    progressBar.maxValue = 100;

    NSTextField *progressNumeric = [NSTextField labelWithString:@""];
    progressNumeric.translatesAutoresizingMaskIntoConstraints = NO;
    progressNumeric.alignment = NSTextAlignmentCenter;

    [panelContent addSubview:progressText];
    [panelContent addSubview:progressOutText];
    [panelContent addSubview:progressCancelButton];
    [panelContent addSubview:progressBar];
    [panelContent addSubview:progressNumeric];

    [NSLayoutConstraint activateConstraints:@[
        [progressText.topAnchor constraintEqualToAnchor:panelContent.topAnchor constant:20],
        [progressText.leadingAnchor constraintEqualToAnchor:panelContent.leadingAnchor constant:20],

        [progressCancelButton.leadingAnchor constraintEqualToAnchor:progressText.trailingAnchor constant:8],
        [progressCancelButton.trailingAnchor constraintEqualToAnchor:panelContent.trailingAnchor constant:-15],
        [progressCancelButton.centerYAnchor constraintEqualToAnchor:progressText.centerYAnchor],
        [progressCancelButton.widthAnchor constraintEqualToConstant:21],

        [progressOutText.topAnchor constraintEqualToAnchor:progressText.bottomAnchor constant:5],
        [progressOutText.leadingAnchor constraintEqualToAnchor:progressText.leadingAnchor],
        [progressOutText.trailingAnchor constraintEqualToAnchor:progressText.trailingAnchor],

        [progressBar.topAnchor constraintEqualToAnchor:progressOutText.bottomAnchor constant:8],
        [progressBar.leadingAnchor constraintEqualToAnchor:panelContent.leadingAnchor constant:20],
        [progressBar.bottomAnchor constraintEqualToAnchor:panelContent.bottomAnchor constant:-19],

        [progressNumeric.leadingAnchor constraintEqualToAnchor:progressBar.trailingAnchor constant:6],
        [progressNumeric.trailingAnchor constraintEqualToAnchor:panelContent.trailingAnchor constant:-13],
        [progressNumeric.centerYAnchor constraintEqualToAnchor:progressBar.centerYAnchor],
        [progressNumeric.widthAnchor constraintEqualToConstant:66],
    ]];

    self.outputFolder = outputFolder;
    self.writeToSourceFolder = writeToSourceFolder;
    self.preserveFolderStructure = preserveFolderStructure;
    self.bypassSameFormat = bypassSameFormat;
    self.retagAfterCopy = retagAfterCopy;
    self.outputFileName = outputFileName;
    self.encoderPresetSelectorContainer = encoderPresetSelectorContainer;
    self.dspPresetSelectorContainer = dspPresetSelectorContainer;
    self.outputFormat = outputFormat;
    self.fileExistsAction = fileExistsAction;
    self.filenamePreviewTableView = previewTableView;
    self.progressPanel = progressPanel;
    self.progressText = progressText;
    self.progressOutText = progressOutText;
    self.progressBar = progressBar;
    self.progressNumeric = progressNumeric;
    self.window = window;
}

- (void)windowDidLoad {
    [super windowDidLoad];

    // Implement this method to handle any initialization after your window controller's window has been loaded from its nib file.
    self.converter_plugin = (ddb_converter_t *)deadbeef->plug_get_for_id ("converter");

    [self initializeWidgets];
    self.window.delegate = self;

    self.dspPresetsDataSource = [ScriptableTableDataSource dataSourceWithScriptable:scriptableDspRoot(deadbeef->get_shared_scriptable_root())];
    self.dspSelectViewController.dataSource = self.dspPresetsDataSource;
    self.dspSelectViewController = [ScriptableSelectViewController new];
    self.dspSelectViewController.view.frame = self.dspPresetSelectorContainer.bounds;
    [_dspPresetSelectorContainer addSubview:self.dspSelectViewController.view];
    self.dspSelectViewController.dataSource = self.dspPresetsDataSource;
    self.dspSelectViewController.delegate = self;
    self.dspSelectViewController.errorViewer = ScriptableErrorViewer.sharedInstance;

    char dsp_preset_name[100];
    deadbeef->conf_get_str ("converter.dsp_preset_name", "", dsp_preset_name, sizeof(dsp_preset_name));
    scriptableItem_t *dspPreset = scriptableItemSubItemForName(scriptableDspRoot(deadbeef->get_shared_scriptable_root()), dsp_preset_name);
    if (dspPreset) {
        [self.dspSelectViewController selectItem:dspPreset];
    }

    self.encoderPresetsDataSource = [ScriptableTableDataSource dataSourceWithScriptable:scriptableEncoderRoot(deadbeef->get_shared_scriptable_root())];
    self.encoderSelectViewController.dataSource = self.dspPresetsDataSource;

    self.encoderSelectViewController = [ScriptableSelectViewController new];
    self.encoderSelectViewController.view.frame = self.encoderPresetSelectorContainer.bounds;
    [self.encoderPresetSelectorContainer addSubview:self.encoderSelectViewController.view];
    self.encoderSelectViewController.dataSource = self.encoderPresetsDataSource;
    self.encoderSelectViewController.delegate = self;
    self.encoderSelectViewController.errorViewer = ScriptableErrorViewer.sharedInstance;

    char enc_preset_name[100];
    deadbeef->conf_get_str ("converter.encoder_preset_name", "", enc_preset_name, sizeof(enc_preset_name));
    scriptableItem_t *encPreset = scriptableItemSubItemForName(scriptableEncoderRoot(deadbeef->get_shared_scriptable_root()), enc_preset_name);
    if (encPreset) {
        [self.encoderSelectViewController selectItem:encPreset];
    }

}

- (void)dealloc {
    [self reset];
}

- (void)initializeWidgets {
    deadbeef->conf_lock ();
    const char *out_folder = deadbeef->conf_get_str_fast ("converter.output_folder", "");
    self.outputFolder.stringValue = out_folder[0] ? @(out_folder) : _homeFolder ();
    self.outputFileName.stringValue = @(deadbeef->conf_get_str_fast ("converter.output_file", ""));
    self.preserveFolderStructure.state = deadbeef->conf_get_int ("converter.preserve_folder_structure", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.bypassSameFormat.state = deadbeef->conf_get_int ("converter.bypass_same_format", 0);
    self.retagAfterCopy.state = deadbeef->conf_get_int ("converter.retag_after_copy", 0);
    self.retagAfterCopy.enabled = self.bypassSameFormat.state == NSControlStateValueOn;

    int write_to_source_folder = deadbeef->conf_get_int ("converter.write_to_source_folder", 0);
    self.writeToSourceFolder.state = write_to_source_folder ? NSControlStateValueOn : NSControlStateValueOff;
    self.outputFolder.enabled = !write_to_source_folder;
    self.preserveFolderStructure.enabled = !write_to_source_folder;

    [_fileExistsAction selectItemAtIndex:deadbeef->conf_get_int ("converter.overwrite_action", 0)];
    deadbeef->conf_unlock ();

    [_outputFormat selectItemAtIndex:deadbeef->conf_get_int ("converter.output_format", 0)];
    [_fileExistsAction selectItemAtIndex:deadbeef->conf_get_int ("converter.overwrite_action", 0)];
}

- (void)outputFolderDidChange {
    [self updateFilenamesPreview];
    deadbeef->conf_set_str ("converter.output_folder", _outputFolder.stringValue.UTF8String);
    deadbeef->conf_save ();
}

// The folder in the text field, or the home folder when it's empty
- (NSString *)selectedOutputFolder {
    NSString *folder = _outputFolder.stringValue;
    return folder.length > 0 ? folder : _homeFolder ();
}

- (void)controlTextDidChange:(NSNotification *)notification {
    NSTextField *textField = notification.object;
    if (textField == self.outputFolder) {
        [self outputFolderDidChange];
    }
    else if (textField == self.outputFileName) {
        [self updateFilenamesPreview];
        deadbeef->conf_set_str ("converter.output_file", _outputFileName.stringValue.UTF8String);
        deadbeef->conf_save ();
    }
}

- (IBAction)preserveFolderStructureChanged:(id)sender {
    [self updateFilenamesPreview];
    deadbeef->conf_set_int ("converter.preserve_folder_structure", self.preserveFolderStructure.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

- (IBAction)bypassSameFormatChanged:(id)sender {
    deadbeef->conf_set_int ("converter.bypass_same_format", self.bypassSameFormat.state == NSControlStateValueOn);
    deadbeef->conf_save ();

    self.retagAfterCopy.enabled = self.bypassSameFormat.state == NSControlStateValueOn;
}

- (IBAction)retagAfterCopyChanged:(id)sender {
    deadbeef->conf_set_int ("converter.retag_after_copy", self.retagAfterCopy.state == NSControlStateValueOn);
    deadbeef->conf_save ();
}

-(void)updateFilenamesPreview {
    NSMutableArray *convert_items_preview = [NSMutableArray arrayWithCapacity:_convert_items_count];


    NSInteger selectedEncoderPreset = self.encoderSelectViewController.indexOfSelectedItem;
    if (selectedEncoderPreset == -1) {
        return;
    }
    scriptableItem_t *preset = scriptableItemChildAtIndex(scriptableEncoderRoot(deadbeef->get_shared_scriptable_root()), (unsigned int)selectedEncoderPreset);
    ddb_encoder_preset_t *encoder_preset = self.converter_plugin->encoder_preset_alloc();
    scriptableEncoderPresetToConverterEncoderPreset(preset, encoder_preset);

    NSString *outfile = _outputFileName.stringValue;

    if ([outfile isEqual:@""]) {
        outfile = default_format;
    }

    for (int n = 0; n < self.convert_items_count; n++) {
        DB_playItem_t *it = self.convert_items[n];
        if (it) {
            char outpath[OUTPUT_PATH_MAX];

            self.converter_plugin->get_output_path2 (it, self.convert_playlist, self.selectedOutputFolder.UTF8String, outfile.UTF8String, encoder_preset, self.preserveFolderStructure.state == NSControlStateValueOn, "", self.writeToSourceFolder.state == NSControlStateValueOn, outpath, sizeof (outpath));

            [convert_items_preview addObject:@(outpath)];
        }
    }

    self.filenamePreviewItems = convert_items_preview;
    [self.filenamePreviewTableView reloadData];
}

- (IBAction)writeToSourceFolderChanged:(NSButton *)sender {
    [self updateFilenamesPreview];
    int active = sender.state == NSControlStateValueOn;
    deadbeef->conf_set_int ("converter.write_to_source_folder", active);
    deadbeef->conf_save ();
    self.outputFolder.enabled = !active;
    self.preserveFolderStructure.enabled = !active;
}


- (IBAction)overwritePromptChanged:(id)sender {
    deadbeef->conf_set_int ("converter.overwrite_action", (int)_fileExistsAction.indexOfSelectedItem);
    deadbeef->conf_save ();
}

- (IBAction)outputFormatChanged:(id)sender {
    deadbeef->conf_set_int ("converter.output_format", (int)_outputFormat.indexOfSelectedItem);
    deadbeef->conf_save ();
}

- (IBAction)progressCancelAction:(id)sender {
    self.cancelled = YES;
}

- (void)reset {
    if (_convert_items) {
        for (NSInteger n = 0; n < self.convert_items_count; n++) {
            deadbeef->pl_item_unref (_convert_items[n]);
        }
        free (_convert_items);
        self.convert_items = NULL;
    }
    self.convert_items_count = 0;

    if (_convert_playlist) {
        deadbeef->plt_unref (_convert_playlist);
        self.convert_playlist = NULL;
    }

    self.outfolder = nil;
    self.outfile = nil;

    if (self.encoder_preset) {
        self.encoder_preset = NULL;
    }
    if (self.dsp_preset) {
        self.dsp_preset = NULL;
    }
}

- (void)runWithTracks:(ddb_playItem_t **)tracks count:(NSInteger)count playlist:(ddb_playlist_t *)plt {
    if (self.converter_plugin) {
        [self initializeWidgets];
    }
    [self showWindow:self];
    [self.window makeKeyWindow];

    // reinit everything
    [self reset];

    if (plt) {
        deadbeef->plt_ref (plt);
        self.convert_playlist = plt;
    }

    // store list of tracks
    self.convert_items_count = count;
    self.convert_items = calloc (count, sizeof (ddb_playItem_t *));

    for (NSInteger i = 0; i < count; i++) {
        ddb_playItem_t *it = tracks[i];
        deadbeef->pl_item_ref (it);
        self.convert_items[i] = it;
    }

    [self updateFilenamesPreview];
}


- (void)converterFinished:(id)instance withResult:(int)result {
    if (g_converterControllers) {
        [g_converterControllers removeObject:instance];
    }
}

- (IBAction)cancelAction:(id)sender {
    [self.window close];
}

- (void)windowWillClose:(NSNotification *)notification {
    if (!self.working) {
        [self converterFinished:self withResult:0];
    }
}

- (IBAction)openOutputFolderAction:(id)sender {
    NSOpenPanel *panel = [NSOpenPanel openPanel];

    panel.canChooseDirectories = YES;
    panel.canChooseFiles = NO;
    panel.allowsMultipleSelection = NO;
    panel.message = _(@"Choose Output Folder");

    // Display the panel attached to the document's window.
    [panel beginSheetModalForWindow:self.window completionHandler:^(NSInteger result){
        if (result == NSModalResponseOK) {
            NSURL * url = panel.URL;
            self.outputFolder.stringValue =  url.path;
            [self outputFolderDidChange];
        }
    }];
}

- (void)setEncoder_preset:(ddb_encoder_preset_t *)encoder_preset {
    if (_encoder_preset) {
        self.converter_plugin->encoder_preset_free (_encoder_preset);
    }
    _encoder_preset = encoder_preset;
}

- (void)setDsp_preset:(ddb_dsp_preset_t *)dsp_preset {
    if (_dsp_preset) {
        self.converter_plugin->dsp_preset_free (_dsp_preset);
    }
    _dsp_preset = dsp_preset;
}

- (IBAction)okAction:(id)sender {
    self.outfolder = self.selectedOutputFolder;

    self.outfile = _outputFileName.stringValue;

    if ([self.outfile isEqual:@""]) {
        self.outfile = default_format;
    }

    self.preserve_folder_structure = self.preserveFolderStructure.state == NSControlStateValueOn;

    self.write_to_source_folder = self.writeToSourceFolder.state == NSControlStateValueOn;

    self.overwrite_action = (int)_fileExistsAction.indexOfSelectedItem;

    int selected_format = (int)_outputFormat.indexOfSelectedItem;
    switch (selected_format) {
        case 1 ... 4:
            self.output_bps = selected_format * 8;
            self.output_is_float = 0;
            break;
        case 5:
            self.output_bps = 32;
            self.output_is_float = 1;
            break;
        default:
            self.output_bps = -1; // same as input, or encoder default
            break;
    }

    NSInteger selectedEncoderPreset = self.encoderSelectViewController.indexOfSelectedItem;
    if (selectedEncoderPreset != -1) {
        scriptableItem_t *preset = scriptableItemChildAtIndex(scriptableEncoderRoot(deadbeef->get_shared_scriptable_root()), (unsigned int)selectedEncoderPreset);
        self.encoder_preset = self.converter_plugin->encoder_preset_alloc();
        scriptableEncoderPresetToConverterEncoderPreset(preset, self.encoder_preset);
    }


    if (!self.encoder_preset) {
        NSAlert *alert = [NSAlert new];
        [alert addButtonWithTitle:_(@"OK")];
        alert.messageText = _(@"Encoder is not selected.");
        alert.informativeText = _(@"Please select one of the encoders from the list.");
        alert.alertStyle = NSAlertStyleCritical;
        [alert beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse returnCode) {
        }];

        return;
    }

    NSInteger selectedDspPreset = self.dspSelectViewController.indexOfSelectedItem;
    if (selectedDspPreset != -1) {
        scriptableItem_t *preset = scriptableItemChildAtIndex(scriptableDspRoot(deadbeef->get_shared_scriptable_root()), (unsigned int)selectedDspPreset);
        ddb_dsp_context_t *chain = scriptableDspConfigToDspChain(preset);
        if (chain) {
            self.dsp_preset = self.converter_plugin->dsp_preset_alloc ();
            self.dsp_preset->chain = chain;
        }
    }

    self.cancelled = NO;
    self.window.isVisible = NO;

    self.progressText.stringValue = @"";
    self.progressOutText.stringValue = @"";
    self.progressNumeric.stringValue = @"";
    self.progressBar.minValue = 0;
    self.progressBar.maxValue = self.convert_items_count-1;
    self.progressBar.doubleValue = 0;
    self.progressPanel.isVisible = YES;

    self.working = YES;

    self.bypassSameFormatState = self.bypassSameFormat.state;
    self.retagAfterCopyState = self.retagAfterCopy.state;

    dispatch_queue_t aQueue = dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0);
    dispatch_async(aQueue, ^{
        [self converterWorker];
    });
}

- (void)converterWorker {
    deadbeef->background_job_increment ();

    char root[2000] = "";
    size_t rootlen = 0;
    // prepare for preserving folder struct
    if (self.preserve_folder_structure && self.convert_items_count >= 1) {
        // start with the 1st track path
        deadbeef->pl_get_meta (_convert_items[0], ":URI", root, sizeof (root));
        char *sep = root + strlen (root);
        while (sep > root && !_isPathSeparator (*sep)) {
            sep--;
        }
        if (_isPathSeparator (*sep)) {
            *sep = 0;
        }
        // reduce
        rootlen = strlen (root);
        for (int n = 1; n < self.convert_items_count; n++) {
            deadbeef->pl_lock ();
            const char *path = deadbeef->pl_find_meta (_convert_items[n], ":URI");
            if (strncmp (path, root, rootlen)) {
                // find where path splits
                char *r = root;
                while (*path && *r) {
                    if (*path != *r) {
                        // find new separator
                        while (r > root && !_isPathSeparator (*r)) {
                            r--;
                        }
                        *r = 0;
                        rootlen = r-root;
                        break;
                    }
                    path++;
                    r++;
                }
            }
            deadbeef->pl_unlock ();
        }
    }

    ddb_converter_settings_t settings = {
        .output_bps = self.output_bps,
        .output_is_float = self.output_is_float,
        .encoder_preset = self.encoder_preset,
        .dsp_preset = self.dsp_preset,
        .bypass_conversion_on_same_format = (self.bypassSameFormatState == NSControlStateValueOn),
        .rewrite_tags_after_copy = (self.retagAfterCopyState == NSControlStateValueOn),
    };

    for (int n = 0; n < self.convert_items_count; n++) {
        deadbeef->pl_lock ();
        NSString *text = @(deadbeef->pl_find_meta (_convert_items[n], ":URI"));
        deadbeef->pl_unlock ();
        char outpath[OUTPUT_PATH_MAX];
        self.converter_plugin->get_output_path2 (_convert_items[n], self.convert_playlist, (self.outfolder).UTF8String, (self.outfile).UTF8String, self.encoder_preset, self.preserve_folder_structure, root, self.write_to_source_folder, outpath, sizeof (outpath));
        NSString *nsoutpath = @(outpath);

        dispatch_async(dispatch_get_main_queue(), ^{
            self.progressBar.doubleValue = n;
            self.progressText.stringValue = text;
            self.progressOutText.stringValue = nsoutpath;
            self.progressNumeric.stringValue = [NSString stringWithFormat:@"%d/%d", n+1, (int)self.convert_items_count];
        });

        int skip = 0;
        BOOL isSameFile = NO;
        if (_outputFileExists (outpath, text.UTF8String, &isSameFile)) {
            skip = 1;
            if (isSameFile) {
                fprintf (stderr, "converter: destination file is the same as source file, skipping\n");
            }
            else if (self.overwrite_action == 2) {
                _deleteOutputFile (outpath);
                skip = 0;
            }
            else if (self.overwrite_action == 1) {
                NSInteger result = [self overwritePrompt:@(outpath)];
                if (result == NSAlertSecondButtonReturn) {
                    _deleteOutputFile (outpath);
                    skip = 0;
                }
                else if (result == NSAlertThirdButtonReturn) {
                    self.cancelled = YES;
                }
            }
        }

        if (!skip) {
            self.converter_plugin->convert2 (&settings, self.convert_items[n], outpath, &_cancelled);
        }
        if (self.cancelled) {
            break;
        }
    }
    dispatch_async(dispatch_get_main_queue(), ^{
        [self.progressPanel close];
        [self converterFinished:self withResult:1];
    });

    deadbeef->background_job_decrement ();

    self.working = NO;
}

- (NSInteger)overwritePrompt:(NSString *)path {
    self.overwritePromptCondition = [NSCondition new];
    self.overwritePromptResult = 0;
    dispatch_sync(dispatch_get_main_queue(), ^{
        NSAlert *alert = [NSAlert new];
        [alert addButtonWithTitle:_(@"No")];
        [alert addButtonWithTitle:_(@"Yes")];
        // Escape is set explicitly: AppKit gives it only to a button with the English title "Cancel"
        [alert addButtonWithTitle:_(@"Cancel")].keyEquivalent = @"\033";
        alert.messageText = _(@"The file already exists. Overwrite?");
        alert.informativeText = path;
        alert.alertStyle = NSAlertStyleCritical;

        [alert beginSheetModalForWindow:_progressPanel completionHandler:^(NSModalResponse returnCode) {
            [self.overwritePromptCondition lock];
            self.overwritePromptResult = returnCode;
            [self.overwritePromptCondition signal];
            [self.overwritePromptCondition unlock];
        }];
    });

    [self.overwritePromptCondition lock];
    // The answer can be there already: on Windows the alert is modal, and ends before dispatch_sync returns
    while (self.overwritePromptResult == 0) {
        [self.overwritePromptCondition wait];
    }
    [self.overwritePromptCondition unlock];
    self.overwritePromptCondition = nil;
    return self.overwritePromptResult;
}

+ (void)runConverterWithTracks:(ddb_playItem_t **)tracks count:(NSInteger)count playlist:(ddb_playlist_t *)plt {
    ConverterWindowController *conv = [ConverterWindowController new];

    if (!g_converterControllers) {
        g_converterControllers = [NSMutableArray new];
    }
    [g_converterControllers addObject:conv];
    [conv runWithTracks:tracks count:count playlist:plt];
}

+ (void)cleanup {
    g_converterControllers = nil;
}

#pragma mark - ScriptableSelectDelegate

- (void)scriptableSelectItemSelected:(nonnull scriptableItem_t *)item {
    if (scriptableItemParent(item) == scriptableEncoderRoot(deadbeef->get_shared_scriptable_root())) {
        const char *name = scriptableItemPropertyValueForKey(item, "name");
        deadbeef->conf_set_str ("converter.encoder_preset_name", name);
        [self updateFilenamesPreview];
    }
    else if (scriptableItemParent(item) == scriptableDspRoot(deadbeef->get_shared_scriptable_root())) {
        const char *name = scriptableItemPropertyValueForKey(item, "name");
        deadbeef->conf_set_str ("converter.dsp_preset_name", name);
    }
}

- (void)scriptableItemDidChange:(scriptableItem_t * _Nonnull)scriptable change:(ScriptableItemChange)change {
    if (scriptable == scriptableEncoderRoot(deadbeef->get_shared_scriptable_root())) {
        NSInteger selectedEncPresetIndex = self.encoderSelectViewController.indexOfSelectedItem;
        scriptableItem_t *selectedEncPreset = scriptableItemChildAtIndex(scriptableEncoderRoot(deadbeef->get_shared_scriptable_root()), (unsigned int)selectedEncPresetIndex);
        [self scriptableSelectItemSelected:selectedEncPreset];
        [self.encoderSelectViewController reloadData];
    }
    else if (scriptable == scriptableDspRoot(deadbeef->get_shared_scriptable_root())) {
        NSInteger selectedDspPresetIndex = self.dspSelectViewController.indexOfSelectedItem;
        scriptableItem_t *selectedDspPreset = scriptableItemChildAtIndex(scriptableDspRoot(deadbeef->get_shared_scriptable_root()), (unsigned int)selectedDspPresetIndex);
        [self scriptableSelectItemSelected:selectedDspPreset];
        [self.dspSelectViewController reloadData];
    }
}

#pragma mark - NSTableViewDataSource

- (NSInteger)numberOfRowsInTableView:(NSTableView *)tableView {
    return self.filenamePreviewItems.count;
}

- (id)tableView:(NSTableView *)tableView objectValueForTableColumn:(NSTableColumn *)tableColumn row:(NSInteger)row {
    return self.filenamePreviewItems[row];
}

@end
