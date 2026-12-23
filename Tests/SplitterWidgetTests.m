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
#import "PlaceholderWidget.h"
#import "SplitterWidget.h"

// The modes, as they are in the layout files
static const NSInteger kProportional = 0;
static const NSInteger kHoldFirst = 1;
static const NSInteger kHoldSecond = 2;

static const NSSize kSmall = {190, 180};
static const NSSize kLarge = {800, 500};

@interface HSplitterWidget (Tests)
@property (nonatomic,readonly) NSSplitView *splitView;
- (void)holdFirstAction:(NSMenuItem *)sender;
@end

/// The dependencies of the widgets; counts the changes of the layout, and the undo steps which they are.
@interface SplitterTestDeps : NSObject <DesignModeDepsProtocol,DesignModeStateProtocol,WidgetFactoryProtocol>
@property (nonatomic) BOOL enabled;
@property (nonatomic) NSInteger layoutChangeCount;
@property (nonatomic) NSInteger undoStepCount;
@property (nonatomic) NSInteger coalescingUndoDepth;
@property (nonatomic) BOOL isCoalescedStepCounted;
@end

@implementation SplitterTestDeps

- (id<DesignModeStateProtocol>)state {
    return self;
}

- (id<WidgetFactoryProtocol>)factory {
    return self;
}

- (id<WidgetSerializerProtocol>)serializer {
    return nil;
}

- (id<WidgetMenuBuilderProtocol>)menuBuilder {
    return nil;
}

- (NSUndoManager *)undoManager {
    return nil;
}

- (id<WidgetProtocol>)createWidgetWithType:(NSString *)type {
    return [[PlaceholderWidget alloc] initWithDeps:self];
}

- (NSArray<NSString *> *)types {
    return @[];
}

- (NSString *)displayNameForType:(NSString *)type {
    return type;
}

- (id<WidgetProtocol>)rootWidget {
    return nil;
}

- (void)load {
}

- (void)layoutDidChange {
    self.layoutChangeCount++;
}

- (void)layoutDidChangeWithActionName:(NSString *)actionName {
    self.layoutChangeCount++;
    if (self.coalescingUndoDepth == 0 || !self.isCoalescedStepCounted) {
        self.undoStepCount++;
    }
    self.isCoalescedStepCounted = self.coalescingUndoDepth > 0;
}

- (void)layoutDidChangeWithoutUndo {
    self.layoutChangeCount++;
}

- (void)layoutIsChangingLive {
    self.layoutChangeCount++;
}

- (void)beginCoalescingUndo {
    if (self.coalescingUndoDepth++ == 0) {
        self.isCoalescedStepCounted = NO;
    }
}

- (void)endCoalescingUndo {
    self.coalescingUndoDepth--;
}

- (NSDictionary *)currentLayoutDictionary {
    return nil;
}

- (BOOL)applyLayoutDictionary:(NSDictionary *)layout {
    return NO;
}

@end

@interface SplitterWidgetTests : XCTestCase

@property (nonatomic) SplitterTestDeps *deps;
@property (nonatomic) NSWindow *window;

@end

@implementation SplitterWidgetTests

- (void)setUp {
    [NSApplication sharedApplication];
    self.deps = [SplitterTestDeps new];
}

- (void)tearDown {
    [self.window orderOut:nil];
    self.window = nil;
    self.deps = nil;
}

#pragma mark - Helpers

- (HSplitterWidget *)splitterOfClass:(Class)cls mode:(NSInteger)mode position:(CGFloat)position {
    HSplitterWidget *splitter = [[cls alloc] initWithDeps:self.deps];
    [splitter deserializeFromSettingsDictionary:@{@"holdingMode": @(mode), @"position": @(position)}];
    return splitter;
}

/// The splitter as the content of a window, which is not visible to the user
- (void)openWindowWithSplitter:(HSplitterWidget *)splitter size:(NSSize)size {
    self.window = [[NSWindow alloc] initWithContentRect:NSMakeRect(100, 100, size.width, size.height)
                                              styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskResizable
                                                backing:NSBackingStoreBuffered
                                                  defer:NO];
    self.window.releasedWhenClosed = NO;
    self.window.alphaValue = 0;
    NSView *contentView = self.window.contentView;
    [contentView addSubview:splitter.view];
    [splitter.view.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor].active = YES;
    [splitter.view.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor].active = YES;
    [splitter.view.topAnchor constraintEqualToAnchor:contentView.topAnchor].active = YES;
    [splitter.view.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor].active = YES;
    [self.window orderBack:nil];
    [contentView layoutSubtreeIfNeeded];
    [splitter configure];
}

