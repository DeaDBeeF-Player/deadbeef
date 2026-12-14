//
//  MainContentViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 02/10/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import "MainContentViewController.h"

@implementation MainContentViewController

- (void)loadView {
    NSView *detailView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 485, 273)];
    detailView.translatesAutoresizingMaskIntoConstraints = NO;

    NSView *wrapperView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 485, 273)];
    wrapperView.translatesAutoresizingMaskIntoConstraints = NO;

    NSView *designableView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 485, 273)];
    designableView.translatesAutoresizingMaskIntoConstraints = NO;

    [wrapperView addSubview:designableView];
    [detailView addSubview:wrapperView];

    NSLayoutConstraint *wrapperTop = [wrapperView.topAnchor constraintEqualToAnchor:detailView.topAnchor];
    wrapperTop.priority = NSLayoutPriorityDefaultHigh;

    NSLayoutConstraint *designableBottomConstraint = [wrapperView.bottomAnchor constraintEqualToAnchor:designableView.bottomAnchor];
    designableBottomConstraint.priority = NSLayoutPriorityDefaultHigh;

    [NSLayoutConstraint activateConstraints:@[
        [wrapperView.leadingAnchor constraintEqualToAnchor:detailView.leadingAnchor],
        [wrapperView.trailingAnchor constraintEqualToAnchor:detailView.trailingAnchor],
        [wrapperView.bottomAnchor constraintEqualToAnchor:detailView.bottomAnchor],
        wrapperTop,

        [designableView.leadingAnchor constraintEqualToAnchor:wrapperView.leadingAnchor],
        [designableView.trailingAnchor constraintEqualToAnchor:wrapperView.trailingAnchor],
        [designableView.topAnchor constraintEqualToAnchor:wrapperView.topAnchor],
        designableBottomConstraint,
        [designableView.widthAnchor constraintGreaterThanOrEqualToConstant:200],
        [designableView.heightAnchor constraintGreaterThanOrEqualToConstant:100],
    ]];

    self.wrapperView = wrapperView;
    self.designableView = designableView;
    self.view = detailView;
}

@end
