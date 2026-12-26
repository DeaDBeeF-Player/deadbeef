//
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



#import "AddNewFieldWindowController.h"
#import "Localization.h"
#include "trkproperties_shared.h"

@interface AddNewFieldWindowController ()

// new field panel
@property (weak) IBOutlet NSTextField *addFieldName;
@property (weak) IBOutlet NSTextField *addFieldError;

@end

@implementation AddNewFieldWindowController

- (NSNibName)windowNibName {
    return @"";
}

- (void)loadWindow {
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable | NSWindowStyleMaskUtilityWindow;
    NSPanel *panel = [[NSPanel alloc] initWithContentRect:NSMakeRect (167, 107, 412, 115)
                                                styleMask:styleMask
                                                  backing:NSBackingStoreBuffered
                                                    defer:NO];
    panel.title = _(@"New Field");
    panel.allowsToolTipsWhenApplicationIsInactive = NO;
    panel.autorecalculatesKeyViewLoop = NO;
    panel.hidesOnDeactivate = YES;
    panel.releasedWhenClosed = NO;

    NSView *contentView = panel.contentView;

    NSTextField *fieldNameLabel = [NSTextField labelWithString:_(@"Field name:")];
    fieldNameLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [fieldNameLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [fieldNameLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSTextField *addFieldName = [NSTextField textFieldWithString:@""];
    addFieldName.translatesAutoresizingMaskIntoConstraints = NO;
    addFieldName.usesSingleLineMode = YES;
    addFieldName.lineBreakMode = NSLineBreakByClipping;
    addFieldName.cell.scrollable = YES;
    addFieldName.cell.sendsActionOnEndEditing = YES;
    [addFieldName setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    // the text is set when a name is refused
    NSTextField *addFieldError = [NSTextField labelWithString:_(@"The field already exists.")];
    addFieldError.translatesAutoresizingMaskIntoConstraints = NO;
    addFieldError.font = [NSFont systemFontOfSize:11];
    addFieldError.textColor = NSColor.redColor;
    [addFieldError setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [addFieldError setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *cancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(cancelAddFieldPanelAction:)];
    cancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    cancelButton.keyEquivalent = @"\033";
    [cancelButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *okButton = [NSButton buttonWithTitle:_(@"OK") target:self action:@selector(okAddFieldPanelAction:)];
    okButton.translatesAutoresizingMaskIntoConstraints = NO;
    okButton.keyEquivalent = @"\r";
    [okButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    [contentView addSubview:fieldNameLabel];
    [contentView addSubview:addFieldName];
    [contentView addSubview:addFieldError];
    [contentView addSubview:cancelButton];
    [contentView addSubview:okButton];

    [NSLayoutConstraint activateConstraints:@[
        [fieldNameLabel.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:20],
        [fieldNameLabel.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [fieldNameLabel.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],

        [addFieldName.topAnchor constraintEqualToAnchor:fieldNameLabel.bottomAnchor constant:8],
        [addFieldName.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [addFieldName.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],

        [okButton.topAnchor constraintEqualToAnchor:addFieldName.bottomAnchor constant:12],
        [okButton.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [okButton.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-20],

        [cancelButton.trailingAnchor constraintEqualToAnchor:okButton.leadingAnchor constant:-12],
        [cancelButton.firstBaselineAnchor constraintEqualToAnchor:okButton.firstBaselineAnchor],

        [addFieldError.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [addFieldError.trailingAnchor constraintLessThanOrEqualToAnchor:cancelButton.leadingAnchor constant:-8],
        [addFieldError.centerYAnchor constraintEqualToAnchor:okButton.centerYAnchor],
    ]];

    self.addFieldName = addFieldName;
    self.addFieldError = addFieldError;
    self.window = panel;
}

- (void)windowDidLoad {
    [super windowDidLoad];
    
    self.addFieldName.stringValue =  @"";
    self.addFieldError.hidden =  YES;
}

- (IBAction)cancelAddFieldPanelAction:(id)sender {
    [self.delegate addNewFieldDidEndWithResponse:NSModalResponseCancel];
}

- (NSString *)fieldName {
    return [self.addFieldName.stringValue stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet];
}

- (void)showError:(NSString *)text {
    self.addFieldError.stringValue = text;
    self.addFieldError.hidden = NO;
}

- (IBAction)okAddFieldPanelAction:(id)sender {
    NSString *name = self.fieldName;
    if (!trkproperties_field_name_allowed (name.UTF8String)) {
        [self showError:_(@"This name is not allowed.")];
        return;
    }
    if ([self.delegate addNewFieldAlreadyExists:name]) {
        [self showError:_(@"The field already exists.")];
        return;
    }

    [self.delegate addNewFieldDidEndWithResponse:NSModalResponseOK];
}

@end
