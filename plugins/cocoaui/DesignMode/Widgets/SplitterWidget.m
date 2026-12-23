//
//  SplitterWidget.m
//  deadbeef
//
//  Created by Oleksiy Yakovenko on 20/02/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import "Localization.h"
#import "SplitterWidget.h"
#import "WidgetFactory.h"
#import "PlaceholderWidget.h"

typedef NS_ENUM(NSInteger,HoldingMode) {
    HoldingModeProportional = 0,
    HoldingModeFirst = 1,
    HoldingModeSecond = 2,
};

#pragma mark - DesignModeSplitView

/// Reports the beginning and the end of the divider drag, so the whole drag can be a single undo operation.
@interface DesignModeSplitView : NSSplitView

@property (nonatomic,weak) id<DesignModeStateProtocol> state;
@property (nonatomic,readonly) BOOL isHandlingMouse; // the panes are resized by the user, and not by the layout
@property (nonatomic) BOOL isDragging; // the divider was moved, and the mouse button is not released yet

/// Must be called before the layout is changed by a drag of the divider
- (void)dividerWillChangeLayout;

@end

@implementation DesignModeSplitView

- (void)mouseDown:(NSEvent *)event {
    [self endDrag]; // the release of the previous drag may have been lost
    // On macOS, the divider is dragged inside of the super's mouseDown, which returns on mouse up.
    _isHandlingMouse = YES;
    [super mouseDown:event];
    _isHandlingMouse = NO;
    [self endDrag];
}

// Outside of macOS, mouseDown returns at once, and the divider is dragged here
- (void)mouseDragged:(NSEvent *)event {
    _isHandlingMouse = YES;
    [super mouseDragged:event];
    _isHandlingMouse = NO;
}

- (void)mouseUp:(NSEvent *)event {
    [super mouseUp:event];
    [self endDrag];
}

- (void)viewWillMoveToWindow:(NSWindow *)newWindow {
    [super viewWillMoveToWindow:newWindow];
    if (newWindow == nil) {
        [self endDrag]; // removed in the middle of a drag
    }
}

- (void)dividerWillChangeLayout {
    if (!self.isDragging) {
        self.isDragging = YES;
        [self.state beginCoalescingUndo];
    }
}

- (void)endDrag {
    if (self.isDragging) {
        self.isDragging = NO;
        [self.state endCoalescingUndo];
    }
}

@end

#pragma mark - HSplitterWidget

@interface HSplitterWidget() <NSSplitViewDelegate>

@property (nonatomic) DesignModeSplitView *splitView;
@property (nonatomic,weak) id<DesignModeDepsProtocol> deps;

// The place which the user wants, in the unit of the holding mode. The panes may be elsewhere, while the window is too small for it.
@property (nonatomic) CGFloat normalizedDividerPosition;
@property (nonatomic) CGFloat lastSplitViewSize; // the size for which the position was applied last
@property (nonatomic) CGFloat lastFirstPaneSize;
@property (nonatomic) HoldingMode holdingMode;
@property (nonatomic) BOOL isLocked;

@property (nonatomic) BOOL isPositionTrackingEnabled; // must be set to true when the splitview gets its final bounds

@property (nonatomic) BOOL needsConfigure; // configure was called before the view got its size

//@property (nonatomic,readonly) CGFloat viewDividerPosition;
@property (nonatomic,readonly) CGFloat splitViewSize;
@property (nonatomic,readonly) CGFloat firstPaneSize;
@property (nonatomic,readonly) CGFloat secondPaneSize;


@end

@implementation HSplitterWidget

+ (NSString *)widgetType {
    return @"HSplitter";
}

- (BOOL)isVertical {
    return NO;
}

