//
//  VisualizationViewController.h
//  deadbeef
//
//  Created by Oleksiy Yakovenko on 18/10/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import <Cocoa/Cocoa.h>

NS_ASSUME_NONNULL_BEGIN

@interface VisualizationViewController : NSViewController

/// YES when the view is in a visible window, not fully occluded, and not hidden (e.g. in an inactive tab).
/// Must be called on the main thread.
@property (nonatomic, readonly) BOOL isVisualizationVisible;

/// YES when the visualization should listen to the vis data: when it's visible, and playing,
/// or during the few seconds of cool down after playback stops, so the visualization can fall off.
/// Becomes NO immediately when the visualization is not visible.
/// Must be called on the main thread.
@property (nonatomic, readonly) BOOL isVisDataNeeded;

/// Override to return NO when nothing is left in the picture which fades after the playback was stopped: then it's not
/// redrawn anymore. By default it's always YES, and the redrawing ends after 3 seconds.
/// Called on the main thread.
@property (nonatomic, readonly) BOOL isFading;

/// Whether to render with Metal: the "cocoaui.use_metal" setting. Always NO in DISABLE_METAL builds.
@property (nonatomic, readonly) BOOL usesMetal;

// Override to replace the Metal views with the software ones, or back, according to usesMetal.
// Called on the main thread when usesMetal has changed.
- (void)renderingPathDidChange;

// Override to draw the content
- (void)draw;

// Override to start / stop listening to the visualization data, according to isVisDataNeeded.
// Called on the main thread whenever the visibility or the playback state may have changed.
- (void)updateVisListening;
- (void)message:(uint32_t)_id ctx:(uintptr_t)ctx p1:(uint32_t)p1 p2:(uint32_t)p2 NS_REQUIRES_SUPER;

@end

NS_ASSUME_NONNULL_END
