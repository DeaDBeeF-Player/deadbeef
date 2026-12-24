//
//  DesignModeState.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 21/02/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import "DesignModeState.h"
#import "DesignModeDeps.h"
#import "Localization.h"
#import <AppKit/AppKit.h>
#include <deadbeef/deadbeef.h>

extern DB_functions_t *deadbeef;

static DesignModeState *_sharedInstance;

@interface DesignModeState()

@property (nonatomic,weak) id<DesignModeDepsProtocol> deps;
@property (nonatomic,readwrite) id<WidgetProtocol> rootWidget;
@property (nonatomic) BOOL isLoading;
@property (nonatomic,copy) NSDictionary *previousLayout;
@property (nonatomic) NSInteger coalescingUndoDepth;
@property (nonatomic) BOOL coalescedUndoRegistered;
@property (nonatomic,nullable) NSTimer *liveChangeTimer; // waits for the end of the drag
@property (nonatomic) BOOL liveChangeHadStep; // since the timer fired last

- (BOOL)restoreLayoutDictionary:(NSDictionary *)layout actionName:(NSString *)actionName;
- (void)layoutDidChange:(nullable NSString *)actionName registerUndo:(BOOL)registerUndo;
- (void)endLiveChange;

@end

@implementation DesignModeState

+ (DesignModeState *)sharedInstance {
    if (_sharedInstance == nil) {
        _sharedInstance = [[DesignModeState alloc] initWithDeps:DesignModeDeps.sharedInstance];
    }

    return _sharedInstance;
}

+ (void)freeSharedInstance {
    [_sharedInstance endLiveChange];
    _sharedInstance = nil;
}

- (void)cleanupWidget:(id<WidgetProtocol>)widget {
    for (id<WidgetProtocol> childWidget in widget.childWidgets) {
        [self cleanupWidget:childWidget];
    }
    if ([widget respondsToSelector:@selector(cleanup)]) {
        [widget cleanup];
    }
}

- (void)dealloc
{
    [self cleanupWidget:_rootWidget];
}

- (instancetype)initWithDeps:(id<DesignModeDepsProtocol>)deps {
    self = [super init];

    if (self == nil) {
        return nil;
    }

    _deps = deps;
    return self;
}

- (void)load {
    self.isLoading = YES;
    self.rootWidget = [self.deps.factory createWidgetWithType:@"Placeholder"];

    char *layout = malloc (100000);
    deadbeef->conf_get_str ("cocoaui.layout", "", layout, 100000);
    NSString *strLayout = @(layout);
    free (layout);

    NSData *data = [strLayout dataUsingEncoding:NSUTF8StringEncoding];

    NSError *err = nil;
    NSDictionary *json = [NSJSONSerialization JSONObjectWithData:data options:0 error:&err];

    id<WidgetProtocol> layoutWidget;
    if (json && [json isKindOfClass:NSDictionary.class]) {
        layoutWidget = [self.deps.serializer loadFromDictionary:json];
    }

    if (!layoutWidget) {
        layoutWidget = [self.deps.serializer loadFromDictionary:@{
            @"type":@"PlaylistWithTabs"
        }];
    }


    if (!layoutWidget) {
        // bummer...
    }

    [self.rootWidget appendChild:layoutWidget];

    // Always have a valid previous layout, so that the first change is undoable.
    self.previousLayout = json ?: [self currentLayoutDictionary];

    self.isLoading = NO;
}

- (void)layoutDidChange {
    [self layoutDidChangeWithActionName:nil];
}

- (void)beginCoalescingUndo {
    if (self.coalescingUndoDepth++ == 0) {
        self.coalescedUndoRegistered = NO;
    }
}

- (void)endCoalescingUndo {
    if (self.coalescingUndoDepth > 0) {
        self.coalescingUndoDepth--;
    }
}

- (void)registerUndoForLayout:(NSDictionary *)oldLayout actionName:(NSString *)actionName {
    NSUndoManager *undoManager = self.deps.undoManager;
    if (undoManager == nil || oldLayout == nil) {
        return;
    }

    // While coalescing, the first registered operation already holds the layout from before the first change.
    // Undo and redo are never coalesced.
    BOOL isUndoOrRedo = undoManager.isUndoing || undoManager.isRedoing;
    if (self.coalescingUndoDepth > 0 && !isUndoOrRedo) {
        if (self.coalescedUndoRegistered) {
            return;
        }
        self.coalescedUndoRegistered = YES;
    }

    NSString *name = [actionName copy] ?: _(@"Change Layout");
    [undoManager registerUndoWithTarget:self handler:^(DesignModeState *target) {
        // Registers the inverse operation (redo) via layoutDidChange.
        [target restoreLayoutDictionary:oldLayout actionName:name];
    }];
    [undoManager setActionName:name];
}