- (instancetype)initWithDeps:(id<DesignModeDepsProtocol>)deps {
    self = [super initWithDeps:deps];
    if (self == nil) {
        return nil;
    }

    _deps = deps;

    _splitView = [[DesignModeSplitView alloc] initWithFrame:NSZeroRect];
    _splitView.state = deps.state;
    _splitView.arrangesAllSubviews = NO;
    _splitView.vertical = !self.isVertical; // The NSSplitView.vertical means the divider line orientation

    // Default settings

    self.holdingMode = HoldingModeProportional;
    _normalizedDividerPosition = 0.5;
    _isLocked = NO;
    _splitView.dividerStyle = NSSplitViewDividerStyleThin;

    id<WidgetProtocol> pane1 = [deps.factory createWidgetWithType:PlaceholderWidget.widgetType];
    id<WidgetProtocol> pane2 = [deps.factory createWidgetWithType:PlaceholderWidget.widgetType];

    [self appendChild:pane1];
    [self appendChild:pane2];

    [_splitView insertArrangedSubview:pane1.view atIndex:0];
    [_splitView insertArrangedSubview:pane2.view atIndex:1];

    _splitView.translatesAutoresizingMaskIntoConstraints = NO;
    [self.topLevelView addSubview:_splitView];
    [_splitView.leadingAnchor constraintEqualToAnchor:self.topLevelView.leadingAnchor].active = YES;
    [_splitView.trailingAnchor constraintEqualToAnchor:self.topLevelView.trailingAnchor].active = YES;
    [_splitView.topAnchor constraintEqualToAnchor:self.topLevelView.topAnchor].active = YES;
    [_splitView.bottomAnchor constraintEqualToAnchor:self.topLevelView.bottomAnchor].active = YES;

    _splitView.delegate = self;

    return self;
}

- (void)appendChild:(id<WidgetProtocol>)child {
    // This is called when new splitter is created
    [super appendChild:child];
}

- (void)removeChild:(id<WidgetProtocol>)child {
    [super removeChild:child];
    id<WidgetProtocol> pane = [self.deps.factory createWidgetWithType:PlaceholderWidget.widgetType];
    if (self.splitView.arrangedSubviews[0] == child.view) {
        [child.view removeFromSuperview];
        [_splitView insertArrangedSubview:pane.view atIndex:0];
        [super insertChild:pane atIndex:0];
    }
    else {
        [child.view removeFromSuperview];
        [_splitView insertArrangedSubview:pane.view atIndex:1];
        [super insertChild:pane atIndex:1];
    }
    [self updateHoldingPriorities];
}

- (CGFloat)dividerPositionFromNormalized:(CGFloat)dividerPosition {
    switch (self.holdingMode) {
    case HoldingModeProportional:
        return dividerPosition * self.splitViewSize;
    case HoldingModeFirst:
        return dividerPosition;
    case HoldingModeSecond:
        return self.splitViewSize - dividerPosition;
    }
    return 0;
}

- (void)updateDividerPositionFromNormalized:(CGFloat)dividerPosition {
    CGFloat splitViewSize = self.splitViewSize;
    CGFloat position = [self dividerPositionFromNormalized:dividerPosition];

    // Lock the splitView's own size while applying the divider position, so that Auto Layout
    // cannot satisfy setPosition: by resizing an ancestor NSSplitView instead of moving this divider.
    NSLayoutDimension *sizeAnchor = self.splitView.isVertical ? self.splitView.widthAnchor : self.splitView.heightAnchor;
    NSLayoutConstraint *lockSizeConstraint = [sizeAnchor constraintEqualToConstant:splitViewSize];
    lockSizeConstraint.priority = NSLayoutPriorityRequired - 1;
    lockSizeConstraint.active = YES;

    [self.splitView setPosition:position ofDividerAtIndex:0];
    // HACK: sometimes setPosition will not apply the change, and needs to be called twice.
    // This seems to be a framework bug.
    [self.splitView setPosition:position ofDividerAtIndex:0];

    lockSizeConstraint.active = NO;
}

