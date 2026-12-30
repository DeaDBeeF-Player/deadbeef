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
#import "DdbTabStrip.h"
#import "PlaylistCommands.h"
#import "PlaylistContextMenu.h"
#include <deadbeef/common.h>
#include <deadbeef/deadbeef.h>
#include "conf.h"
#include "messagepump.h"
#include "playlist.h"

extern DB_functions_t *deadbeef;

@interface DdbTabStrip (Tests)
// (of NSViewContentSelectionInfo, which not every system has)
- (NSRect)selectionAnchorRect;
@end

/// The view around the strip: it gets the keys which the strip passes on
@interface TabStripTestContainer : NSView
@property (nonatomic) NSMutableArray<NSString *> *keys;
@end

@implementation TabStripTestContainer

- (void)keyDown:(NSEvent *)event {
    [self.keys addObject:event.charactersIgnoringModifiers];
}

@end

/// Takes the current event from the test, which dequeues none
@interface TabStripTestStrip : DdbTabStrip
@property (nonatomic) NSEvent *testEvent;
@end

@implementation TabStripTestStrip

- (NSEvent *)currentEvent {
    return self.testEvent;
}

@end

/// Records what is renamed, without opening the popover
@interface TabStripTestCommands : PlaylistCommands
@property (nonatomic) int renamedIndex;
@property (nonatomic) NSRect renameRect;
@property (nonatomic, weak) NSView *renameView;
@end

@implementation TabStripTestCommands

- (void)renamePlaylist:(ddb_playlist_t *)playlist relativeToRect:(NSRect)rect ofView:(NSView *)view preferredEdge:(NSRectEdge)preferredEdge completion:(void (^)(void))completion {
    self.renamedIndex = plt_get_idx_of ((playlist_t *)playlist);
    self.renameRect = rect;
    self.renameView = view;
}

@end

@interface PlaylistTabStripTests : XCTestCase

@property (nonatomic) NSData *savedConfigDir;
@property (nonatomic) NSString *configDir;
@property (nonatomic) NSWindow *window;
@property (nonatomic) TabStripTestContainer *container;
@property (nonatomic) TabStripTestStrip *strip;
@property (nonatomic) int ownPlaylists;

@end

@implementation PlaylistTabStripTests

- (void)setUp {
    self.savedConfigDir = [NSData dataWithBytes:dbconfdir length:sizeof (dbconfdir)];
    self.configDir = [NSTemporaryDirectory () stringByAppendingPathComponent:NSUUID.UUID.UUIDString];
    [NSFileManager.defaultManager createDirectoryAtPath:self.configDir withIntermediateDirectories:YES attributes:nil error:nil];
    snprintf (dbconfdir, sizeof (dbconfdir), "%s", self.configDir.fileSystemRepresentation);

    conf_init ();
    conf_enable_saving (0);
    messagepump_init ();
}

- (void)tearDown {
    [self.strip removeFromSuperview];
    self.strip = nil;
    self.window = nil;
    while (self.ownPlaylists > 0) {
        plt_remove (plt_get_count () - 1);
        self.ownPlaylists--;
    }
    messagepump_free ();
    conf_free ();
    memcpy (dbconfdir, self.savedConfigDir.bytes, sizeof (dbconfdir));
    [NSFileManager.defaultManager removeItemAtPath:self.configDir error:nil];
}

/// Adds playlists (other tests may have left some), makes a strip for them and makes the first one current
- (void)makeStripWithPlaylists:(int)count width:(CGFloat)width {
    while (plt_get_count () < count) {
        plt_add (plt_get_count (), "strip test");
        self.ownPlaylists++;
    }
    plt_set_curr_idx (0);
    self.window = [[NSWindow alloc] initWithContentRect:NSMakeRect (0, 0, 800, 100) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:YES];
    self.window.releasedWhenClosed = NO;
    self.container = [[TabStripTestContainer alloc] initWithFrame:NSMakeRect (0, 0, 800, 100)];
    self.container.keys = [NSMutableArray new];
    self.strip = [[TabStripTestStrip alloc] initWithFrame:NSMakeRect (0, 0, width, 24)];
    [self.container addSubview:self.strip];
    [self.window.contentView addSubview:self.container];
}

