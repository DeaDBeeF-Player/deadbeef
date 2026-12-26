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
#import "AddShortcutActionWindowController.h"
#import "KeyViewLoop.h"
#import "RelocateWindowController.h"

/// The windows are not shown: they are only told that they became the key window. Which controls take part besides the
/// text fields and lists depends on the user's setting "Keyboard navigation", so that only those are looked for.
@interface KeyViewLoopTests : XCTestCase

@end

@implementation KeyViewLoopTests

- (void)setUp {
    [KeyViewLoop start];
}

- (void)becomeKey:(NSWindow *)window {
    [NSNotificationCenter.defaultCenter postNotificationName:NSWindowDidBecomeKeyNotification object:window];
}

/// The views which Tab (or Shift+Tab) goes to from the view, until it comes back to it
- (NSArray<NSView *> *)viewsReachedFrom:(NSView *)first backwards:(BOOL)backwards {
    NSWindow *window = first.window;
    NSMutableArray<NSView *> *views = [NSMutableArray new];
    NSView *view = first;
    for (int i = 0; i < 20; i++) {
        if (backwards) {
            [window selectKeyViewPrecedingView:view];
        }
        else {
            [window selectKeyViewFollowingView:view];
        }
        NSResponder *responder = window.firstResponder;
        if ([responder isKindOfClass:NSTextView.class] && [((NSTextView *)responder).delegate isKindOfClass:NSView.class]) {
            responder = (NSView *)((NSTextView *)responder).delegate; // the field which is edited
        }
        if (![responder isKindOfClass:NSView.class] || responder == first) {
            break;
        }
        view = (NSView *)responder;
        [views addObject:view];
    }
    return views;
}

- (void)test_relocate_tabReachesBothFields {
    RelocateWindowController *controller = [[RelocateWindowController alloc] initWithSourcePath:@"/a" destinationPath:@"/b"];
    NSTextField *source = [controller valueForKey:@"sourceTextField"];
    NSTextField *destination = [controller valueForKey:@"destinationTextField"];
    [controller.window layoutIfNeeded];
    [self becomeKey:controller.window];
    XCTAssertTrue([[self viewsReachedFrom:source backwards:NO] containsObject:destination]);
    XCTAssertTrue([[self viewsReachedFrom:source backwards:YES] containsObject:destination]);
}

- (void)test_addAction_tabReachesTheList {
    AddShortcutActionWindowController *controller = [[AddShortcutActionWindowController alloc] initWithGroups:@[]];
    [controller.window layoutIfNeeded]; // (makes the views)
    NSView *searchField = [controller valueForKey:@"searchField"];
    NSView *outlineView = [controller valueForKey:@"outlineView"];
    XCTAssertNotNil(outlineView);
    [self becomeKey:controller.window];
    XCTAssertTrue([[self viewsReachedFrom:searchField backwards:NO] containsObject:outlineView]);
    XCTAssertTrue([[self viewsReachedFrom:searchField backwards:YES] containsObject:outlineView]);
}

- (void)test_viewWhichIsAddedLater_isReachedInTheOrderOfThePlaces {
    NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect (0, 0, 200, 200) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:YES];
    window.releasedWhenClosed = NO;
    window.autorecalculatesKeyViewLoop = NO;
    NSTextField *top = [[NSTextField alloc] initWithFrame:NSMakeRect (10, 150, 100, 24)];
    NSTextField *middle = [[NSTextField alloc] initWithFrame:NSMakeRect (10, 100, 100, 24)];
    NSTextField *bottom = [[NSTextField alloc] initWithFrame:NSMakeRect (10, 50, 100, 24)];
    [window.contentView addSubview:bottom];
    [window.contentView addSubview:top];
    window.initialFirstResponder = top;
    [self becomeKey:window];
    XCTAssertEqualObjects([self viewsReachedFrom:top backwards:NO], (@[bottom]));
    [window.contentView addSubview:middle];
    XCTAssertEqualObjects([self viewsReachedFrom:top backwards:NO], (@[middle, bottom]));
    XCTAssertEqualObjects([self viewsReachedFrom:top backwards:YES], (@[bottom, middle]));
}

@end
