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
#import "RenameTabViewController.h"

/// Counts how often it is closed, without being shown.
@interface RenameTabTestPopover : NSPopover
@property (nonatomic) NSInteger closeCount;
@end

@implementation RenameTabTestPopover

- (void)close {
    self.closeCount++;
}

@end

@interface RenameTabViewControllerTests : XCTestCase <RenameTabViewControllerDelegate>

@property (nonatomic) NSMutableArray<NSString *> *names;

@end

@implementation RenameTabViewControllerTests

- (void)setUp {
    self.names = [NSMutableArray new];
}

- (void)renameTabDone:(RenameTabViewController *)renameTabViewController withName:(NSString *)name {
    [self.names addObject:name];
}

/// The way the Tabs widget makes it
- (RenameTabTestPopover *)popoverForName:(NSString *)name {
    RenameTabTestPopover *popover = [RenameTabTestPopover new];
    RenameTabViewController *viewController = [RenameTabViewController new];
    viewController.name = name;
    viewController.popover = popover;
    viewController.delegate = self;
    popover.contentViewController = viewController;
    return popover;
}

- (NSButton *)doneButtonOf:(NSPopover *)popover {
    for (NSView *view in popover.contentViewController.view.subviews) {
        if ([view isKindOfClass:NSButton.class]) {
            return (NSButton *)view;
        }
    }
    return nil;
}

- (void)test_popover_released_goesWithItsController {
    __weak NSPopover *weakPopover;
    __weak NSViewController *weakController;
    @autoreleasepool {
        RenameTabTestPopover *popover = [self popoverForName:@"Tab 1"];
        weakPopover = popover;
        weakController = popover.contentViewController;
        XCTAssertNotNil(popover.contentViewController.view);
        XCTAssertNotNil(weakController);
    }
    XCTAssertNil(weakPopover);
    XCTAssertNil(weakController);
}

- (void)test_done_popoverOpen_tellsTheNameAndClosesIt {
    RenameTabTestPopover *popover = [self popoverForName:@"Tab 1"];
    NSButton *doneButton = [self doneButtonOf:popover];
    XCTAssertNotNil(doneButton);
    [doneButton performClick:nil];
    XCTAssertEqualObjects(self.names, @[@"Tab 1"]);
    XCTAssertEqual(popover.closeCount, 1);
}

@end