- (void)resizeTo:(NSSize)size {
    [self.window setContentSize:size];
    [self.window.contentView layoutSubtreeIfNeeded];
}

- (CGFloat)sizeOfPane:(NSInteger)index ofSplitter:(HSplitterWidget *)splitter {
    NSSize size = splitter.splitView.arrangedSubviews[index].frame.size;
    return splitter.splitView.isVertical ? size.width : size.height;
}

- (CGFloat)savedPositionOfSplitter:(HSplitterWidget *)splitter {
    return [splitter.serializedSettingsDictionary[@"position"] doubleValue];
}

- (void)dragDividerOfSplitter:(HSplitterWidget *)splitter by:(CGFloat)delta {
    NSSplitView *splitView = splitter.splitView;
    CGFloat from = [self sizeOfPane:0 ofSplitter:splitter] + 0.5;
    NSPoint start = splitView.isVertical ? NSMakePoint(from, 20) : NSMakePoint(20, from);
    NSPoint end = splitView.isVertical ? NSMakePoint(from + delta, 20) : NSMakePoint(20, from + delta);

    NSEvent * (^event)(NSEventType, NSPoint) = ^(NSEventType type, NSPoint point) {
        return [NSEvent mouseEventWithType:type
                                  location:[splitView convertPoint:point toView:nil]
                             modifierFlags:0
                                 timestamp:NSProcessInfo.processInfo.systemUptime
                              windowNumber:self.window.windowNumber
                                   context:nil
                               eventNumber:0
                                clickCount:1
                                  pressure:1];
    };
    NSPoint middle = NSMakePoint((start.x + end.x) / 2, (start.y + end.y) / 2);
    // The split view takes the rest of the drag out of the event queue
    [NSApp postEvent:event(NSEventTypeLeftMouseDragged, middle) atStart:NO];
    [NSApp postEvent:event(NSEventTypeLeftMouseDragged, end) atStart:NO];
    [NSApp postEvent:event(NSEventTypeLeftMouseUp, end) atStart:NO];
    [splitView mouseDown:event(NSEventTypeLeftMouseDown, start)];
    [self.window.contentView layoutSubtreeIfNeeded];
}

#pragma mark - A window which opens small

- (void)test_openSmallThenLarge_holdFirst_firstPaneHasItsSize {
    for (Class cls in @[HSplitterWidget.class, VSplitterWidget.class]) {
        HSplitterWidget *splitter = [self splitterOfClass:cls mode:kHoldFirst position:350];
        [self openWindowWithSplitter:splitter size:kSmall];
        XCTAssertLessThan([self sizeOfPane:0 ofSplitter:splitter], 200);

        [self resizeTo:kLarge];

        XCTAssertEqualWithAccuracy([self sizeOfPane:0 ofSplitter:splitter], 350, 1);
    }
}

- (void)test_openSmallThenLarge_holdSecond_secondPaneHasItsSize {
    for (Class cls in @[HSplitterWidget.class, VSplitterWidget.class]) {
        HSplitterWidget *splitter = [self splitterOfClass:cls mode:kHoldSecond position:350];
        [self openWindowWithSplitter:splitter size:kSmall];

        [self resizeTo:kLarge];

        XCTAssertEqualWithAccuracy([self sizeOfPane:1 ofSplitter:splitter], 349, 1);
    }
}

- (void)test_openSmallThenLarge_proportionalWithLeastSize_isProportional {
    HSplitterWidget *splitter = [self splitterOfClass:HSplitterWidget.class mode:kProportional position:0.5];
    [splitter.childWidgets[0].view.widthAnchor constraintGreaterThanOrEqualToConstant:158].active = YES;
    [self openWindowWithSplitter:splitter size:kSmall];
    XCTAssertEqualWithAccuracy([self sizeOfPane:0 ofSplitter:splitter], 158, 1);

    [self resizeTo:kLarge];

    XCTAssertEqualWithAccuracy([self sizeOfPane:0 ofSplitter:splitter], 400, 1);
}

- (void)test_openSmallThenLarge_nestedSplitterWithoutRoom_isProportional {
    HSplitterWidget *outer = [self splitterOfClass:HSplitterWidget.class mode:kHoldFirst position:350];
    HSplitterWidget *inner = [self splitterOfClass:HSplitterWidget.class mode:kProportional position:0.5];
    [outer replaceChild:outer.childWidgets[1] withChild:inner];
    [self openWindowWithSplitter:outer size:kSmall];

    [self resizeTo:kLarge];

    XCTAssertEqualWithAccuracy([self sizeOfPane:0 ofSplitter:outer], 350, 1);
    XCTAssertEqualWithAccuracy([self sizeOfPane:0 ofSplitter:inner], 225, 1);
    XCTAssertEqual([self savedPositionOfSplitter:inner], 0.5);
}