- (void)press:(unichar)key modifiers:(NSEventModifierFlags)modifiers {
    NSString *characters = [NSString stringWithCharacters:&key length:1];
    NSEvent *event = [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:modifiers timestamp:0 windowNumber:self.window.windowNumber context:nil characters:characters charactersIgnoringModifiers:characters isARepeat:NO keyCode:0];
    [self.strip keyDown:event];
}

- (void)press:(unichar)key {
    [self press:key modifiers:0];
}

/// The capsule of the current tab, around which the focus frame is
- (NSRect)frameRect {
    return self.strip.focusRingMaskBounds;
}

- (void)assertFrameIsInside {
    NSRect frame = self.frameRect;
    XCTAssertGreaterThan(NSWidth (frame), 0);
    XCTAssertTrue(NSContainsRect (self.strip.bounds, frame), @"%@ is not in the strip", NSStringFromRect (frame));
}

- (void)test_stripTakesTheFocus_byKeyboard {
    [self makeStripWithPlaylists:4 width:600];
    XCTAssertTrue(self.strip.acceptsFirstResponder);
    XCTAssertTrue([self.window makeFirstResponder:self.strip]);
    XCTAssertEqualObjects(self.window.firstResponder, self.strip);
#ifdef __APPLE__
    XCTAssertEqual(self.strip.canBecomeKeyView, NSApp.fullKeyboardAccessEnabled);
#endif
}

- (void)test_click_doesNotMoveTheFocus {
    [self makeStripWithPlaylists:4 width:600];
    NSEventType types[] = { NSEventTypeLeftMouseDown, NSEventTypeRightMouseDown, NSEventTypeOtherMouseDown };
    for (int i = 0; i < 3; i++) {
        self.strip.testEvent = [NSEvent mouseEventWithType:types[i] location:NSMakePoint (20, 12) modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil eventNumber:0 clickCount:1 pressure:1];
        // (the window asks this before a click moves the focus; makeFirstResponder: itself doesn't ask in AppKit)
        XCTAssertFalse(self.strip.acceptsFirstResponder);
    }
    self.strip.testEvent = nil;
    XCTAssertTrue(self.strip.acceptsFirstResponder);
}

- (void)test_leftAndRight_switchToTheNeighbour {
    [self makeStripWithPlaylists:4 width:600];
    int last = plt_get_count () - 1;
    [self press:NSLeftArrowFunctionKey];
    XCTAssertEqual(plt_get_curr_idx (), 0);
    [self press:NSRightArrowFunctionKey];
    XCTAssertEqual(plt_get_curr_idx (), 1);
    [self press:NSRightArrowFunctionKey];
    XCTAssertEqual(plt_get_curr_idx (), 2);
    [self press:NSLeftArrowFunctionKey];
    XCTAssertEqual(plt_get_curr_idx (), 1);
    plt_set_curr_idx (last);
    [self press:NSRightArrowFunctionKey];
    XCTAssertEqual(plt_get_curr_idx (), last);
    XCTAssertEqualObjects(self.container.keys, @[]);
}

- (void)test_homeAndEnd_switchToTheFirstAndLast {
    [self makeStripWithPlaylists:4 width:600];
    [self press:NSEndFunctionKey];
    XCTAssertEqual(plt_get_curr_idx (), plt_get_count () - 1);
    [self press:NSHomeFunctionKey];
    XCTAssertEqual(plt_get_curr_idx (), 0);
    XCTAssertEqualObjects(self.container.keys, @[]);
}

- (void)test_otherKeys_goOn {
    [self makeStripWithPlaylists:4 width:600];
    NSMutableArray<NSString *> *expected = [NSMutableArray new];
    unichar keys[] = { ' ', '\r', 0x7f, 'a', NSDownArrowFunctionKey, NSUpArrowFunctionKey, NSF10FunctionKey };
    for (int i = 0; i < 7; i++) {
        [self press:keys[i]];
        [expected addObject:[NSString stringWithCharacters:&keys[i] length:1]];
    }
    unichar right = NSRightArrowFunctionKey;
    [self press:right modifiers:NSEventModifierFlagCommand];
    [expected addObject:[NSString stringWithCharacters:&right length:1]];
    XCTAssertEqualObjects(self.container.keys, expected);
    XCTAssertEqual(plt_get_curr_idx (), 0);
}

