//
//  GroupByCustomWindowController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 11/26/19.
//  Copyright © 2019 Oleksiy Yakovenko. All rights reserved.
//

#import "DdbTitleFormattingHelpButton.h"
#import "GroupByCustomWindowController.h"
#import "Localization.h"

@interface GroupByCustomWindowController ()

@property (nonatomic) NSString *format;

@end

@implementation GroupByCustomWindowController

- (NSNibName)windowNibName {
    return @"";
}

- (void)loadWindow {
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskResizable;
    NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect (196, 240, 212, 86)
                                                   styleMask:styleMask
                                                     backing:NSBackingStoreBuffered
                                                       defer:NO];
    window.title = _(@"Group By");
    window.allowsToolTipsWhenApplicationIsInactive = NO;
    window.autorecalculatesKeyViewLoop = NO;
    window.releasedWhenClosed = NO;
    window.contentMinSize = NSMakeSize (212, 86);
    window.contentMaxSize = NSMakeSize (1000, 86);

    NSView *contentView = window.contentView;
    contentView.wantsLayer = YES;

    NSTextField *formatLabel = [NSTextField labelWithString:_(@"Format:")];
    formatLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [formatLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [formatLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSTextField *formatTextField = [NSTextField textFieldWithString:@""];
    formatTextField.translatesAutoresizingMaskIntoConstraints = NO;
    formatTextField.lineBreakMode = NSLineBreakByClipping;
    formatTextField.cell.scrollable = YES;
    formatTextField.cell.sendsActionOnEndEditing = YES;
    [formatTextField setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    DdbTitleFormattingHelpButton *helpButton = [[DdbTitleFormattingHelpButton alloc] initWithFrame:NSZeroRect];
    helpButton.translatesAutoresizingMaskIntoConstraints = NO;
    [helpButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];
    [helpButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *cancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(cancelAction:)];
    cancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    cancelButton.keyEquivalent = @"\033";
    [cancelButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *okButton = [NSButton buttonWithTitle:_(@"OK") target:self action:@selector(okAction:)];
    okButton.translatesAutoresizingMaskIntoConstraints = NO;
    okButton.keyEquivalent = @"\r";
    [okButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    [contentView addSubview:formatLabel];
    [contentView addSubview:formatTextField];
    [contentView addSubview:helpButton];
    [contentView addSubview:cancelButton];
    [contentView addSubview:okButton];

    [NSLayoutConstraint activateConstraints:@[
        [formatLabel.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [formatLabel.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:17],

        [formatTextField.leadingAnchor constraintEqualToAnchor:formatLabel.trailingAnchor constant:8],
        [formatTextField.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:16],

        [helpButton.leadingAnchor constraintEqualToAnchor:formatTextField.trailingAnchor constant:8],
        [helpButton.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [helpButton.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:16],
        [helpButton.widthAnchor constraintEqualToConstant:21],
        [helpButton.heightAnchor constraintEqualToConstant:21],

        [okButton.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [okButton.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-20],
        [okButton.leadingAnchor constraintEqualToAnchor:cancelButton.trailingAnchor constant:11],

        [cancelButton.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-20],
    ]];

    self.formatTextField = formatTextField;
    self.window = window;
}

- (void)windowDidLoad {
    [super windowDidLoad];

    [self initUI];
}

- (void)initUI {
    self.formatTextField.stringValue = self.format;
}

- (void)initWithFormat:(NSString *)format {
    self.format = format;

    [self initUI];
}

- (IBAction)cancelAction:(id)sender {
    [NSApp endSheet:self.window returnCode:NSModalResponseCancel];
}

- (IBAction)okAction:(id)sender {
    [NSApp endSheet:self.window returnCode:NSModalResponseOK];
}

@end