- (void)test_growingInSmallSteps_firstPaneTakesTheRoomUntilItHasItsSize {
    HSplitterWidget *splitter = [self splitterOfClass:HSplitterWidget.class mode:kHoldFirst position:350];
    [self openWindowWithSplitter:splitter size:kSmall];

    for (CGFloat width = kSmall.width; width <= kLarge.width; width += 10) {
        [self resizeTo:NSMakeSize(width, kSmall.height)];
        XCTAssertEqualWithAccuracy([self sizeOfPane:0 ofSplitter:splitter], MIN(350, width - 1), 1.5, @"width %g", width);
    }
}

#pragma mark - The saved position

- (void)test_resizingWindow_doesNotChangeSavedLayout {
    for (NSNumber *mode in @[@(kProportional), @(kHoldFirst), @(kHoldSecond)]) {
        CGFloat position = mode.integerValue == kProportional ? 0.3 : 350;
        HSplitterWidget *splitter = [self splitterOfClass:HSplitterWidget.class mode:mode.integerValue position:position];
        [self openWindowWithSplitter:splitter size:kSmall];
        XCTAssertEqual([self savedPositionOfSplitter:splitter], position);

        [self resizeTo:kLarge];
        [self resizeTo:kSmall];

        XCTAssertEqual([self savedPositionOfSplitter:splitter], position);
        XCTAssertEqual(self.deps.layoutChangeCount, 0);
    }
}

- (void)test_draggingDivider_isTheNewPosition {
    HSplitterWidget *splitter = [self splitterOfClass:HSplitterWidget.class mode:kHoldFirst position:350];
    [self openWindowWithSplitter:splitter size:NSMakeSize(500, 300)];

    [self dragDividerOfSplitter:splitter by:-50];

    XCTAssertEqualWithAccuracy([self savedPositionOfSplitter:splitter], 300, 1);
    XCTAssertGreaterThan(self.deps.layoutChangeCount, 0);

    [self resizeTo:kSmall];
    [self resizeTo:kLarge];

    XCTAssertEqualWithAccuracy([self sizeOfPane:0 ofSplitter:splitter], 300, 1);
}

- (void)test_draggingDivider_isOneUndoStep {
    HSplitterWidget *splitter = [self splitterOfClass:HSplitterWidget.class mode:kHoldFirst position:200];
    [self openWindowWithSplitter:splitter size:NSMakeSize(500, 300)];

    [self dragDividerOfSplitter:splitter by:-50];
    XCTAssertEqual(self.deps.layoutChangeCount, 2);
    XCTAssertEqual(self.deps.undoStepCount, 1);
    XCTAssertEqual(self.deps.coalescingUndoDepth, 0);

    [self dragDividerOfSplitter:splitter by:80];
    XCTAssertEqual(self.deps.undoStepCount, 2);
    [self dragDividerOfSplitter:splitter by:0];
    XCTAssertEqual(self.deps.undoStepCount, 2);
    XCTAssertEqual(self.deps.coalescingUndoDepth, 0);
}

- (void)test_choosingTheSameModeInSmallWindow_keepsSavedPosition {
    HSplitterWidget *splitter = [self splitterOfClass:HSplitterWidget.class mode:kHoldFirst position:350];
    [self openWindowWithSplitter:splitter size:kSmall];

    [splitter holdFirstAction:nil];

    XCTAssertEqual([self savedPositionOfSplitter:splitter], 350);
}

#pragma mark - Layout editing

- (void)test_replacingWidgetInSmallWindow_keepsPosition {
    HSplitterWidget *splitter = [self splitterOfClass:HSplitterWidget.class mode:kHoldFirst position:350];
    [self openWindowWithSplitter:splitter size:kSmall];

    [splitter replaceChild:splitter.childWidgets[1] withChild:[self.deps createWidgetWithType:@"Placeholder"]];
    [self resizeTo:kLarge];
    XCTAssertEqualWithAccuracy([self sizeOfPane:0 ofSplitter:splitter], 350, 1);

    [splitter removeChild:splitter.childWidgets[0]];
    [self.window.contentView layoutSubtreeIfNeeded];
    XCTAssertEqualWithAccuracy([self sizeOfPane:0 ofSplitter:splitter], 350, 1);
    XCTAssertEqual([self savedPositionOfSplitter:splitter], 350);
}

@end
