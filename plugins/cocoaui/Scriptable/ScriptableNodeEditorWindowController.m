//
//  ScriptableNodeEditorWindowController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 4/25/19.
//  Copyright © 2019 Oleksiy Yakovenko. All rights reserved.
//

#import "Localization.h"
#import "ScriptableNodeEditorWindowController.h"
#import "ScriptableNodeEditorViewController.h"
#include "scriptable/scriptable_localized.h"

@interface ScriptableNodeEditorWindowController ()

@property (weak) IBOutlet NSView *nodeEditorViewContainer;
@property (weak) IBOutlet NSTextField *title;
@property (weak) IBOutlet NSButton *resetButton;

@property ScriptableNodeEditorViewController *nodeEditorViewController;

@end

@implementation ScriptableNodeEditorWindowController

- (NSNibName)windowNibName {
    return @"";
}

- (void)loadWindow {
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
    NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect (196, 240, 364, 220)
                                                   styleMask:styleMask
                                                     backing:NSBackingStoreBuffered
                                                       defer:NO];
    window.allowsToolTipsWhenApplicationIsInactive = NO;
    window.autorecalculatesKeyViewLoop = NO;
    window.releasedWhenClosed = NO;
    window.contentMinSize = NSMakeSize (364, 182);

    NSView *contentView = window.contentView;
    contentView.wantsLayer = YES;

    NSTextField *title = [NSTextField labelWithString:@""];
    title.translatesAutoresizingMaskIntoConstraints = NO;
    [title setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [title setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSView *nodeEditorViewContainer = [[NSView alloc] initWithFrame:NSMakeRect (20, 48, 324, 128)];
    nodeEditorViewContainer.translatesAutoresizingMaskIntoConstraints = NO;

    NSButton *resetButton = [NSButton buttonWithTitle:_(@"Reset") target:self action:@selector(resetAction:)];
    resetButton.translatesAutoresizingMaskIntoConstraints = NO;
    [resetButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *closeButton = [NSButton buttonWithTitle:_(@"Close") target:self action:@selector(closeAction:)];
    closeButton.translatesAutoresizingMaskIntoConstraints = NO;
    closeButton.keyEquivalent = @"\033";
    [closeButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    [contentView addSubview:title];
    [contentView addSubview:nodeEditorViewContainer];
    [contentView addSubview:resetButton];
    [contentView addSubview:closeButton];

    [NSLayoutConstraint activateConstraints:@[
        [title.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:20],
        [title.leadingAnchor constraintEqualToAnchor:nodeEditorViewContainer.leadingAnchor],
        [title.trailingAnchor constraintEqualToAnchor:nodeEditorViewContainer.trailingAnchor],

        [nodeEditorViewContainer.topAnchor constraintEqualToAnchor:title.bottomAnchor constant:8],
        [nodeEditorViewContainer.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [nodeEditorViewContainer.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],

        [closeButton.topAnchor constraintEqualToAnchor:nodeEditorViewContainer.bottomAnchor constant:8],
        [closeButton.trailingAnchor constraintEqualToAnchor:nodeEditorViewContainer.trailingAnchor],
        [closeButton.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-20],

        [resetButton.leadingAnchor constraintEqualToAnchor:nodeEditorViewContainer.leadingAnchor],
        [resetButton.firstBaselineAnchor constraintEqualToAnchor:closeButton.firstBaselineAnchor],
    ]];

    self.title = title;
    self.nodeEditorViewContainer = nodeEditorViewContainer;
    self.resetButton = resetButton;
    self.window = window;
}

- (void)windowDidLoad {
    [super windowDidLoad];

    self.nodeEditorViewController = [ScriptableNodeEditorViewController new];
    self.nodeEditorViewController.dataSource = self.dataSource;
    self.nodeEditorViewController.delegate = self.delegate;
    self.nodeEditorViewController.errorViewer = self.errorViewer;
    self.nodeEditorViewController.view.frame = self.nodeEditorViewContainer.bounds;
    [self.nodeEditorViewContainer addSubview:self.nodeEditorViewController.view];

    self.resetButton.hidden = !self.nodeEditorViewController.canReset;

    const char *title = scriptableItemLocalizedName(self.dataSource.scriptable);

    // Formatted as a C string: stringWithFormat: does not take the bytes of %s as UTF-8 on macOS
    char text[1024];
    snprintf (text, sizeof (text), _("Edit %s"), title ?: "");
    self.title.stringValue = [NSString stringWithUTF8String:text] ?: @"";
    self.window.title = self.title.stringValue;
}

- (IBAction)closeAction:(id)sender {
    if (self.window.sheetParent) {
        [self.window.sheetParent endSheet:self.window returnCode:NSModalResponseOK];
    }
    else {
        [self.window close];
    }
}

- (IBAction)resetAction:(id)sender {
    NSAlert *alert = [NSAlert new];
    [alert addButtonWithTitle:_(@"Yes")];
    // Escape is set explicitly: AppKit gives it only to a button with the English title "Cancel"
    [alert addButtonWithTitle:_(@"Cancel")].keyEquivalent = @"\033";
    alert.messageText = _(@"Reset to default settings?");
    alert.informativeText = _(@"Selecting Yes will discard your local changes.");
    alert.alertStyle = NSAlertStyleWarning;

    [alert beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse returnCode) {
        if (returnCode == NSAlertFirstButtonReturn) {
            [self.nodeEditorViewController reset];
        }
    }];
}

@end
