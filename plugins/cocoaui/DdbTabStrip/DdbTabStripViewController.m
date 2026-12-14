//
//  DdbTabStripViewController.m
//  deadbeef
//
//  Created by Oleksiy Yakovenko on 20/11/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#include <deadbeef/deadbeef.h>
#import "DdbTabStrip.h"
#import "DdbShared.h"
#import "DdbTabStripViewController.h"

extern DB_functions_t *deadbeef;

@interface DdbTabStripViewController ()

@property (weak) IBOutlet DdbTabStrip *tabStripView;
@property (weak) IBOutlet NSButton *tabButton;

@end

@implementation DdbTabStripViewController

- (void)loadView {
    NSView *rootView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 480, 24)];
    rootView.translatesAutoresizingMaskIntoConstraints = NO;

    DdbTabStrip *tabStripView = [[DdbTabStrip alloc] initWithFrame:NSMakeRect (8, 0, 432, 24)];
    tabStripView.translatesAutoresizingMaskIntoConstraints = NO;

    NSBox *hiddenVertLine = [[NSBox alloc] initWithFrame:NSMakeRect (177, -36, 5, 96)];
    hiddenVertLine.boxType = NSBoxSeparator;
    hiddenVertLine.hidden = YES;
    [tabStripView addSubview:hiddenVertLine];
    tabStripView.hiddenVertLine = hiddenVertLine;

    NSButton *tabButton = [NSButton buttonWithImage:[NSImage imageNamed:NSImageNameAddTemplate] target:self action:@selector(createNewPlaylistAction:)];
    tabButton.translatesAutoresizingMaskIntoConstraints = NO;
    tabButton.bezelStyle = NSBezelStyleCircular;
    tabButton.imagePosition = NSImageOnly;
    tabButton.imageScaling = NSImageScaleProportionallyDown;
    [tabButton setContentHuggingPriority:751 forOrientation:NSLayoutConstraintOrientationVertical];

    [rootView addSubview:tabStripView];
    [rootView addSubview:tabButton];

    [NSLayoutConstraint activateConstraints:@[
        [tabStripView.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor constant:8],
        [tabStripView.topAnchor constraintEqualToAnchor:rootView.topAnchor],
        [tabStripView.bottomAnchor constraintEqualToAnchor:rootView.bottomAnchor],
        [tabStripView.heightAnchor constraintEqualToConstant:24],

        [tabButton.leadingAnchor constraintEqualToAnchor:tabStripView.trailingAnchor constant:8],
        [tabButton.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-8],
        [tabButton.centerYAnchor constraintEqualToAnchor:tabStripView.centerYAnchor],
        [tabButton.heightAnchor constraintEqualToAnchor:tabStripView.heightAnchor],
        [tabButton.widthAnchor constraintEqualToAnchor:tabButton.heightAnchor],
    ]];

    self.tabStripView = tabStripView;
    self.tabButton = tabButton;
    self.view = rootView;
}

- (void)dealloc {
    // force-cleanup
    [self.tabStripView removeFromSuperview];
}

- (IBAction)createNewPlaylistAction:(id)sender {
    int playlist = cocoaui_add_new_playlist ();
    if (playlist != -1) {
        deadbeef->plt_set_curr_idx (playlist);
    }
}

- (int)widgetMessage:(uint32_t)_id ctx:(uintptr_t)ctx p1:(uint32_t)p1 p2:(uint32_t)p2 {
    return [self.tabStripView widgetMessage:_id ctx:ctx p1:p1 p2:p2];
}

@end