- (void)replaceChild:(id<WidgetProtocol>)child withChild:(id<WidgetProtocol>)newChild {
    if (self.splitView.arrangedSubviews[0] == child.view) {
        [child.view removeFromSuperview];
        [_splitView insertArrangedSubview:newChild.view atIndex:0];
        [self.childWidgets removeObject:child];
        [self.childWidgets insertObject:newChild atIndex:0];
    }
    else {
        [child.view removeFromSuperview];
        [_splitView insertArrangedSubview:newChild.view atIndex:1];
        [self.childWidgets removeObject:child];
        [self.childWidgets insertObject:newChild atIndex:1];
    }
    child.parentWidget = nil;
    newChild.parentWidget = self;

    [self updateHoldingPriorities];
    [self configure];
}

- (CGFloat)splitViewSize {
    return self.splitView.isVertical ? NSWidth(self.splitView.frame) : NSHeight(self.splitView.frame);
}

- (CGFloat)firstPaneSize {
    return self.splitView.isVertical ? NSWidth(self.splitView.arrangedSubviews[0].frame) : NSHeight(self.splitView.arrangedSubviews[0].frame);
}

- (CGFloat)secondPaneSize {
    return self.splitView.isVertical ? NSWidth(self.splitView.arrangedSubviews[1].frame) : NSHeight(self.splitView.arrangedSubviews[1].frame);
}

- (void)updateNormalizedDividerPosition {
    if (!self.isPositionTrackingEnabled) {
        return;
    }
    CGFloat splitViewSize = self.splitViewSize;

    switch (self.holdingMode) {
    case HoldingModeProportional:
        if (splitViewSize > 1) {
            self.normalizedDividerPosition = self.firstPaneSize / splitViewSize;
        }
        else {
            self.normalizedDividerPosition = 0.5;
        }
        break;
    case HoldingModeFirst:
        self.normalizedDividerPosition = self.firstPaneSize;
        break;
    case HoldingModeSecond:
        self.normalizedDividerPosition = splitViewSize - self.firstPaneSize;
        break;
    }
}

#define HOLD_LOW (NSLayoutPriorityDefaultLow+0)
#define HOLD_HIGH (NSLayoutPriorityDefaultLow+1)

- (void)setHoldingMode:(HoldingMode)holdingMode {
    // An unknown value of a layout file is Proportional
    BOOL isFixed = holdingMode == HoldingModeFirst || holdingMode == HoldingModeSecond;
    _holdingMode = isFixed ? holdingMode : HoldingModeProportional;
    [self updateHoldingPriorities];
}

// The priorities belong to the panes of the split view, and may be lost when a pane is replaced
- (void)updateHoldingPriorities {
    switch (self.holdingMode) {
    case HoldingModeProportional:
        [self.splitView setHoldingPriority:HOLD_LOW forSubviewAtIndex:0];
        [self.splitView setHoldingPriority:HOLD_LOW forSubviewAtIndex:1];
        break;
    case HoldingModeFirst:
        [self.splitView setHoldingPriority:HOLD_HIGH forSubviewAtIndex:0];
        [self.splitView setHoldingPriority:HOLD_LOW forSubviewAtIndex:1];
        break;
    case HoldingModeSecond:
        [self.splitView setHoldingPriority:HOLD_LOW forSubviewAtIndex:0];
        [self.splitView setHoldingPriority:HOLD_HIGH forSubviewAtIndex:1];
        break;
    }
}

- (NSDictionary *)serializedSettingsDictionary {
    return @{
        @"holdingMode": @(self.holdingMode),
        @"position": @(self.normalizedDividerPosition),
        @"isLocked": @(self.isLocked),
        @"thickDivider": @(self.splitView.dividerStyle == NSSplitViewDividerStyleThick),
    };
}

