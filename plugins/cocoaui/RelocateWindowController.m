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

    2. Altered source versions must be plainly marked as such, and must not
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

#import "Localization.h"
#import "RelocateWindowController.h"

@interface RelocateWindowController () <NSTextFieldDelegate>

@property (nonatomic) NSTextField *sourceTextField;
@property (nonatomic) NSTextField *destinationTextField;
@property (nonatomic) NSPopUpButton *scopePopUpButton;
@property (nonatomic) NSButton *okButton;

@end

@implementation RelocateWindowController

- (instancetype)initWithSourcePath:(NSString *)sourcePath destinationPath:(NSString *)destinationPath {
    NSPanel *panel = [[NSPanel alloc] initWithContentRect:NSMakeRect (0, 0, 520, 200)
                                                styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable
                                                  backing:NSBackingStoreBuffered
                                                    defer:YES];
    panel.title = _(@"Relocate");
    panel.releasedWhenClosed = NO;

    self = [super initWithWindow:panel];
    if (self == nil) {
        return nil;
    }

    _sourcePath = [sourcePath copy] ?: @"";
    _destinationPath = [destinationPath copy] ?: @"";
    _scope = DDB_RELOCATE_SCOPE_ACTIVE_PLAYLIST;

    [self buildUI];
    return self;
}

- (NSTextField *)makeLabel:(NSString *)text {
    NSTextField *label = [NSTextField labelWithString:text];
    label.translatesAutoresizingMaskIntoConstraints = NO;
    label.alignment = NSTextAlignmentRight;
    [label setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];
    return label;
}

