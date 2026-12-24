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

#ifdef _WIN32

#include <deadbeef/deadbeef.h>
#import "StatusItemController.h"

extern DB_functions_t *deadbeef;

@interface StatusItemController ()

@property (nonatomic) NSMenu *menu;
@property (nonatomic, weak) NSWindow *window;
@property (nonatomic, nullable) NSStatusItem *statusItem;

@end

@implementation StatusItemController

- (instancetype)initWithMenu:(NSMenu *)menu window:(NSWindow *)window {
    self = [super init];
    if (self == nil) {
        return nil;
    }
    _menu = menu;
    _window = window;
    return self;
}

- (void)dealloc {
    if (_statusItem != nil) {
        [NSStatusBar.systemStatusBar removeStatusItem:_statusItem];
    }
}

- (void)setTrackDescription:(NSString *)trackDescription {
    _trackDescription = [trackDescription copy];
    [self updateToolTip];
}

- (void)updateToolTip {
    self.statusItem.button.toolTip = self.trackDescription.length != 0 ? self.trackDescription : @"DeaDBeeF";
}

- (void)configChanged {
    BOOL enabled = deadbeef->conf_get_int ("cocoaui.tray_icon", 0) != 0;
    if (enabled == (self.statusItem != nil)) {
        return;
    }

    if (enabled) {
        // Without an image of its own the button has the icon of the application
        NSStatusItem *item = [NSStatusBar.systemStatusBar statusItemWithLength:NSSquareStatusItemLength];
        item.button.target = self;
        item.button.action = @selector(clicked:);
        [item.button sendActionOn:NSEventMaskLeftMouseUp | NSEventMaskOtherMouseUp];
        item.menu = self.menu;
        self.statusItem = item;
        [self updateToolTip];
    }
    else {
        [NSStatusBar.systemStatusBar removeStatusItem:self.statusItem];
        self.statusItem = nil;
        if (!self.window.visible && !self.window.miniaturized) {
            [self.window orderFront:nil];
        }
    }
}

- (BOOL)hideWindowInsteadOfClosing {
    // (the key is the one of the GTK UI)
    if (!deadbeef->conf_get_int ("close_send_to_tray", 0) || !self.statusItem.visible) {
        return NO;
    }
    [self.window orderOut:nil];
    return YES;
}

- (void)showWindow {
    NSWindow *window = self.window;
    if (window.miniaturized) {
        [window deminiaturize:nil];
    }
    [NSApp activateIgnoringOtherApps:YES];
    [window makeKeyAndOrderFront:nil];
}

- (void)clicked:(id)sender {
    if (NSApp.currentEvent.type == NSEventTypeOtherMouseUp) {
        deadbeef->sendmessage (DB_EV_TOGGLE_PAUSE, 0, 0, 0);
        return;
    }
    NSWindow *window = self.window;
    if (window.visible && !window.miniaturized && window.attachedSheet == nil) {
        [window orderOut:nil];
    }
    else {
        [self showWindow];
    }
}

@end

#endif
