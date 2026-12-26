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

#import <XCTest/XCTest.h>
#import "MainStatusBarController.h"
#include <deadbeef/deadbeef.h>

extern DB_functions_t *deadbeef;

/// The value of the setting, -1: it isn't in the configuration
static int _storedVisible;
static int _saved;

static int
_conf_get_int (const char *key, int def) {
    return !strcmp (key, "cocoaui.statusbar.visible") && _storedVisible != -1 ? _storedVisible : def;
}

static void
_conf_set_int (const char *key, int val) {
    if (!strcmp (key, "cocoaui.statusbar.visible")) {
        _storedVisible = val;
    }
}

static int
_conf_save (void) {
    _saved++;
    return 0;
}

/// The views are in no window
@interface MainStatusBarTests : XCTestCase

@property (nonatomic) NSView *container;
@property (nonatomic) NSView *mainView;
@property (nonatomic) NSView *statusBar;

@end

@implementation MainStatusBarTests

- (void)invokeTest {
    static DB_functions_t api;
    api.conf_get_int = _conf_get_int;
    api.conf_set_int = _conf_set_int;
    api.conf_save = _conf_save;
    DB_functions_t *originalApi = deadbeef;
    deadbeef = &api;
    [super invokeTest];
    deadbeef = originalApi;
}

- (void)setUp {
    _storedVisible = -1;
    _saved = 0;
}

/// As at the start of the program
- (MainStatusBarController *)createController {
    self.container = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 400, 300)];
    self.mainView = [[NSView alloc] initWithFrame:NSZeroRect];
    self.statusBar = [NSTextField labelWithString:@"Stopped"];
    self.mainView.translatesAutoresizingMaskIntoConstraints = NO;
    self.statusBar.translatesAutoresizingMaskIntoConstraints = NO;
    [self.container addSubview:self.mainView];
    [self.container addSubview:self.statusBar];
    [NSLayoutConstraint activateConstraints:@[
        [self.mainView.topAnchor constraintEqualToAnchor:self.container.topAnchor],
        [self.mainView.leadingAnchor constraintEqualToAnchor:self.container.leadingAnchor],
        [self.mainView.trailingAnchor constraintEqualToAnchor:self.container.trailingAnchor],
        [self.container.widthAnchor constraintEqualToConstant:400],
        [self.container.heightAnchor constraintEqualToConstant:300],
    ]];
    return [[MainStatusBarController alloc] initWithStatusBar:self.statusBar mainView:self.mainView];
}

- (void)assertStatusBarIsShown {
    [self.container layoutSubtreeIfNeeded];
    XCTAssertFalse (self.statusBar.hidden);
    XCTAssertGreaterThan (NSHeight (self.statusBar.frame), 0);
    XCTAssertEqual (NSMinY (self.statusBar.frame), 3);
    XCTAssertEqual (NSMinY (self.mainView.frame), NSMaxY (self.statusBar.frame) + 3);
    XCTAssertEqual (NSMaxY (self.mainView.frame), 300);
}

- (void)assertMainViewHasAllTheRoom {
    [self.container layoutSubtreeIfNeeded];
    XCTAssertTrue (self.statusBar.hidden);
    XCTAssertTrue (NSEqualRects (self.mainView.frame, NSMakeRect (0, 0, 400, 300)));
}

- (void)test_init_noSetting_isShown {
    MainStatusBarController *controller = [self createController];
    XCTAssertTrue (controller.visible);
    [self assertStatusBarIsShown];
    XCTAssertEqual (_storedVisible, -1);
}

- (void)test_hide_mainViewTakesTheRoom {
    MainStatusBarController *controller = [self createController];
    [self.container layoutSubtreeIfNeeded];
    controller.visible = NO;
    [self assertMainViewHasAllTheRoom];
}

- (void)test_hideAndShow_layoutIsAsBefore {
    MainStatusBarController *controller = [self createController];
    controller.visible = NO;
    [self.container layoutSubtreeIfNeeded];
    controller.visible = YES;
    [self assertStatusBarIsShown];
}

- (void)test_hide_isKeptOverARestart {
    [self createController].visible = NO;
    XCTAssertEqual (_storedVisible, 0);
    XCTAssertEqual (_saved, 1);

    MainStatusBarController *controller = [self createController];
    XCTAssertFalse (controller.visible);
    [self assertMainViewHasAllTheRoom];
}

- (void)test_showAgain_isKeptOverARestart {
    _storedVisible = 0;
    [self createController].visible = YES;
    XCTAssertEqual (_storedVisible, 1);

    MainStatusBarController *controller = [self createController];
    XCTAssertTrue (controller.visible);
    [self assertStatusBarIsShown];
}

@end
