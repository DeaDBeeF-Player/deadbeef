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

#import <Cocoa/Cocoa.h>
#import <XCTest/XCTest.h>
#import "CocoaUIActions.h"
#import "DdbPlatform.h"
#import "MenuBarVisibility.h"
#include "conf.h"

/// The setting behind the action "Show/Hide Menu". On the Mac the menu bar itself is left alone.
@interface MenuBarVisibilityTests : XCTestCase

@end

@implementation MenuBarVisibilityTests

- (void)setUp {
    conf_init ();
    conf_enable_saving (0);
}

- (void)tearDown {
    conf_free ();
}

- (void)test_visible_notConfigured_isVisible {
    XCTAssertTrue(MenuBarVisibility.visible);
}

- (void)test_visible_set_isInTheConfiguration {
    MenuBarVisibility.visible = NO;
    XCTAssertEqual(conf_get_int ("cocoaui.menubar.visible", 1), 0);
    XCTAssertFalse(MenuBarVisibility.visible);
    MenuBarVisibility.visible = YES;
    XCTAssertEqual(conf_get_int ("cocoaui.menubar.visible", 0), 1);
    XCTAssertTrue(MenuBarVisibility.visible);
}

- (void)test_mac_keepsItsMenuBarAndHasNoAction {
    XCTAssertFalse(DdbMenuBarCanBeHidden);
    BOOL before = NSMenu.menuBarVisible;
    MenuBarVisibility.visible = NO;
    [MenuBarVisibility restore];
    XCTAssertEqual(NSMenu.menuBarVisible, before);
    int count = 0;
    for (DB_plugin_action_t *action = CocoaUIGetActions (NULL); action != NULL; action = action->next) {
        XCTAssertNotEqual(strcmp (action->name, "toggle_menu"), 0);
        count++;
    }
    XCTAssertGreaterThan(count, 0);
}

@end
