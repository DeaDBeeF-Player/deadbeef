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

#import "CoverImage.h"

CGSize
CoverImagePixelSize (NSImage *image) {
    @autoreleasepool {
        CGImageRef picture = [image CGImageForProposedRect:NULL context:nil hints:nil];
        return CGSizeMake (CGImageGetWidth (picture), CGImageGetHeight (picture));
    }
}

NSUInteger
CoverImageByteSize (NSImage *image) {
    @autoreleasepool {
        CGImageRef picture = [image CGImageForProposedRect:NULL context:nil hints:nil];
        return picture != NULL ? CoverImagePictureByteSize (picture) : 0;
    }
}

static CGContextRef
CoverImageCreateBitmapContext (CGImageRef picture, size_t width, size_t height) {
    CGBitmapInfo format = kCGBitmapByteOrder32Little | (CGBitmapInfo)kCGImageAlphaPremultipliedFirst;

    CGColorSpaceRef colorSpace = CoverImageCopyBitmapColorSpace (picture);
    CGContextRef context = CGBitmapContextCreate (NULL, width, height, 8, 0, colorSpace, format);
    CGColorSpaceRelease (colorSpace);

    if (context == NULL) {
        // Not every colour space of a picture can be used in a bitmap with 8 bits per channel
        colorSpace = CGColorSpaceCreateWithName (kCGColorSpaceSRGB);
        context = CGBitmapContextCreate (NULL, width, height, 8, 0, colorSpace, format);
        CGColorSpaceRelease (colorSpace);
    }
    return context;
}

/// A copy with exactly these pixels, or nil
static NSImage *
renderImage (NSImage *image, CGSize pixels, CGSize size) {
    size_t width = (size_t)MAX (1, round (pixels.width));
    size_t height = (size_t)MAX (1, round (pixels.height));

    // The pool frees the decoded original as soon as possible
    @autoreleasepool {
        CGImageRef picture = [image CGImageForProposedRect:NULL context:nil hints:nil];
        if (picture == NULL) {
            return nil;
        }
        CGContextRef context = CoverImageCreateBitmapContext (picture, width, height);
        if (context == NULL) {
            return nil;
        }
        CGContextSetInterpolationQuality (context, kCGInterpolationHigh);
        CGContextDrawImage (context, CGRectMake (0, 0, width, height), picture);
        CGImageRef scaledPicture = CGBitmapContextCreateImage (context);
        CGContextRelease (context);
        if (scaledPicture == NULL) {
            return nil;
        }
        NSImage *scaledImage = [[NSImage alloc] initWithCGImage:scaledPicture size:size];
        CGImageRelease (scaledPicture);
        return scaledImage;
    }
}

NSImage *
CoverImageScaledToPixels (NSImage *image, CGSize newSize) {
    CGSize pixels = CoverImagePixelSize (image);
    if (pixels.width <= round (newSize.width) && pixels.height <= round (newSize.height)) {
        return image;
    }
    CGSize newPixels = CGSizeMake (MIN (pixels.width, newSize.width), MIN (pixels.height, newSize.height));
    return renderImage (image, newPixels, newSize) ?: image;
}

NSImage *
CoverImageLimitedToSize (NSImage *image, CGFloat maxSize, CGFloat screenScale) {
    CGSize size = image.size;
    CGSize pixels = CoverImagePixelSize (image);
    CGFloat longerSide = MAX (size.width, size.height);
    CGFloat longerPixels = MAX (pixels.width, pixels.height);
    if (longerSide <= maxSize && longerPixels <= maxSize) {
        return image;
    }

    CGFloat sizeRatio = longerSide > maxSize ? maxSize / longerSide : 1;
    CGFloat pixelRatio = longerPixels > maxSize * screenScale ? maxSize * screenScale / longerPixels : 1;
    return renderImage (image, CGSizeMake (pixels.width * pixelRatio, pixels.height * pixelRatio),
                        CGSizeMake (size.width * sizeRatio, size.height * sizeRatio)) ?: image;
}