- (void)test_frame_isOnTheCurrentTab_andScrolledIntoView {
    [self makeStripWithPlaylists:12 width:300];
    [self assertFrameIsInside];
    NSRect first = self.frameRect;
    for (int i = 1; i < plt_get_count (); i++) {
        [self press:NSRightArrowFunctionKey];
        [self assertFrameIsInside];
    }
    XCTAssertGreaterThan(NSMinX (self.frameRect), NSMinX (first));
    for (int i = plt_get_count () - 2; i >= 0; i--) {
        [self press:NSLeftArrowFunctionKey];
        [self assertFrameIsInside];
    }
    XCTAssertTrue(NSEqualRects (self.frameRect, first));
    [self press:NSEndFunctionKey];
    [self assertFrameIsInside];
    [self press:NSHomeFunctionKey];
    XCTAssertTrue(NSEqualRects (self.frameRect, first));
}

- (void)test_focus_scrollsToTheCurrentTab {
    [self makeStripWithPlaylists:12 width:300];
    plt_set_curr_idx (plt_get_count () - 1); // (without a message: the strip does not scroll)
    [self.window makeFirstResponder:self.strip];
    [self assertFrameIsInside];
}

- (void)test_frame_followsAnotherSwitch {
    [self makeStripWithPlaylists:12 width:300];
    NSRect first = self.frameRect;
    plt_set_curr_idx (plt_get_count () - 1);
    [self.strip widgetMessage:DB_EV_PLAYLISTSWITCHED ctx:0 p1:0 p2:0];
    [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.1]];
    [self assertFrameIsInside];
    XCTAssertGreaterThan(NSMinX (self.frameRect), NSMinX (first));
}

- (void)test_f2_renamesTheCurrentPlaylist {
    [self makeStripWithPlaylists:4 width:600];
    TabStripTestCommands *commands = [TabStripTestCommands new];
    commands.renamedIndex = -1;
    self.strip.playlistCommands = commands;
    [self press:NSRightArrowFunctionKey];
    [self press:NSF2FunctionKey];
    XCTAssertEqual(commands.renamedIndex, 1);
    XCTAssertEqualObjects(commands.renameView, self.strip);
    XCTAssertTrue(NSEqualRects (commands.renameRect, self.frameRect));
}

- (void)test_contextMenuByKeyboard_isThatOfTheCurrentTab {
    [self makeStripWithPlaylists:12 width:300];
    plt_set_curr_idx (plt_get_count () - 2);
    NSRect anchor = [self.strip selectionAnchorRect];
    XCTAssertTrue(NSEqualRects (anchor, self.frameRect));
    [self assertFrameIsInside];
    // What AppKit passes for a menu which the keyboard asks for
    NSPoint middle = [self.strip convertPoint:NSMakePoint (NSMidX (anchor), NSMidY (anchor)) toView:nil];
    NSEvent *event = [NSEvent mouseEventWithType:NSEventTypeRightMouseDown location:middle modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil eventNumber:0 clickCount:1 pressure:1];
    NSMenu *menu = [self.strip menuForEvent:event];
    XCTAssertTrue([menu isKindOfClass:PlaylistContextMenu.class]);
    XCTAssertEqual(self.strip.clickedTab, plt_get_curr_idx ());
    deadbeef->action_set_playlist (NULL);
}

- (void)test_noPlaylists_keysDoNothing {
    if (plt_get_count () != 0) {
        return; // other tests have left some: the last one can't be removed
    }
    [self makeStripWithPlaylists:0 width:300];
    [self.window makeFirstResponder:self.strip];
    [self press:NSRightArrowFunctionKey];
    [self press:NSEndFunctionKey];
    [self press:NSF2FunctionKey];
    XCTAssertTrue(NSIsEmptyRect (self.frameRect));
    XCTAssertTrue(NSIsEmptyRect ([self.strip selectionAnchorRect]));
}

#ifdef __APPLE__

- (void)test_accessibility_tabGroupWithTheTabs {
    [self makeStripWithPlaylists:4 width:600];
    [self press:NSRightArrowFunctionKey];
    XCTAssertEqualObjects(self.strip.accessibilityRole, NSAccessibilityTabGroupRole);
    NSArray<NSAccessibilityElement *> *tabs = self.strip.accessibilityChildren;
    XCTAssertEqual(tabs.count, (NSUInteger)plt_get_count ());
    XCTAssertEqualObjects(tabs[0].accessibilityValue, @NO);
    XCTAssertEqualObjects(tabs[1].accessibilityValue, @YES);
    XCTAssertGreaterThan(tabs[1].accessibilityLabel.length, 0u);
}

#endif

@end
