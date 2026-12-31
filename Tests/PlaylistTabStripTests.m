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
#import "KeyboardShortcutDispatcher.h"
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

@interface KeyboardShortcutDispatcher (TabStripTests)
+ (BOOL)isOperatedWithKeys:(nullable NSResponder *)responder;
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

- (void)removePlaylist:(int)index {
    plt_remove (index);
    if (self.ownPlaylists > 0) {
        self.ownPlaylists--;
    }
}

- (void)press:(unichar)key modifiers:(NSEventModifierFlags)modifiers {
    NSString *characters = [NSString stringWithCharacters:&key length:1];
    NSEvent *event = [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:modifiers timestamp:0 windowNumber:self.window.windowNumber context:nil characters:characters charactersIgnoringModifiers:characters isARepeat:NO keyCode:0];
    [self.strip keyDown:event];
}

- (void)press:(unichar)key {
    [self press:key modifiers:0];
}

/// The capsule of the tab around which the focus frame is
- (NSRect)frameRect {
    return self.strip.focusRingMaskBounds;
}

- (void)assertFrameIsInside {
    NSRect frame = self.frameRect;
    XCTAssertGreaterThan(NSWidth (frame), 0);
    XCTAssertTrue(NSContainsRect (self.strip.bounds, frame), @"%@ is not in the strip", NSStringFromRect (frame));
}

- (NSEvent *)mouseEvent:(NSEventType)type inMiddleOf:(NSRect)rect {
    NSPoint point = [self.strip convertPoint:NSMakePoint (NSMidX (rect), NSMidY (rect)) toView:nil];
    return [NSEvent mouseEventWithType:type location:point modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil eventNumber:0 clickCount:1 pressure:1];
}

