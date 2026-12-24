//
//  HelpWindowController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 6/12/19.
//  Copyright © 2019 Oleksiy Yakovenko. All rights reserved.
//

#import <Foundation/Foundation.h>
#import "DdbShared.h"
#import "HelpWindowController.h"
#import "Localization.h"

@interface HelpWindowController () <NSWindowDelegate>

@property (unsafe_unretained) NSTextView *textView;

@end

@implementation HelpWindowController

- (NSNibName)windowNibName {
    return @"";
}

- (void)loadWindow {
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
    NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect (196, 240, 631, 469)
                                                   styleMask:styleMask
                                                     backing:NSBackingStoreBuffered
                                                       defer:NO];
    window.title = _(@"Help");
    window.allowsToolTipsWhenApplicationIsInactive = NO;
    window.autorecalculatesKeyViewLoop = NO;
    window.releasedWhenClosed = NO;
    window.frameAutosaveName = @"HelpViewer";
    DdbOpenWindowCentered (window);
    window.delegate = self;

    NSScrollView *scrollView = [NSTextView scrollableTextView];
    scrollView.translatesAutoresizingMaskIntoConstraints = NO;
    scrollView.borderType = NSNoBorder;
    scrollView.autohidesScrollers = YES;
    scrollView.hasVerticalScroller = YES;
    scrollView.hasHorizontalScroller = NO;

    NSTextView *textView = scrollView.documentView;
    textView.editable = NO;
    textView.importsGraphics = NO;
    textView.richText = NO;
    textView.verticallyResizable = YES;
    textView.usesFindPanel = YES;
    textView.continuousSpellCheckingEnabled = YES;
    textView.layoutManager.allowsNonContiguousLayout = YES;
    textView.automaticQuoteSubstitutionEnabled = YES;
    textView.automaticDashSubstitutionEnabled = YES;
    textView.smartInsertDeleteEnabled = YES;
    textView.textColor = NSColor.textColor;
    textView.backgroundColor = NSColor.textBackgroundColor;
    textView.insertionPointColor = NSColor.textColor;

    NSView *contentView = window.contentView;
    contentView.wantsLayer = YES;
    [contentView addSubview:scrollView];

    [NSLayoutConstraint activateConstraints:@[
        [scrollView.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor],
        [scrollView.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor],
        [scrollView.topAnchor constraintEqualToAnchor:contentView.topAnchor],
        [scrollView.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor],
    ]];

    self.textView = textView;
    self.window = window;
}

- (void)windowDidLoad {
    [super windowDidLoad];

    [self loadContent];
}

- (void)loadContent {
    NSURL *path = self.contentURL;
    NSString *content = [NSString stringWithContentsOfFile:path.path encoding:NSUTF8StringEncoding error:nil];
    if (content) {

        NSFont *font;

        if (@available(macOS 10.15, *)) {
            font = [NSFont monospacedSystemFontOfSize:0 weight:NSFontWeightRegular];
        } else {
            font = [NSFont systemFontOfSize:0];
        }

        [self.textView.textStorage setAttributedString:[[NSAttributedString alloc] initWithString:content attributes:@{
            NSForegroundColorAttributeName: NSColor.controlTextColor,
            NSFontAttributeName: font

        }]];
        self.textView.selectedRange = NSMakeRange(0, 0);
    }
}

- (void)setContentURL:(NSURL *)contentURL {
    _contentURL = contentURL;

    if (self.textView != nil) {
        [self loadContent];
    }
}

@end
