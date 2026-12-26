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

    2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

#include <deadbeef/deadbeef.h>
#import "MainStatusBarController.h"

extern DB_functions_t *deadbeef;

static const char kVisibleSetting[] = "cocoaui.statusbar.visible";

@interface MainStatusBarController ()

@property (nonatomic) NSView *statusBar;
/// The main view ends above the status bar
@property (nonatomic) NSLayoutConstraint *visibleConstraint;
/// The main view reaches to the bottom
@property (nonatomic) NSLayoutConstraint *hiddenConstraint;

@end

@implementation MainStatusBarController

- (instancetype)initWithStatusBar:(NSView *)statusBar mainView:(NSView *)mainView {
    self = [super init];
    if (self == nil) {
        return nil;
    }

    _statusBar = statusBar;
    NSView *container = statusBar.superview;
    _visibleConstraint = [statusBar.topAnchor constraintEqualToAnchor:mainView.bottomAnchor constant:3];
    _hiddenConstraint = [mainView.bottomAnchor constraintEqualToAnchor:container.bottomAnchor];
    [NSLayoutConstraint activateConstraints:@[
        [statusBar.leadingAnchor constraintEqualToAnchor:container.leadingAnchor constant:8],
        [statusBar.trailingAnchor constraintEqualToAnchor:container.trailingAnchor constant:-8],
        [statusBar.bottomAnchor constraintEqualToAnchor:container.bottomAnchor constant:-3],
    ]];

    _visible = deadbeef->conf_get_int (kVisibleSetting, 1) != 0;
    [self updateLayout];
    return self;
}

- (void)setVisible:(BOOL)visible {
    if (_visible == visible) {
        return;
    }
    _visible = visible;
    deadbeef->conf_set_int (kVisibleSetting, visible);
    deadbeef->conf_save ();
    [self updateLayout];
}

- (void)updateLayout {
    // (never both at the same time, they contradict each other)
    self.visibleConstraint.active = NO;
    self.hiddenConstraint.active = NO;
    self.statusBar.hidden = !self.visible;
    (self.visible ? self.visibleConstraint : self.hiddenConstraint).active = YES;
}

@end