- (BOOL)deserializeFromSettingsDictionary:(NSDictionary *)dictionary {
    id holdingModeObject = dictionary[@"holdingMode"];
    if ([holdingModeObject isKindOfClass:NSNumber.class]) {
        NSNumber *holdingModeNumber = holdingModeObject;
        self.holdingMode = (HoldingMode)holdingModeNumber.integerValue;
    }

    id positionObject = dictionary[@"position"];
    if ([positionObject isKindOfClass:NSNumber.class]) {
        NSNumber *positionNumber = positionObject;
        self.normalizedDividerPosition = positionNumber.doubleValue;
    }

    id isLockedObject = dictionary[@"isLocked"];
    if ([isLockedObject isKindOfClass:NSNumber.class]) {
        NSNumber *isLockedNumber = isLockedObject;
        self.isLocked = isLockedNumber.boolValue;
    }

    id thickDividerObject = dictionary[@"thickDivider"];
    if ([thickDividerObject isKindOfClass:NSNumber.class]) {
        NSNumber *thickDividerNumber = thickDividerObject;
        self.splitView.dividerStyle = thickDividerNumber.boolValue ? NSSplitViewDividerStyleThick : NSSplitViewDividerStyleThin;
    }
    return YES;
}

- (void)configure {
    if (self.view.window == nil) {
        return;
    }
    if (NSWidth(self.view.frame) == 0 || NSHeight(self.view.frame) == 0) {
        // The window was not laid out yet (GTK4 does it only after the launch): the position is applied when the size is known
        self.needsConfigure = YES;
        return;
    }
    self.needsConfigure = NO;
    self.splitView.delegate = nil;

    self.isPositionTrackingEnabled = NO;

    [self updateDividerPositionFromNormalized: self.normalizedDividerPosition];
    [self.splitView layoutSubtreeIfNeeded];

    [super configure];

    self.isPositionTrackingEnabled = YES;

    self.splitView.delegate = self;
    [self rememberSizes];
}

- (void)rememberSizes {
    self.lastSplitViewSize = self.splitViewSize;
    self.lastFirstPaneSize = self.firstPaneSize;
}

// The split view resizes the panes starting from the sizes which they have. If it was too small for the wanted position,
// they are not the wanted ones, so the position has to be applied again, until there's enough room for it.
- (void)restoreDividerPosition {
    if (fabs(self.firstPaneSize - [self dividerPositionFromNormalized:self.normalizedDividerPosition]) > 1) {
        self.splitView.delegate = nil;
        [self updateDividerPositionFromNormalized:self.normalizedDividerPosition];
        self.splitView.delegate = self;
    }
}

- (NSArray<NSMenuItem *> *)menuItems {
    NSMenuItem *holdFirst = [[NSMenuItem alloc] initWithTitle:_(@"Hold First") action:@selector(holdFirstAction:) keyEquivalent:@""];
    holdFirst.state = self.holdingMode == HoldingModeFirst ? NSControlStateValueOn : NSControlStateValueOff;
    holdFirst.target = self;

    NSMenuItem *holdSecond = [[NSMenuItem alloc] initWithTitle:_(@"Hold Second") action:@selector(holdSecondAction:) keyEquivalent:@""];
    holdSecond.state = self.holdingMode == HoldingModeSecond ? NSControlStateValueOn : NSControlStateValueOff;
    holdSecond.target = self;

    NSMenuItem *holdProportional = [[NSMenuItem alloc] initWithTitle:_(@"Proportional Sizing") action:@selector(holdProportionalAction:) keyEquivalent:@""];
    holdProportional.state = self.holdingMode == HoldingModeProportional ? NSControlStateValueOn : NSControlStateValueOff;
    holdProportional.target = self;

    NSMenuItem *lockItem = [[NSMenuItem alloc] initWithTitle:_(@"Lock Splitter Position") action:@selector(lockAction:) keyEquivalent:@""];
    lockItem.state = self.isLocked ? NSControlStateValueOn : NSControlStateValueOff;
    lockItem.target = self;

    NSMenuItem *dividerSize = [[NSMenuItem alloc] initWithTitle:_(@"Thick Splitter") action:@selector(thickDividerToggleAction:) keyEquivalent:@""];
    dividerSize.target = self;
    BOOL isThick = (self.splitView.dividerStyle == NSSplitViewDividerStyleThick);
    dividerSize.state = isThick ? NSControlStateValueOn : NSControlStateValueOff;

    return @[
        lockItem,
        dividerSize,
        [NSMenuItem separatorItem],
        holdFirst,
        holdSecond,
        holdProportional,
    ];
}

