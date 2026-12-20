//
//  VisualizationViewController.m
//  deadbeef
//
//  Created by Oleksiy Yakovenko on 18/10/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import "VisualizationViewController.h"
#include <deadbeef/deadbeef.h>
#import "Weakify.h"

extern DB_functions_t *deadbeef;

static NSString * const kWindowIsVisibleKey = @"view.window.isVisible";
static void *kIsVisibleContext = &kIsVisibleContext;

/// Number of timer ticks to keep updating the visualization after playback stops or pauses (3 seconds at 30 fps),
/// to let it fall off smoothly.
static const int kCoolDownTicks = 90;

static BOOL
_is_metal_enabled (void) {
#ifdef DISABLE_METAL
    return NO;
#else
    return deadbeef->conf_get_int ("cocoaui.use_metal", 1) != 0;
#endif
}

@interface VisualizationViewController () {
    int _coolDown;
    BOOL _usesMetal;
    BOOL _usesMetalIsKnown;
}

@property (nonatomic) NSTimer *tickTimer;

@end

@implementation VisualizationViewController

- (void)dealloc {
    [NSNotificationCenter.defaultCenter removeObserver:self];
    [self removeObserver:self forKeyPath:kWindowIsVisibleKey];
    [self.tickTimer invalidate];
}

- (void)loadView {
}

- (BOOL)usesMetal {
    if (!_usesMetalIsKnown) {
        _usesMetal = _is_metal_enabled ();
        _usesMetalIsKnown = YES;
    }
    return _usesMetal;
}

- (void)updateRenderingPath {
    BOOL usesMetal = _is_metal_enabled ();
    if (usesMetal == self.usesMetal) {
        return;
    }
    _usesMetal = usesMetal;
    if (self.isViewLoaded) {
        [self renderingPathDidChange];
        [self draw];
    }
}

- (void)renderingPathDidChange {
}

- (void)viewDidLoad {
    [super viewDidLoad];
    [self addObserver:self forKeyPath:kWindowIsVisibleKey options:NSKeyValueObservingOptionInitial context:kIsVisibleContext];

    // Window close, minimize, app hide, moving to another space and full occlusion all change the occlusion state.
    // KVO on isVisible is not reliable for these.
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(windowDidChangeOcclusionState:) name:NSWindowDidChangeOcclusionStateNotification object:nil];
}

- (void)windowDidChangeOcclusionState:(NSNotification *)notification {
    if (notification.object == self.view.window) {
        [self visibilityDidChange];
    }
}

- (BOOL)isVisualizationVisible {
    NSWindow *window = self.view.window;
    return window != nil
        && window.isVisible
        && (window.occlusionState & NSWindowOcclusionStateVisible) != 0
        && !self.view.isHiddenOrHasHiddenAncestor;
}

- (BOOL)isVisDataNeeded {
    if (!self.isVisualizationVisible) {
        return NO;
    }
    // Keep listening during the cool down after playback stops (while the timer is running):
    // the final data (silence) is delivered after the stop.
    return self.tickTimer != nil || deadbeef->get_output()->state() == DDB_PLAYBACK_STATE_PLAYING;
}

- (void)updateVisListening {
}

- (void)visibilityDidChange {
    // Must happen before the early returns: the draw timer may not be running,
    // e.g. when the view was hidden while playback was stopped.
    [self updateVisListening];

    if (!self.isVisualizationVisible) {
        return;
    }

    if (deadbeef->get_output()->state() != DDB_PLAYBACK_STATE_PLAYING) {
        // The tick timer is not running: draw one frame, so that the view shows the idle state.
        if (self.tickTimer == nil) {
            [self draw];
        }
        return;
    }

    weakify(self);
    if (self.tickTimer != nil) {
        return;
    }

    _coolDown = kCoolDownTicks;

    self.tickTimer = [NSTimer timerWithTimeInterval:1/30.0 repeats:YES block:^(NSTimer * _Nonnull timer) {
        strongify(self);
        if (!self.isVisualizationVisible) {
            [self.tickTimer invalidate];
            self.tickTimer = nil;
            [self updateVisListening];
            return;
        }

        if (deadbeef->get_output()->state() == DDB_PLAYBACK_STATE_PLAYING) {
            self->_coolDown = kCoolDownTicks;
        }
        else if (self->_coolDown > 0) {
            self->_coolDown -= 1;
        }

        if (self->_coolDown <= 0) {
            [self.tickTimer invalidate];
            self.tickTimer = nil;
            [self updateVisListening];
            return;
        }

        [self draw];
    }];

    [NSRunLoop.mainRunLoop addTimer:self.tickTimer forMode:NSRunLoopCommonModes];
}

- (void)observeValueForKeyPath:(NSString *)keyPath ofObject:(id)object change:(NSDictionary *)change context:(void *)context {
    if (context == kIsVisibleContext) {
        [self visibilityDidChange];
    }
    else {
        [super observeValueForKeyPath:keyPath ofObject:object change:change context:context];
    }
}

- (void)viewDidAppear {
    [super viewDidAppear];
    [self visibilityDidChange];
}

- (void)viewDidDisappear {
    [super viewDidDisappear];
    // e.g. switching to another tab removes the view from the window
    [self visibilityDidChange];
}

- (void)message:(uint32_t)_id ctx:(uintptr_t)ctx p1:(uint32_t)p1 p2:(uint32_t)p2 {
    if (_id == DB_EV_PLAYBACK_STATE_DID_CHANGE) {
        [self performSelectorOnMainThread:@selector(visibilityDidChange) withObject:nil waitUntilDone:NO];
    }
    else if (_id == DB_EV_CONFIGCHANGED) {
        [self performSelectorOnMainThread:@selector(updateRenderingPath) withObject:nil waitUntilDone:NO];
    }
}

- (void)draw {
}

@end
