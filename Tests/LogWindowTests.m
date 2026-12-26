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
#import "LogWindowController.h"
#include <deadbeef/deadbeef.h>

extern DB_functions_t *deadbeef;

static BOOL _windowIsVisible;
static int _windowMadeKey;
static int _windowOrderedFront;
static int _autoopen;

static void (*_logCallback) (struct DB_plugin_s *plugin, uint32_t layers, const char *text, void *ctx);
static void *_logContext;

/// Doesn't get on the screen
@interface LogWindowTestWindow : NSWindow
@end

@implementation LogWindowTestWindow

- (BOOL)isVisible {
    return _windowIsVisible;
}

- (void)makeKeyAndOrderFront:(id)sender {
    _windowMadeKey++;
    _windowIsVisible = YES;
}

- (void)orderFront:(id)sender {
    _windowOrderedFront++;
    _windowIsVisible = YES;
}

@end

static int
_conf_get_int (const char *key, int def) {
    return !strcmp (key, "cocoaui.log.autoopen") ? _autoopen : def;
}

static void
_log_viewer_register (void (*callback) (struct DB_plugin_s *plugin, uint32_t layers, const char *text, void *ctx), void *ctx) {
    _logCallback = callback;
    _logContext = ctx;
}

static void
_log_viewer_unregister (void (*callback) (struct DB_plugin_s *plugin, uint32_t layers, const char *text, void *ctx), void *ctx) {
    _logCallback = NULL;
}

@interface LogWindowTests : XCTestCase

@property (nonatomic) LogWindowController *controller;
/// Has the text view
@property (nonatomic) NSWindow *loadedWindow;

@end

@implementation LogWindowTests

// The controller may live until the pool is drained, and needs the API when it's deallocated
- (void)invokeTest {
    static DB_functions_t api;
    api.conf_get_int = _conf_get_int;
    api.log_viewer_register = _log_viewer_register;
    api.log_viewer_unregister = _log_viewer_unregister;
    DB_functions_t *originalApi = deadbeef;
    deadbeef = &api;
    @autoreleasepool {
        [super invokeTest];
    }
    deadbeef = originalApi;
}

- (void)setUp {
    _windowIsVisible = NO;
    _windowMadeKey = 0;
    _windowOrderedFront = 0;
    _autoopen = 1;

    self.controller = [LogWindowController new];
    self.loadedWindow = self.controller.window;
    self.controller.window = [[LogWindowTestWindow alloc] initWithContentRect:NSMakeRect (0, 0, 300, 200)
                                                                    styleMask:NSWindowStyleMaskTitled
                                                                      backing:NSBackingStoreBuffered
                                                                        defer:YES];
    self.controller.window.releasedWhenClosed = NO;
}

- (void)tearDown {
    self.controller = nil;
    self.loadedWindow = nil;
}

- (void)log:(const char *)text layers:(uint32_t)layers {
    _logCallback (NULL, layers, text, _logContext);
    XCTestExpectation *expectation = [self expectationWithDescription:@"The text was added"];
    dispatch_async (dispatch_get_main_queue (), ^{
        [expectation fulfill];
    });
    [self waitForExpectations:@[expectation] timeout:5];
}

- (void)test_error_windowIsClosed_opensAsKeyWindow {
    [self log:"an error\n" layers:DDB_LOG_LAYER_DEFAULT];
    XCTAssertEqual (_windowMadeKey, 1);
    XCTAssertEqual (_windowOrderedFront, 0);
    XCTAssertEqualObjects (self.controller.textView.string, @"an error\n");
}

- (void)test_error_windowIsOpen_doesNotTakeTheKeysAgain {
    [self log:"an error\n" layers:DDB_LOG_LAYER_DEFAULT];
    [self log:"another error\n" layers:DDB_LOG_LAYER_DEFAULT];
    XCTAssertEqual (_windowMadeKey, 1);
    XCTAssertEqual (_windowOrderedFront, 0);
    XCTAssertEqualObjects (self.controller.textView.string, @"an error\nanother error\n");
}

- (void)test_error_windowWasClosedAgain_opensAsKeyWindow {
    [self log:"an error\n" layers:DDB_LOG_LAYER_DEFAULT];
    _windowIsVisible = NO;
    [self log:"another error\n" layers:DDB_LOG_LAYER_DEFAULT];
    XCTAssertEqual (_windowMadeKey, 2);
}

- (void)test_information_windowIsClosed_doesNotOpen {
    [self log:"a detail\n" layers:DDB_LOG_LAYER_INFO];
    XCTAssertEqual (_windowMadeKey, 0);
    XCTAssertEqual (_windowOrderedFront, 0);
}

- (void)test_error_autoOpenIsOff_doesNotOpen {
    _autoopen = 0;
    [self log:"an error\n" layers:DDB_LOG_LAYER_DEFAULT];
    XCTAssertEqual (_windowMadeKey, 0);
    XCTAssertEqual (_windowOrderedFront, 0);
}

@end
