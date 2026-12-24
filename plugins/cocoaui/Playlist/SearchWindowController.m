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
#import "DdbShared.h"
#import "Localization.h"
#import "SearchWindowController.h"

@implementation SearchWindowController

- (NSNibName)windowNibName {
    return @"";
}

- (void)loadWindow {
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable | NSWindowStyleMaskUtilityWindow;
    NSPanel *panel = [[NSPanel alloc] initWithContentRect:NSMakeRect (504, 370, 480, 272)
                                                styleMask:styleMask
                                                  backing:NSBackingStoreBuffered
                                                    defer:NO];
    panel.title = _(@"Find");
    panel.allowsToolTipsWhenApplicationIsInactive = NO;
    panel.autorecalculatesKeyViewLoop = NO;
    panel.hidesOnDeactivate = YES;
    panel.releasedWhenClosed = NO;
    panel.frameAutosaveName = @"searchwin";
    DdbOpenWindowCentered (panel);
    panel.contentMinSize = NSMakeSize (480, 272);

    SearchViewController *viewController = [SearchViewController new];

    NSSearchField *searchField = [[NSSearchField alloc] initWithFrame:NSMakeRect (5, 245, 470, 22)];
    searchField.translatesAutoresizingMaskIntoConstraints = NO;
    searchField.placeholderString = _(@"Enter the search terms here");
    searchField.font = [NSFont systemFontOfSize:11];
    searchField.sendsSearchStringImmediately = YES;
    searchField.automaticTextCompletionEnabled = NO;
    searchField.bezelStyle = NSTextFieldRoundedBezel;
    searchField.target = viewController;
    searchField.action = @selector(searchFieldAction:);
    searchField.delegate = viewController;
    [searchField setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    viewController.entry = searchField;

    NSView *listview = viewController.view;
    listview.translatesAutoresizingMaskIntoConstraints = NO;

    NSView *contentView = panel.contentView;
    [contentView addSubview:searchField];
    [contentView addSubview:listview];

    [NSLayoutConstraint activateConstraints:@[
        [searchField.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:5],
        [searchField.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:5],
        [searchField.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-5],
        [searchField.heightAnchor constraintEqualToConstant:22],

        [listview.topAnchor constraintEqualToAnchor:searchField.bottomAnchor],
        [listview.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor],
        [listview.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor],
        [listview.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor],
    ]];

    self.viewController = viewController;
    self.window = panel;
}

- (void)reset {
    [self.viewController reset];
}
@end