/// Checks which tab has the frame, and that the frame is drawn at that tab
- (void)assertFrameIsOnTab:(int)tab {
    XCTAssertEqual(self.strip.highlightedTab, tab);
    XCTAssertGreaterThan(NSWidth (self.frameRect), 0);
    // A right click in the middle of the frame is about the tab which is there
    XCTAssertNotNil([self.strip menuForEvent:[self mouseEvent:NSEventTypeRightMouseDown inMiddleOf:self.frameRect]]);
    XCTAssertEqual(self.strip.clickedTab, tab);
    deadbeef->action_set_playlist (NULL);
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

- (void)test_leftAndRight_moveTheFrameOnly {
    [self makeStripWithPlaylists:4 width:600];
    int last = plt_get_count () - 1;
    [self press:NSLeftArrowFunctionKey];
    [self assertFrameIsOnTab:0];
    [self press:NSRightArrowFunctionKey];
    [self assertFrameIsOnTab:1];
    [self press:NSRightArrowFunctionKey];
    [self assertFrameIsOnTab:2];
    [self press:NSLeftArrowFunctionKey];
    [self assertFrameIsOnTab:1];
    XCTAssertEqual(plt_get_curr_idx (), 0);
    for (int i = 0; i <= last; i++) {
        [self press:NSRightArrowFunctionKey];
    }
    XCTAssertEqual(self.strip.highlightedTab, last);
    XCTAssertEqual(plt_get_curr_idx (), 0);
    XCTAssertEqualObjects(self.container.keys, @[]);
}

- (void)test_homeAndEnd_moveTheFrameOnly {
    [self makeStripWithPlaylists:4 width:600];
    plt_set_curr_idx (1);
    [self press:NSEndFunctionKey];
    XCTAssertEqual(self.strip.highlightedTab, plt_get_count () - 1);
    XCTAssertEqual(plt_get_curr_idx (), 1);
    [self press:NSHomeFunctionKey];
    [self assertFrameIsOnTab:0];
    XCTAssertEqual(plt_get_curr_idx (), 1);
    XCTAssertEqualObjects(self.container.keys, @[]);
}

- (void)test_space_switchesToTheTabWithTheFrame {
    [self makeStripWithPlaylists:4 width:600];
    [self press:NSRightArrowFunctionKey];
    [self press:NSRightArrowFunctionKey];
    [self press:' '];
    XCTAssertEqual(plt_get_curr_idx (), 2);
    [self assertFrameIsOnTab:2];
    [self press:' '];
    XCTAssertEqual(plt_get_curr_idx (), 2);
    XCTAssertEqualObjects(self.container.keys, @[]);
}

- (void)test_enter_doesNotSwitch {
    [self makeStripWithPlaylists:4 width:600];
    [self press:NSRightArrowFunctionKey];
    [self press:'\r'];
    [self press:0x03]; // the keypad's Enter
    XCTAssertEqual(plt_get_curr_idx (), 0);
    [self assertFrameIsOnTab:1];
    XCTAssertEqual(self.container.keys.count, 2u);
}

/// Space and the arrows work the strip, also when one of them is a shortcut
- (void)test_shortcuts_leaveTheKeysToTheStrip {
    [self makeStripWithPlaylists:4 width:600];
    XCTAssertTrue([KeyboardShortcutDispatcher isOperatedWithKeys:self.strip]);
}

- (void)test_otherKeys_goOn {
    [self makeStripWithPlaylists:4 width:600];
    NSMutableArray<NSString *> *expected = [NSMutableArray new];
    unichar keys[] = { '\r', 0x7f, 'a', NSDownArrowFunctionKey, NSUpArrowFunctionKey, NSF10FunctionKey };
    for (int i = 0; i < 6; i++) {
        [self press:keys[i]];
        [expected addObject:[NSString stringWithCharacters:&keys[i] length:1]];
    }
    unichar right = NSRightArrowFunctionKey;
    [self press:right modifiers:NSEventModifierFlagCommand];
    [expected addObject:[NSString stringWithCharacters:&right length:1]];
    [self press:' ' modifiers:NSEventModifierFlagShift];
    [expected addObject:@" "];
    XCTAssertEqualObjects(self.container.keys, expected);
    XCTAssertEqual(plt_get_curr_idx (), 0);
}

- (void)test_frame_isScrolledIntoView {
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

- (void)test_focus_startsOnTheCurrentTab {
    [self makeStripWithPlaylists:4 width:600];
    [self.window makeFirstResponder:self.strip];
    [self press:NSEndFunctionKey];
    [self.window makeFirstResponder:nil];
    [self.window makeFirstResponder:self.strip];
    [self assertFrameIsOnTab:0];
}

- (void)test_frame_returnsToTheCurrentTab_afterAnotherSwitch {
    [self makeStripWithPlaylists:4 width:600];
    [self press:NSEndFunctionKey];
    plt_set_curr_idx (1); // (a hotkey, or another view)
    [self assertFrameIsOnTab:1];
    // It stays there, also when the playlist which was current before is current again
    plt_set_curr_idx (0);
    [self assertFrameIsOnTab:0];
}

- (void)test_frame_returnsToTheCurrentTab_afterAClick {
    [self makeStripWithPlaylists:4 width:600];
    [self press:NSRightArrowFunctionKey];
    [self press:NSRightArrowFunctionKey];
    NSRect third = self.frameRect;
    [self press:NSRightArrowFunctionKey];
    [self.strip mouseDown:[self mouseEvent:NSEventTypeLeftMouseDown inMiddleOf:third]];
    [self.strip mouseUp:[self mouseEvent:NSEventTypeLeftMouseUp inMiddleOf:third]];
    XCTAssertEqual(plt_get_curr_idx (), 2);
    [self assertFrameIsOnTab:2];
}

- (void)test_frame_followsAnotherSwitch_andScrolls {
    [self makeStripWithPlaylists:12 width:300];
    NSRect first = self.frameRect;
    plt_set_curr_idx (plt_get_count () - 1);
    [self.strip widgetMessage:DB_EV_PLAYLISTSWITCHED ctx:0 p1:0 p2:0];
    [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.1]];
    [self assertFrameIsInside];
    XCTAssertGreaterThan(NSMinX (self.frameRect), NSMinX (first));
}

- (void)test_frame_staysWithItsTab_whenTabsAreMoved {
    [self makeStripWithPlaylists:4 width:600];
    [self press:NSRightArrowFunctionKey];
    [self press:NSRightArrowFunctionKey];
    ddb_playlist_t *highlighted = deadbeef->plt_get_for_idx (2);
    plt_move (2, 0);
    XCTAssertNotEqual(deadbeef->plt_get_idx (highlighted), 2);
    [self assertFrameIsOnTab:deadbeef->plt_get_idx (highlighted)];
    deadbeef->plt_unref (highlighted);
}

- (void)test_frame_staysWithItsTab_whenAnotherTabIsClosed {
    [self makeStripWithPlaylists:4 width:600];
    [self press:NSRightArrowFunctionKey];
    [self press:NSRightArrowFunctionKey];
    [self removePlaylist:1];
    [self assertFrameIsOnTab:1];
    XCTAssertEqual(plt_get_curr_idx (), 0);
}

- (void)test_frame_goesToTheCurrentTab_whenItsTabIsClosed {
    [self makeStripWithPlaylists:4 width:600];
    [self press:NSRightArrowFunctionKey];
    [self press:NSRightArrowFunctionKey];
    [self removePlaylist:2];
    [self assertFrameIsOnTab:0];
}

- (void)test_f2_renamesTheTabWithTheFrame {
    [self makeStripWithPlaylists:4 width:600];
    TabStripTestCommands *commands = [TabStripTestCommands new];
    commands.renamedIndex = -1;
    self.strip.playlistCommands = commands;
    [self press:NSRightArrowFunctionKey];
    [self press:NSF2FunctionKey];
    XCTAssertEqual(commands.renamedIndex, 1);
    XCTAssertEqual(plt_get_curr_idx (), 0);
    XCTAssertEqualObjects(commands.renameView, self.strip);
    XCTAssertTrue(NSEqualRects (commands.renameRect, self.frameRect));
}

- (void)test_contextMenuByKeyboard_isThatOfTheTabWithTheFrame {
    [self makeStripWithPlaylists:12 width:300];
    [self press:NSEndFunctionKey];
    [self press:NSLeftArrowFunctionKey];
    NSRect anchor = [self.strip selectionAnchorRect];
    XCTAssertTrue(NSEqualRects (anchor, self.frameRect));
    [self assertFrameIsInside];
    // What AppKit passes for a menu which the keyboard asks for
    NSMenu *menu = [self.strip menuForEvent:[self mouseEvent:NSEventTypeRightMouseDown inMiddleOf:anchor]];
    XCTAssertTrue([menu isKindOfClass:PlaylistContextMenu.class]);
    XCTAssertEqual(self.strip.clickedTab, plt_get_count () - 2);
    XCTAssertEqual(plt_get_curr_idx (), 0);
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
    [self press:' '];
    [self press:NSF2FunctionKey];
    XCTAssertTrue(NSIsEmptyRect (self.frameRect));
    XCTAssertTrue(NSIsEmptyRect ([self.strip selectionAnchorRect]));
}

#ifdef __APPLE__

- (void)test_accessibility_tabGroupWithTheTabs {
    [self makeStripWithPlaylists:4 width:600];
    [self.window makeFirstResponder:self.strip];
    [self press:NSRightArrowFunctionKey];
    XCTAssertEqualObjects(self.strip.accessibilityRole, NSAccessibilityTabGroupRole);
    NSArray<NSAccessibilityElement *> *tabs = self.strip.accessibilityChildren;
    XCTAssertEqual(tabs.count, (NSUInteger)plt_get_count ());
    // The current playlist is the selected tab, the one with the frame has the focus
    XCTAssertEqualObjects(tabs[0].accessibilityValue, @YES);
    XCTAssertEqualObjects(tabs[1].accessibilityValue, @NO);
    XCTAssertTrue(tabs[0].isAccessibilitySelected);
    XCTAssertFalse(tabs[0].isAccessibilityFocused);
    XCTAssertTrue(tabs[1].isAccessibilityFocused);
    XCTAssertEqualObjects([self.strip accessibilityFocusedUIElement], tabs[1]);
    XCTAssertGreaterThan(tabs[1].accessibilityLabel.length, 0u);

    [self press:' '];
    tabs = self.strip.accessibilityChildren;
    XCTAssertEqualObjects(tabs[0].accessibilityValue, @NO);
    XCTAssertEqualObjects(tabs[1].accessibilityValue, @YES);

    [self.window makeFirstResponder:nil];
    tabs = self.strip.accessibilityChildren;
    XCTAssertFalse(tabs[1].isAccessibilityFocused);
}

#endif

@end
