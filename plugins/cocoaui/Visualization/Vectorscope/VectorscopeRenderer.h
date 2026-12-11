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

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <simd/simd.h>
#include "vectorscope.h"

NS_ASSUME_NONNULL_BEGIN

/// Space between the plot and the edge of the view, points
#define VectorscopePlotMargin 8

/// Half of the side of the square plot area, which is centered in a view of the given size. Same units as the size.
static inline CGFloat
VectorscopePlotHalfSize (CGSize viewSize, CGFloat margin) {
    CGFloat side = MIN (viewSize.width, viewSize.height) - margin * 2;
    return side > 0 ? side / 2 : 0;
}

typedef struct {
    vector_float4 traceColor;
    vector_float4 backgroundColor;
    vector_float4 gridColor;

    /// Width of the trace, backing pixels
    float lineWidth;

    /// Opacity of the trace, 0..1
    float intensity;

    /// How much of the previous frame is replaced with the background in this frame: 1 means no persistence.
    float fade;

    /// Width of the graticule lines, backing pixels
    float gridLineWidth;

    BOOL showGraticule;

    /// Scale of the backing pixels to points, to get the margin right
    CGFloat backingScaleFactor;
} VectorscopeRenderParams;

/// Draws the vectorscope trace into a persistence texture, and presents it along with the graticule.
///
/// Pass 1 fades the persistence texture towards the background, pass 2 draws the trace as a strip of
/// anti-aliased quads, pass 3 copies the result into the drawable and adds the graticule.
@interface VectorscopeRenderer : NSObject

+ (instancetype)new NS_UNAVAILABLE;
- (instancetype)init NS_UNAVAILABLE;

/// @return nil if the shaders couldn't be loaded
- (nullable instancetype)initWithMetalDevice:(id<MTLDevice>)device drawablePixelFormat:(MTLPixelFormat)drawablePixelFormat NS_DESIGNATED_INITIALIZER;

/// Size of the drawable in backing pixels. The persistence texture is recreated and cleared if the size changes.
- (void)drawableResize:(CGSize)drawableSize;

- (void)renderToMetalLayer:(CAMetalLayer *)metalLayer
                    points:(const ddb_vectorscope_point_t *)points
                pointCount:(int)pointCount
                    params:(VectorscopeRenderParams)params;

@end

NS_ASSUME_NONNULL_END