- (NSTextField *)makePathTextFieldWithValue:(NSString *)value {
    NSTextField *field = [[NSTextField alloc] initWithFrame:NSZeroRect];
    field.translatesAutoresizingMaskIntoConstraints = NO;
    field.stringValue = value ?: @"";
    field.editable = YES;
    field.selectable = YES;
    field.usesSingleLineMode = YES;
    field.lineBreakMode = NSLineBreakByTruncatingHead;
    field.delegate = self;
    [field setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
    return field;
}

- (void)buildUI {
    NSView *contentView = self.window.contentView;

    NSTextField *descriptionLabel = [NSTextField wrappingLabelWithString:
        _(@"Performing this operation will replace the source path with the destination path in matching playlist entries.")];
    descriptionLabel.translatesAutoresizingMaskIntoConstraints = NO;
    descriptionLabel.textColor = NSColor.secondaryLabelColor;
    descriptionLabel.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];
    descriptionLabel.preferredMaxLayoutWidth = 480;

    NSTextField *sourceLabel = [self makeLabel:_(@"Source Path:")];
    self.sourceTextField = [self makePathTextFieldWithValue:self.sourcePath];
    NSButton *sourceBrowseButton = [NSButton buttonWithTitle:_(@"Browse…") target:self action:@selector(browseSourceAction:)];
    sourceBrowseButton.translatesAutoresizingMaskIntoConstraints = NO;
    [sourceBrowseButton setContentHuggingPriority:NSLayoutPriorityRequired forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *destLabel = [self makeLabel:_(@"Destination Path:")];
    self.destinationTextField = [self makePathTextFieldWithValue:self.destinationPath];
    NSButton *destBrowseButton = [NSButton buttonWithTitle:_(@"Browse…") target:self action:@selector(browseDestinationAction:)];
    destBrowseButton.translatesAutoresizingMaskIntoConstraints = NO;
    [destBrowseButton setContentHuggingPriority:NSLayoutPriorityRequired forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *scopeLabel = [self makeLabel:_(@"Scope:")];
    self.scopePopUpButton = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    self.scopePopUpButton.translatesAutoresizingMaskIntoConstraints = NO;
    [self.scopePopUpButton addItemsWithTitles:@[_(@"Active playlist only"), _(@"All playlists")]];
    [self.scopePopUpButton selectItemAtIndex:0];

    NSButton *cancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(cancelAction:)];
    cancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    cancelButton.keyEquivalent = @"\033";

    self.okButton = [NSButton buttonWithTitle:_(@"OK") target:self action:@selector(okAction:)];
    self.okButton.translatesAutoresizingMaskIntoConstraints = NO;
    self.okButton.keyEquivalent = @"\r";

    [contentView addSubview:descriptionLabel];
    [contentView addSubview:sourceLabel];
    [contentView addSubview:self.sourceTextField];
    [contentView addSubview:sourceBrowseButton];
    [contentView addSubview:destLabel];
    [contentView addSubview:self.destinationTextField];
    [contentView addSubview:destBrowseButton];
    [contentView addSubview:scopeLabel];
    [contentView addSubview:self.scopePopUpButton];
    [contentView addSubview:cancelButton];
    [contentView addSubview:self.okButton];

    [NSLayoutConstraint activateConstraints:@[
        [contentView.widthAnchor constraintGreaterThanOrEqualToConstant:520],

        // Description label
        [descriptionLabel.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:20],
        [descriptionLabel.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [descriptionLabel.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],

        // Label column alignment
        [sourceLabel.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [destLabel.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [scopeLabel.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [sourceLabel.trailingAnchor constraintEqualToAnchor:destLabel.trailingAnchor],
        [scopeLabel.trailingAnchor constraintEqualToAnchor:destLabel.trailingAnchor],

        // Source row
        [self.sourceTextField.topAnchor constraintEqualToAnchor:descriptionLabel.bottomAnchor constant:16],
        [self.sourceTextField.leadingAnchor constraintEqualToAnchor:destLabel.trailingAnchor constant:8],
        [sourceBrowseButton.leadingAnchor constraintEqualToAnchor:self.sourceTextField.trailingAnchor constant:8],
        [sourceBrowseButton.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [sourceLabel.firstBaselineAnchor constraintEqualToAnchor:self.sourceTextField.firstBaselineAnchor],
        [sourceBrowseButton.firstBaselineAnchor constraintEqualToAnchor:self.sourceTextField.firstBaselineAnchor],

        // Destination row
        [self.destinationTextField.topAnchor constraintEqualToAnchor:self.sourceTextField.bottomAnchor constant:10],
        [self.destinationTextField.leadingAnchor constraintEqualToAnchor:self.sourceTextField.leadingAnchor],
        [self.destinationTextField.trailingAnchor constraintEqualToAnchor:self.sourceTextField.trailingAnchor],
        [destBrowseButton.leadingAnchor constraintEqualToAnchor:self.destinationTextField.trailingAnchor constant:8],
        [destBrowseButton.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [destLabel.firstBaselineAnchor constraintEqualToAnchor:self.destinationTextField.firstBaselineAnchor],
        [destBrowseButton.firstBaselineAnchor constraintEqualToAnchor:self.destinationTextField.firstBaselineAnchor],

        // Scope row
        [self.scopePopUpButton.topAnchor constraintEqualToAnchor:self.destinationTextField.bottomAnchor constant:10],
        [self.scopePopUpButton.leadingAnchor constraintEqualToAnchor:self.sourceTextField.leadingAnchor],
        [self.scopePopUpButton.trailingAnchor constraintLessThanOrEqualToAnchor:contentView.trailingAnchor constant:-20],
        [scopeLabel.firstBaselineAnchor constraintEqualToAnchor:self.scopePopUpButton.firstBaselineAnchor],

        // Buttons row
        [self.okButton.topAnchor constraintEqualToAnchor:self.scopePopUpButton.bottomAnchor constant:20],
        [self.okButton.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [self.okButton.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-20],
        [self.okButton.widthAnchor constraintGreaterThanOrEqualToConstant:76],

        [cancelButton.trailingAnchor constraintEqualToAnchor:self.okButton.leadingAnchor constant:-12],
        [cancelButton.centerYAnchor constraintEqualToAnchor:self.okButton.centerYAnchor],
        [cancelButton.widthAnchor constraintGreaterThanOrEqualToConstant:76],
    ]];

    self.window.initialFirstResponder = self.sourceTextField;
    [self updateOKButtonState];
}

- (void)updateOKButtonState {
    self.okButton.enabled = self.sourceTextField.stringValue.length > 0;
}

- (void)controlTextDidChange:(NSNotification *)obj {
    [self updateOKButtonState];
}

- (void)browseForTextField:(NSTextField *)textField canCreateDirectories:(BOOL)canCreateDirectories message:(NSString *)message {
    NSOpenPanel *panel = [NSOpenPanel openPanel];
    panel.canChooseDirectories = YES;
    panel.canChooseFiles = NO;
    panel.allowsMultipleSelection = NO;
    panel.canCreateDirectories = canCreateDirectories;
    panel.message = message;

    NSString *currentPath = textField.stringValue;
    if (currentPath.length > 0) {
        BOOL isDir = NO;
        if ([NSFileManager.defaultManager fileExistsAtPath:currentPath isDirectory:&isDir] && isDir) {
            panel.directoryURL = [NSURL fileURLWithPath:currentPath isDirectory:YES];
        }
    }

    [panel beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse result) {
        if (result == NSModalResponseOK && panel.URL != nil) {
            textField.stringValue = panel.URL.path;
            [self updateOKButtonState];
        }
    }];
}

- (IBAction)browseSourceAction:(id)sender {
    [self browseForTextField:self.sourceTextField canCreateDirectories:NO message:_(@"Choose Source Folder")];
}

- (IBAction)browseDestinationAction:(id)sender {
    [self browseForTextField:self.destinationTextField canCreateDirectories:YES message:_(@"Choose Destination Folder")];
}

- (IBAction)cancelAction:(id)sender {
    [self.window.sheetParent endSheet:self.window returnCode:NSModalResponseCancel];
}

- (IBAction)okAction:(id)sender {
    self.sourcePath = self.sourceTextField.stringValue;
    self.destinationPath = self.destinationTextField.stringValue;
    self.scope = (self.scopePopUpButton.indexOfSelectedItem == 1)
        ? DDB_RELOCATE_SCOPE_ALL_PLAYLISTS
        : DDB_RELOCATE_SCOPE_ACTIVE_PLAYLIST;
    [self.window.sheetParent endSheet:self.window returnCode:NSModalResponseOK];
}

@end
