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

#import <Cocoa/Cocoa.h>
#import "VectorscopeSettings.h"

NS_ASSUME_NONNULL_BEGIN

/// Space between the plot and the edge of the view, points
#define VectorscopePlotMargin 8

/// Half of the side of the square plot area, which is centered in a view of the given size. Same units as the size.
static inline CGFloat
VectorscopePlotHalfSize (CGSize viewSize, CGFloat margin) {
    CGFloat side = MIN (viewSize.width, viewSize.height) - margin * 2;
    return side > 0 ? side / 2 : 0;
}

/// The container of the vectorscope: draws the background, the channel labels around the plot,
/// and the correlation meter below the first subview (the vectorscope itself).
@interface VectorscopeOverlayView : NSView

/// Height of the area below the vectorscope, which has the correlation meter
@property (nonatomic, class, readonly) CGFloat meterHeight;

- (void)updateSettings:(VectorscopeSettings *)settings;

/// Phase correlation to show in the meter, -1 to 1
- (void)updateCorrelation:(float)correlation;

@end

NS_ASSUME_NONNULL_END