- (void)changeHoldingMode:(HoldingMode)holdingMode {
    if (holdingMode == self.holdingMode) {
        return;
    }
    self.holdingMode = holdingMode;
    // The mode defines the unit of the position (a fraction of the size, or points), so convert it before it's saved
    [self updateNormalizedDividerPosition];
    [self.deps.state layoutDidChangeWithActionName:_(@"Change Splitter Mode")];
}

- (void)holdFirstAction:(NSMenuItem *)sender {
    [self changeHoldingMode:HoldingModeFirst];
}

- (void)holdSecondAction:(NSMenuItem *)sender {
    [self changeHoldingMode:HoldingModeSecond];
}

- (void)holdProportionalAction:(NSMenuItem *)sender {
    [self changeHoldingMode:HoldingModeProportional];
}

- (void)lockAction:(NSMenuItem *)sender {
    self.isLocked = !self.isLocked;
    [self.deps.state layoutDidChangeWithActionName:_(@"Lock Splitter")];
}

- (void)thickDividerToggleAction:(NSMenuItem *)sender {
    BOOL isThick = (self.splitView.dividerStyle != NSSplitViewDividerStyleThick);
    self.splitView.dividerStyle = isThick ? NSSplitViewDividerStyleThick : NSSplitViewDividerStyleThin;
    [self.deps.state layoutDidChangeWithActionName:_(@"Change Splitter Size")];
}

#pragma mark - NSSplitViewDelegate

// Called when user or the splitview itself resizes subview. Only the user changes the wanted position, and the layout: a resize
// of the window must not, because a small window squeezes the panes.
// Nothing should happen, if the split view is not fully configured (doesn't have both panes, or the initial position was not applied yet)
- (void)splitViewDidResizeSubviews:(NSNotification *)notification {
    CGFloat splitViewSize = self.splitViewSize;
    if (splitViewSize != 0 && self.needsConfigure) {
        self.needsConfigure = NO;
        // Not from inside of the layout pass
        __weak HSplitterWidget *weakSelf = self;
        dispatch_async (dispatch_get_main_queue (), ^{
            [weakSelf configure];
        });
        return;
    }
    if (splitViewSize == 0 || !self.isPositionTrackingEnabled) {
        return;
    }

    if (!self.splitView.isHandlingMouse) {
        // The notification of macOS may have a divider index here too
        if (splitViewSize != self.lastSplitViewSize) {
            [self restoreDividerPosition];
        }
        [self rememberSizes];
        return;
    }

    // A click which doesn't move the divider is not a new position
    BOOL isMoved = self.firstPaneSize != self.lastFirstPaneSize;
    [self rememberSizes];
    if (!isMoved || notification.userInfo[@"NSSplitViewDividerIndex"] == nil) {
        return;
    }
    [self updateNormalizedDividerPosition];
    [self.splitView dividerWillChangeLayout];
    [self.deps.state layoutDidChangeWithActionName:_(@"Move Splitter")];
}

- (CGFloat)splitView:(NSSplitView *)splitView constrainSplitPosition:(CGFloat)proposedPosition ofSubviewAt:(NSInteger)dividerIndex {
    return self.isLocked ? self.firstPaneSize : proposedPosition;
}

@end

#pragma mark - VSplitterWidget

@implementation VSplitterWidget

+ (NSString *)widgetType {
    return @"VSplitter";
}

- (BOOL)isVertical {
    return YES;
}

@end
