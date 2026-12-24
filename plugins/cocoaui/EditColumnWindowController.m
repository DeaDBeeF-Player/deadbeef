//
//  EditColumnWindowController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 11/26/19.
//  Copyright © 2019 Oleksiy Yakovenko. All rights reserved.
//

#import "DdbTitleFormattingHelpButton.h"
#import "PlaylistViewController.h"
#import "EditColumnWindowController.h"
#import "Localization.h"
#include <deadbeef/deadbeef.h>

@interface EditColumnWindowController()

@property (nonatomic) NSString *title;
@property (nonatomic) int type;
@property (nonatomic) NSString *format;
@property (nonatomic) NSString *sortFormat;
@property (nonatomic) PlaylistColumnAlignment alignment;
@property (nonatomic) BOOL setTextColor;
@property (nonatomic) NSColor *textColor;

@end

@implementation EditColumnWindowController

- (NSNibName)windowNibName {
    return @"";
}

- (void)loadWindow {
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable | NSWindowStyleMaskUtilityWindow;
    NSPanel *panel = [[NSPanel alloc] initWithContentRect:NSMakeRect (139, 81, 445, 245)
                                                styleMask:styleMask
                                                  backing:NSBackingStoreBuffered
                                                    defer:NO];
    panel.title = _(@"Add Column");
    panel.allowsToolTipsWhenApplicationIsInactive = NO;
    panel.autorecalculatesKeyViewLoop = NO;
    panel.hidesOnDeactivate = YES;
    panel.releasedWhenClosed = NO;
    panel.contentMinSize = NSMakeSize (278, 193);

    NSView *contentView = panel.contentView;

    NSTextField *titleLabel = [NSTextField labelWithString:_(@"Title:")];
    titleLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [titleLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *titleTextField = [NSTextField textFieldWithString:@""];
    titleTextField.translatesAutoresizingMaskIntoConstraints = NO;
    titleTextField.placeholderString = _(@"Enter new column title here");
    titleTextField.lineBreakMode = NSLineBreakByClipping;
    titleTextField.cell.scrollable = YES;
    titleTextField.cell.sendsActionOnEndEditing = YES;

    NSTextField *typeLabel = [NSTextField labelWithString:_(@"Type:")];
    typeLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [typeLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSPopUpButton *typePopUpButton = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    typePopUpButton.translatesAutoresizingMaskIntoConstraints = NO;
    [typePopUpButton addItemsWithTitles:@[
        _(@"Item Index"),
        _(@"Playing"),
        _(@"Album Art"),
        _(@"Track Cover Art"),
        _(@"Artist - Album"),
        _(@"Artist"),
        _(@"Album"),
        _(@"Title"),
        _(@"Duration"),
        _(@"Track Number"),
        _(@"Album Artist"),
        _(@"Custom"),
    ]];
    typePopUpButton.target = self;
    typePopUpButton.action = @selector(addColumnTypeChanged:);

    NSTextField *formatLabel = [NSTextField labelWithString:_(@"Format:")];
    formatLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [formatLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *formatTextField = [NSTextField textFieldWithString:@""];
    formatTextField.translatesAutoresizingMaskIntoConstraints = NO;
    formatTextField.placeholderString = _(@"Title formatting script");
    formatTextField.lineBreakMode = NSLineBreakByClipping;
    formatTextField.cell.scrollable = YES;
    formatTextField.cell.sendsActionOnEndEditing = YES;

    DdbTitleFormattingHelpButton *helpButton = [[DdbTitleFormattingHelpButton alloc] initWithFrame:NSZeroRect];
    helpButton.translatesAutoresizingMaskIntoConstraints = NO;
    [helpButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *sortFormatLabel = [NSTextField labelWithString:_(@"Sort format:")];
    sortFormatLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [sortFormatLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *sortFormatTextField = [NSTextField textFieldWithString:@""];
    sortFormatTextField.translatesAutoresizingMaskIntoConstraints = NO;
    sortFormatTextField.placeholderString = _(@"Title formatting script");
    sortFormatTextField.lineBreakMode = NSLineBreakByClipping;
    sortFormatTextField.cell.scrollable = YES;
    sortFormatTextField.cell.sendsActionOnEndEditing = YES;

    NSTextField *alignmentLabel = [NSTextField labelWithString:_(@"Alignment:")];
    alignmentLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [alignmentLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSPopUpButton *alignmentPopUpButton = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    alignmentPopUpButton.translatesAutoresizingMaskIntoConstraints = NO;
    [alignmentPopUpButton addItemsWithTitles:@[_(@"Left"), _(@"Center"), _(@"Right")]];

    NSButton *setColorButton = [NSButton checkboxWithTitle:_(@"Text color:") target:self action:@selector(addColumnSetColorChanged:)];
    setColorButton.translatesAutoresizingMaskIntoConstraints = NO;
    // the checkbox is the widest item in the label column, and defines its width
    [setColorButton setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSColorWell *colorWell = [[NSColorWell alloc] initWithFrame:NSZeroRect];
    colorWell.translatesAutoresizingMaskIntoConstraints = NO;
    colorWell.color = NSColor.blackColor;

    NSButton *cancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(addColumnCancel:)];
    cancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    cancelButton.keyEquivalent = @"\033";

    NSButton *okButton = [NSButton buttonWithTitle:_(@"OK") target:self action:@selector(addColumnOK:)];
    okButton.translatesAutoresizingMaskIntoConstraints = NO;
    okButton.keyEquivalent = @"\r";

    [contentView addSubview:titleLabel];
    [contentView addSubview:titleTextField];
    [contentView addSubview:typeLabel];
    [contentView addSubview:typePopUpButton];
    [contentView addSubview:formatLabel];
    [contentView addSubview:formatTextField];
    [contentView addSubview:helpButton];
    [contentView addSubview:sortFormatLabel];
    [contentView addSubview:sortFormatTextField];
    [contentView addSubview:alignmentLabel];
    [contentView addSubview:alignmentPopUpButton];
    [contentView addSubview:setColorButton];
    [contentView addSubview:colorWell];
    [contentView addSubview:cancelButton];
    [contentView addSubview:okButton];

    [NSLayoutConstraint activateConstraints:@[
        [titleTextField.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:20],
        [titleTextField.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [titleTextField.leadingAnchor constraintEqualToAnchor:titleLabel.trailingAnchor constant:8],
        [titleLabel.firstBaselineAnchor constraintEqualToAnchor:titleTextField.firstBaselineAnchor],
        [titleLabel.leadingAnchor constraintGreaterThanOrEqualToAnchor:contentView.leadingAnchor constant:20],

        [typeLabel.topAnchor constraintEqualToAnchor:titleLabel.bottomAnchor constant:15],
        [typeLabel.leadingAnchor constraintGreaterThanOrEqualToAnchor:contentView.leadingAnchor constant:20],
        [typePopUpButton.leadingAnchor constraintEqualToAnchor:titleTextField.leadingAnchor],
        [typePopUpButton.trailingAnchor constraintEqualToAnchor:titleTextField.trailingAnchor],
        [typePopUpButton.leadingAnchor constraintEqualToAnchor:typeLabel.trailingAnchor constant:8],
        [typeLabel.firstBaselineAnchor constraintEqualToAnchor:typePopUpButton.firstBaselineAnchor],

        [formatLabel.topAnchor constraintEqualToAnchor:typeLabel.bottomAnchor constant:15],
        [formatLabel.leadingAnchor constraintGreaterThanOrEqualToAnchor:contentView.leadingAnchor constant:20],
        [formatTextField.leadingAnchor constraintEqualToAnchor:typePopUpButton.leadingAnchor],
        [formatTextField.leadingAnchor constraintEqualToAnchor:formatLabel.trailingAnchor constant:8],
        [formatLabel.firstBaselineAnchor constraintEqualToAnchor:formatTextField.firstBaselineAnchor],

        [helpButton.leadingAnchor constraintEqualToAnchor:formatTextField.trailingAnchor constant:8],
        [helpButton.trailingAnchor constraintEqualToAnchor:typePopUpButton.trailingAnchor],
        [helpButton.centerYAnchor constraintEqualToAnchor:formatTextField.centerYAnchor],

        [sortFormatLabel.topAnchor constraintEqualToAnchor:formatLabel.bottomAnchor constant:15],
        [sortFormatLabel.leadingAnchor constraintGreaterThanOrEqualToAnchor:contentView.leadingAnchor constant:20],
        [sortFormatTextField.leadingAnchor constraintEqualToAnchor:formatTextField.leadingAnchor],
        [sortFormatTextField.trailingAnchor constraintEqualToAnchor:titleTextField.trailingAnchor],
        [sortFormatTextField.leadingAnchor constraintEqualToAnchor:sortFormatLabel.trailingAnchor constant:8],
        [sortFormatLabel.firstBaselineAnchor constraintEqualToAnchor:sortFormatTextField.firstBaselineAnchor],

        [alignmentLabel.topAnchor constraintEqualToAnchor:sortFormatLabel.bottomAnchor constant:15],
        [alignmentLabel.leadingAnchor constraintGreaterThanOrEqualToAnchor:contentView.leadingAnchor constant:20],
        [alignmentPopUpButton.leadingAnchor constraintEqualToAnchor:sortFormatTextField.leadingAnchor],
        [alignmentPopUpButton.trailingAnchor constraintEqualToAnchor:sortFormatTextField.trailingAnchor],
        [alignmentPopUpButton.leadingAnchor constraintEqualToAnchor:alignmentLabel.trailingAnchor constant:8],
        [alignmentLabel.firstBaselineAnchor constraintEqualToAnchor:alignmentPopUpButton.firstBaselineAnchor],

        [setColorButton.topAnchor constraintEqualToAnchor:alignmentLabel.bottomAnchor constant:15],
        [colorWell.leadingAnchor constraintEqualToAnchor:alignmentPopUpButton.leadingAnchor],
        [colorWell.trailingAnchor constraintEqualToAnchor:alignmentPopUpButton.trailingAnchor],
        [colorWell.heightAnchor constraintEqualToConstant:24],
        [colorWell.leadingAnchor constraintEqualToAnchor:setColorButton.trailingAnchor constant:8],
        [setColorButton.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [setColorButton.centerYAnchor constraintEqualToAnchor:colorWell.centerYAnchor],

        [okButton.topAnchor constraintEqualToAnchor:colorWell.bottomAnchor constant:8],
        [okButton.trailingAnchor constraintEqualToAnchor:colorWell.trailingAnchor],
        [okButton.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-20],
        [okButton.leadingAnchor constraintEqualToAnchor:cancelButton.trailingAnchor constant:12],
        [cancelButton.bottomAnchor constraintEqualToAnchor:okButton.bottomAnchor],
    ]];

    self.titleTextField = titleTextField;
    self.typePopUpButton = typePopUpButton;
    self.formatTextField = formatTextField;
    self.sortFormatTextField = sortFormatTextField;
    self.alignmentPopUpButton = alignmentPopUpButton;
    self.setColorButton = setColorButton;
    self.colorWell = colorWell;
    self.window = panel;
}

- (void)windowDidLoad {
    [super windowDidLoad];
    [self initUI];
}

- (void)initAddColumnSheet {
    [self initEditColumnSheetWithTitle:@""
                                  type:DB_COLUMN_CUSTOM
                                format:@""
                                sortFormat:@""
                             alignment:ColumnAlignmentLeft
                          setTextColor:NO
                             textColor:NSColor.blackColor];
}

- (void)initUI {
    if (!self.titleTextField) {
        return;
    }

    int type = 11; // custom
    switch (self.type) {
    case DB_COLUMN_FILENUMBER:
        type = 0;
        break;
    case DB_COLUMN_PLAYING:
        type = 1;
        break;
    case DB_COLUMN_ALBUM_ART:
        type = 2;
        break;
    case DB_COLUMN_TRACK_ART:
        type = 3;
        break;
    }

    self.titleTextField.stringValue = self.title;
    [self.typePopUpButton selectItemAtIndex: type];
    self.formatTextField.enabled = type == 11;
    self.formatTextField.stringValue = self.format;
    self.sortFormatTextField.stringValue = self.sortFormat;
    [self.alignmentPopUpButton selectItemAtIndex:self.alignment];
    self.setColorButton.state = self.setTextColor;
    self.colorWell.enabled = self.setTextColor;
    self.colorWell.color = self.textColor;
    NSColorPanel.sharedColorPanel.showsAlpha = YES;
}

- (void)initEditColumnSheetWithTitle:(NSString *)title
                                type:(int)inputType
                              format:(NSString *)format
                          sortFormat:(NSString *)sortFormat
                           alignment:(PlaylistColumnAlignment)alignment
                        setTextColor:(BOOL)setTextColor
                           textColor:(NSColor *)textColor {

    self.title = title;
    self.type = inputType;
    self.format = format;
    self.sortFormat = sortFormat;
    self.alignment = alignment;
    self.setTextColor = setTextColor;
    self.textColor = textColor;

    [self initUI];
}

- (IBAction)addColumnTypeChanged:(id)sender {
    BOOL isCustom = self.typePopUpButton.indexOfSelectedItem == 11;
    self.formatTextField.enabled =  isCustom;
    self.titleTextField.stringValue = self.typePopUpButton.selectedItem.title;
    if (self.typePopUpButton.indexOfSelectedItem == 3) {
        // track cover art thumbnails look best centered
        [self.alignmentPopUpButton selectItemAtIndex:ColumnAlignmentCenter];
    }
}

- (IBAction)addColumnSetColorChanged:(NSButton *)sender {
    self.colorWell.enabled = sender.state == NSControlStateValueOn;
}

- (IBAction)addColumnCancel:(id)sender {
    [NSApp endSheet:self.window returnCode:NSModalResponseCancel];
}

- (IBAction)addColumnOK:(id)sender {
    [NSApp endSheet:self.window returnCode:NSModalResponseOK];
}



@end
