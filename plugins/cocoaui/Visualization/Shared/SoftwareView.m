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

#import "SoftwareView.h"

static const int kMaxSurfaceSize = 16384;

uint32_t
VisPixelFromColor (NSColor *color) {
    CGFloat components[4] = { 0 };
    [[color colorUsingColorSpace:NSColorSpace.sRGBColorSpace] getComponents:components];
    return ddb_vis_rgb ((float)components[0], (float)components[1], (float)components[2]);
}

@implementation SoftwareView {
    uint32_t *_pixels;
    int _pixelsWide;
    int _pixelsHigh;
}

- (void)dealloc {
    free (_pixels);
}

- (void)setFrame:(NSRect)frame {
    [super setFrame:frame];
    self.needsDisplay = YES;
}

- (void)viewDidChangeBackingProperties {
    self.needsDisplay = YES;
}

- (void)drawRect:(NSRect)dirtyRect {
    id<SoftwareViewDelegate> delegate = self.delegate;
    if (delegate == nil) {
        return;
    }

    CGFloat scale = [delegate pixelsPerPointForSoftwareView:self];
    NSSize size = self.bounds.size;
    int width = (int)(size.width * scale);
    int height = (int)(size.height * scale);
    if (width <= 0 || height <= 0 || width > kMaxSurfaceSize || height > kMaxSurfaceSize) {
        return;
    }

    BOOL isNew = NO;
    if (width != _pixelsWide || height != _pixelsHigh) {
        free (_pixels);
        _pixels = calloc ((size_t)width * height, sizeof (uint32_t));
        _pixelsWide = _pixels != NULL ? width : 0;
        _pixelsHigh = _pixels != NULL ? height : 0;
        isNew = YES;
    }
    if (_pixels == NULL) {
        return;
    }

    ddb_vis_surface_t surface = {
        .pixels = _pixels,
        .width = width,
        .height = height,
        .stride = width * (int)sizeof (uint32_t),
    };
    if (![delegate softwareView:self renderIntoSurface:&surface isNew:isNew]) {
        return;
    }

    CGColorSpaceRef colorSpace = CGColorSpaceCreateWithName (kCGColorSpaceSRGB);
    CGContextRef bitmap = CGBitmapContextCreate (
        _pixels,
        width,
        height,
        8,
        surface.stride,
        colorSpace,
        (uint32_t)kCGImageAlphaNoneSkipFirst | (uint32_t)kCGBitmapByteOrder32Little);
    CGColorSpaceRelease (colorSpace);
    if (bitmap == NULL) {
        return;
    }
    CGImageRef image = CGBitmapContextCreateImage (bitmap);
    CGContextRelease (bitmap);

    CGContextRef context = NSGraphicsContext.currentContext.CGContext;
    CGContextSaveGState (context);
    // the low resolution scope modes are meant to look blocky
    CGContextSetInterpolationQuality (context, kCGInterpolationNone);
    CGContextDrawImage (context, NSRectToCGRect (self.bounds), image);
    CGContextRestoreGState (context);
    CGImageRelease (image);
}

@end
