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

#import <AppKit/AppKit.h>
#include "visrender.h"

NS_ASSUME_NONNULL_BEGIN

/// The pixel value of a color, for the software renderers. The alpha is ignored.
uint32_t
VisPixelFromColor (NSColor *color);

@class SoftwareView;

@protocol SoftwareViewDelegate
/// Size of the pixel buffer relative to the size of the view in points
- (CGFloat)pixelsPerPointForSoftwareView:(SoftwareView *)view;

/// Draw into the pixel buffer. Its contents are kept between the calls, unless the size has changed, in which case
/// @c isNew is YES. Return NO to leave the view empty.
- (BOOL)softwareView:(SoftwareView *)view renderIntoSurface:(const ddb_vis_surface_t *)surface isNew:(BOOL)isNew;
@end

/// A view which shows a pixel buffer drawn by the CPU, the counterpart of MetalView
@interface SoftwareView : NSView

@property (nonatomic,weak) id<SoftwareViewDelegate> delegate;

@end

NS_ASSUME_NONNULL_END