- (void)layoutDidChangeWithoutUndo {
    [self layoutDidChange:nil registerUndo:NO];
}

- (void)layoutDidChangeWithActionName:(NSString *)actionName {
    [self layoutDidChange:actionName registerUndo:YES];
}

- (void)layoutDidChange:(NSString *)actionName registerUndo:(BOOL)registerUndo {
    if (self.isLoading) {
        return;
    }
    [self endLiveChange];
    if ([self updateLayout:actionName registerUndo:registerUndo]) {
        deadbeef->conf_save ();
        deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
    }
}

- (void)layoutIsChangingLive {
    if (self.isLoading) {
        return;
    }
    // The first step registers the undo operation, which holds the layout from before the drag.
    BOOL isFirstStep = self.liveChangeTimer == nil;
    if (isFirstStep) {
        [self beginCoalescingUndo];
    }
    BOOL changed = [self updateLayout:nil registerUndo:YES];
    if (!isFirstStep) {
        self.liveChangeHadStep |= changed;
        return;
    }
    if (!changed) {
        [self endCoalescingUndo];
        return;
    }
    [self startLiveChangeTimer];
}

- (void)configIsChangingLive {
    [self.rootWidget message:DB_EV_CONFIGCHANGED ctx:0 p1:0 p2:0];
    if (self.liveChangeTimer != nil) {
        self.liveChangeHadStep = YES;
        return;
    }
    [self beginCoalescingUndo];
    [self startLiveChangeTimer];
}

/// Calls endLiveChange, when the drag is over
- (void)startLiveChangeTimer {
    // The color panel doesn't tell when a drag ends: it's over when the mouse button is up, and nothing has changed for
    // a moment (which also merges the repeats of a key).
    self.liveChangeHadStep = YES;
    __weak DesignModeState *weakSelf = self;
    self.liveChangeTimer = [NSTimer timerWithTimeInterval:0.1 repeats:YES block:^(NSTimer * _Nonnull timer) {
        DesignModeState *state = weakSelf;
        if (state == nil) {
            [timer invalidate];
            return;
        }
        if (state.liveChangeHadStep || (NSEvent.pressedMouseButtons & 1)) {
            state.liveChangeHadStep = NO;
            return;
        }
        [state endLiveChange];
    }];
    [NSRunLoop.mainRunLoop addTimer:self.liveChangeTimer forMode:NSRunLoopCommonModes];
}

- (void)endLiveChange {
    if (self.liveChangeTimer == nil) {
        return;
    }
    [self.liveChangeTimer invalidate];
    self.liveChangeTimer = nil;
    [self endCoalescingUndo];
    deadbeef->conf_save ();
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

/// Puts the current layout into the config, but doesn't save the config, and doesn't send DB_EV_CONFIGCHANGED, for which
/// the core saves it too. Returns NO if the layout is the same as before.
- (BOOL)updateLayout:(NSString *)actionName registerUndo:(BOOL)registerUndo {
    NSDictionary *dict = [self.deps.serializer saveWidgetToDictionary:self.rootWidget.childWidgets.firstObject];

    if ([dict isEqual:self.previousLayout]) {
        return NO;
    }

    NSDictionary *oldLayout = self.previousLayout;
    self.previousLayout = dict;
    if (registerUndo) {
        [self registerUndoForLayout:oldLayout actionName:actionName];
    }

    NSError *err;
    NSData *dt = [NSJSONSerialization dataWithJSONObject:dict options:0 error:&err];
    NSString *json = [[NSString alloc] initWithData:dt encoding:NSUTF8StringEncoding];

    deadbeef->conf_set_str ("cocoaui.layout", json.UTF8String);
    return YES;
}

- (NSDictionary *)currentLayoutDictionary {
    return [self.deps.serializer saveWidgetToDictionary:self.rootWidget.childWidgets.firstObject];
}

- (BOOL)applyLayoutDictionary:(NSDictionary *)layout {
    return [self restoreLayoutDictionary:layout actionName:_(@"Apply Layout")];
}

- (BOOL)restoreLayoutDictionary:(NSDictionary *)layout actionName:(NSString *)actionName {
    id<WidgetProtocol> newWidget = [self.deps.serializer loadFromDictionary:layout];
    if (newWidget == nil) {
        return NO;
    }

    id<WidgetProtocol> oldWidget = self.rootWidget.childWidgets.firstObject;
    if (oldWidget != nil) {
        [self.rootWidget removeChild:oldWidget];
        [self cleanupWidget:oldWidget];
    }
    [self.rootWidget appendChild:newWidget];

    [self layoutDidChangeWithActionName:actionName];
    return YES;
}

@end
