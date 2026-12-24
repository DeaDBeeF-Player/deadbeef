/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2025 Oleksiy Yakovenko and other contributors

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

#import "EditSingleValueWindowController.h"
#import "Localization.h"

@interface EditSingleValueWindowController ()

@end

@implementation EditSingleValueWindowController

- (NSNibName)windowNibName {
    return @"";
}

- (void)loadWindow {
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable | NSWindowStyleMaskUtilityWindow;
    NSPanel *panel = [[NSPanel alloc] initWithContentRect:NSMakeRect (167, 107, 412, 237)
                                                styleMask:styleMask
                                                  backing:NSBackingStoreBuffered
                                                    defer:NO];
    panel.title = _(@"Edit Value");
    panel.allowsToolTipsWhenApplicationIsInactive = NO;
    panel.autorecalculatesKeyViewLoop = NO;
    panel.hidesOnDeactivate = YES;
    panel.releasedWhenClosed = NO;
    panel.contentMinSize = NSMakeSize (412, 237);

    NSView *contentView = panel.contentView;

    NSTextField *fieldNameLabel = [NSTextField labelWithString:_(@"Field name:")];
    fieldNameLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [fieldNameLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [fieldNameLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSTextField *fieldName = [NSTextField textFieldWithString:@""];
    fieldName.translatesAutoresizingMaskIntoConstraints = NO;
    fieldName.editable = NO;
    fieldName.selectable = YES;
    fieldName.usesSingleLineMode = YES;
    fieldName.lineBreakMode = NSLineBreakByClipping;
    fieldName.cell.scrollable = YES;
    [fieldName setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSTextField *fieldValueLabel = [NSTextField labelWithString:_(@"Field value:")];
    fieldValueLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [fieldValueLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [fieldValueLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSScrollView *scrollView = [NSTextView scrollableTextView];
    scrollView.translatesAutoresizingMaskIntoConstraints = NO;
    scrollView.borderType = NSBezelBorder;
    scrollView.hasVerticalScroller = YES;
    scrollView.hasHorizontalScroller = NO;

    NSTextView *fieldValue = scrollView.documentView;
    fieldValue.importsGraphics = NO;
    fieldValue.verticallyResizable = YES;
    fieldValue.usesFontPanel = YES;
    fieldValue.usesFindPanel = YES;
    fieldValue.continuousSpellCheckingEnabled = YES;
    fieldValue.allowsUndo = YES;
    fieldValue.usesRuler = YES;
    fieldValue.automaticQuoteSubstitutionEnabled = YES;
    fieldValue.automaticDashSubstitutionEnabled = YES;
    fieldValue.smartInsertDeleteEnabled = YES;
    fieldValue.textColor = NSColor.textColor;
    fieldValue.backgroundColor = NSColor.textBackgroundColor;

    NSTextField *hintLabel = [NSTextField labelWithString:_(@"Use ; character to separate multiple values.")];
    hintLabel.translatesAutoresizingMaskIntoConstraints = NO;
    hintLabel.font = [NSFont systemFontOfSize:11];
    [hintLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [hintLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *cancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(cancelEditValuePanelAction:)];
    cancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    cancelButton.keyEquivalent = @"\033";
    [cancelButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *okButton = [NSButton buttonWithTitle:_(@"OK") target:self action:@selector(okEditValuePanelAction:)];
    okButton.translatesAutoresizingMaskIntoConstraints = NO;
    okButton.keyEquivalent = @"\r";
    [okButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    [contentView addSubview:fieldNameLabel];
    [contentView addSubview:fieldName];
    [contentView addSubview:fieldValueLabel];
    [contentView addSubview:scrollView];
    [contentView addSubview:hintLabel];
    [contentView addSubview:cancelButton];
    [contentView addSubview:okButton];

    [NSLayoutConstraint activateConstraints:@[
        [fieldNameLabel.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:20],
        [fieldNameLabel.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [fieldNameLabel.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],

        [fieldName.topAnchor constraintEqualToAnchor:fieldNameLabel.bottomAnchor constant:8],
        [fieldName.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [fieldName.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],

        [fieldValueLabel.topAnchor constraintEqualToAnchor:fieldName.bottomAnchor constant:8],
        [fieldValueLabel.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [fieldValueLabel.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],

        [scrollView.topAnchor constraintEqualToAnchor:fieldValueLabel.bottomAnchor constant:8],
        [scrollView.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [scrollView.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [scrollView.heightAnchor constraintGreaterThanOrEqualToConstant:88],

        [okButton.topAnchor constraintEqualToAnchor:scrollView.bottomAnchor constant:12],
        [okButton.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [okButton.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-20],

        [cancelButton.trailingAnchor constraintEqualToAnchor:okButton.leadingAnchor constant:-12],
        [cancelButton.firstBaselineAnchor constraintEqualToAnchor:okButton.firstBaselineAnchor],

        [hintLabel.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [hintLabel.trailingAnchor constraintLessThanOrEqualToAnchor:cancelButton.leadingAnchor constant:-8],
        [hintLabel.centerYAnchor constraintEqualToAnchor:okButton.centerYAnchor],
    ]];

    self.fieldName = fieldName;
    self.fieldValue = fieldValue;
    self.window = panel;
}

- (void)windowDidLoad {
    [super windowDidLoad];

}

- (IBAction)cancelEditValuePanelAction:(id)sender {
    [self.delegate editSingleValueDidEndWithResponse:NSModalResponseCancel];
}

- (IBAction)okEditValuePanelAction:(id)sender {
    [self.delegate editSingleValueDidEndWithResponse:NSModalResponseOK];
}


@end
