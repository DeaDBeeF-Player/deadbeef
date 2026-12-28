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

// Scales album covers into bitmaps with a known number of pixels and 4 bytes per pixel. All functions can be called on
// any thread.
//
// -[NSImage lockFocus] is not used on purpose: it makes a bitmap for the screen, which on a Retina Mac has twice the
// width and height, and 8 bytes per pixel.

#ifndef CoverImage_h
#define CoverImage_h

#import <Cocoa/Cocoa.h>

NS_ASSUME_NONNULL_BEGIN

/// The number of pixels of the image. Its @c size is in points, which depend on the DPI in the file.
CGSize
CoverImagePixelSize (NSImage *image);

/// The memory which the pixels take when the image is drawn. An image from a file is not decoded before that.
NSUInteger
CoverImageByteSize (NSImage *image);

/// Scales the image down to @c newSize pixels, which also becomes its @c size.
/// Returns the image itself if it doesn't have more pixels than that.
NSImage *
CoverImageScaledToPixels (NSImage *image, CGSize newSize);

/// Limits the @c size of the image to @c maxSize points, and its pixels to what a screen with @c screenScale pixels per
/// point can show at that size. Returns the image itself if neither its size nor its pixels are larger than @c maxSize.
NSImage *
CoverImageLimitedToSize (NSImage *image, CGFloat maxSize, CGFloat screenScale);

// The platform's part, Platform/*/CoverImagePlatform.m

/// The colour space of a bitmap for this picture: that of the picture if possible, otherwise sRGB. Release it.
CGColorSpaceRef _Nullable
CoverImageCopyBitmapColorSpace (CGImageRef picture);

/// The memory which the decoded picture takes
size_t
CoverImagePictureByteSize (CGImageRef picture);

NS_ASSUME_NONNULL_END

#endif /* CoverImage_h */
