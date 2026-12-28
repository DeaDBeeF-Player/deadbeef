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
#import <ImageIO/ImageIO.h>
#import <XCTest/XCTest.h>
#import "CoverManager.h"
#include <deadbeef/common.h>
#include "conf.h"
#include "playlist.h"
#include "../plugins/artwork/artwork.h"

extern DB_functions_t *deadbeef;

#pragma mark - Fake artwork plugin: the path of a track is that of its cover

static DB_functions_t _api;
static ddb_artwork_plugin_t _artwork;
static int _requestCount;

static void
_cover_get (ddb_cover_query_t *query, ddb_cover_callback_t callback) {
    _requestCount++;
    ddb_cover_info_t *cover = calloc (1, sizeof (ddb_cover_info_t));
    cover->_size = sizeof (ddb_cover_info_t);
    cover->cover_found = 1;
    cover->image_filename = strdup (deadbeef->pl_find_meta (query->track, ":URI"));
    dispatch_async (dispatch_get_global_queue (QOS_CLASS_DEFAULT, 0), ^{
        callback (0, query, cover);
    });
}

static void
_cover_info_release (ddb_cover_info_t *cover) {
    free (cover->image_filename);
    free (cover);
}

static void
_ignore_listener (ddb_artwork_listener_t listener, void *user_data) {
}

static void
_no_default_image (char *path, size_t size) {
    *path = 0;
}

static DB_plugin_t *
_plug_get_for_id (const char *id) {
    return strcmp (id, "artwork2") ? NULL : (DB_plugin_t *)&_artwork;
}

#pragma mark - Pictures

/// The left half has the colour, the right one half of its opacity
static CGImageRef
_create_picture (CFStringRef colorSpaceName, CGImageAlphaInfo alpha, size_t width, size_t height, const CGFloat *color) CF_RETURNS_RETAINED {
    CGColorSpaceRef colorSpace = CGColorSpaceCreateWithName (colorSpaceName);
    CGContextRef context = CGBitmapContextCreate (NULL, width, height, 8, 0, colorSpace, (CGBitmapInfo)alpha);
    CGColorRef fill = CGColorCreate (colorSpace, color);
    CGContextSetFillColorWithColor (context, fill);
    CGContextFillRect (context, CGRectMake (0, 0, width / 2, height));
    CGContextSetAlpha (context, 0.5);
    CGContextFillRect (context, CGRectMake (width / 2, 0, width - width / 2, height));
    CGImageRef picture = CGBitmapContextCreateImage (context);
    CGColorRelease (fill);
    CGContextRelease (context);
    CGColorSpaceRelease (colorSpace);
    return picture;
}

static NSData *
_encode (CGImageRef picture, CFStringRef type, int dpi) {
    NSMutableData *data = [NSMutableData new];
    CGImageDestinationRef destination = CGImageDestinationCreateWithData ((__bridge CFMutableDataRef)data, type, 1, NULL);
    NSDictionary *properties = @{
        (__bridge id)kCGImagePropertyDPIWidth: @(dpi),
        (__bridge id)kCGImagePropertyDPIHeight: @(dpi),
    };
    CGImageDestinationAddImage (destination, picture, (__bridge CFDictionaryRef)properties);
    CGImageDestinationFinalize (destination);
    CFRelease (destination);
    return data;
}

static NSData *
_square_png (size_t side, int dpi) {
    CGImageRef picture = _create_picture (kCGColorSpaceSRGB, kCGImageAlphaPremultipliedLast, side, side, (CGFloat[]){ 0.8, 0.2, 0.1, 1 });
    NSData *data = _encode (picture, CFSTR ("public.png"), dpi);
    CGImageRelease (picture);
    return data;
}

static CGImageRef
_picture_of (NSImage *image) {
    return [image CGImageForProposedRect:NULL context:nil hints:nil];
}

/// What the image looks like: 4 pixels in a colour space which holds all colours of the tests
static NSData *
_draw (NSImage *image) {
    NSMutableData *pixels = [NSMutableData dataWithLength:4 * 4 * 4];
    CGColorSpaceRef colorSpace = CGColorSpaceCreateWithName (kCGColorSpaceDisplayP3);
    CGContextRef context = CGBitmapContextCreate (pixels.mutableBytes, 4, 4, 8, 16, colorSpace, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    CGContextSetInterpolationQuality (context, kCGInterpolationNone);
    CGContextDrawImage (context, CGRectMake (0, 0, 4, 4), _picture_of (image));
    CGContextRelease (context);
    CGColorSpaceRelease (colorSpace);
    return pixels;
}

#pragma mark -

@interface CoverManagerTests : XCTestCase

@property (nonatomic) DB_functions_t *originalApi;
@property (nonatomic) NSString *folder;
@property (nonatomic) NSMutableArray<NSValue *> *tracks;

@end

@implementation CoverManagerTests

- (void)setUp {
    conf_init ();
    conf_enable_saving (0);

    _requestCount = 0;
    _artwork = (ddb_artwork_plugin_t) {
        .cover_get = _cover_get,
        .cover_info_release = _cover_info_release,
        .add_listener = _ignore_listener,
        .remove_listener = _ignore_listener,
        .default_image_path = _no_default_image,
    };
    self.originalApi = deadbeef;
    _api = *deadbeef;
    _api.plug_get_for_id = _plug_get_for_id;
    deadbeef = &_api;
    [CoverManager freeSharedInstance];

    self.tracks = [NSMutableArray new];
    self.folder = [NSTemporaryDirectory () stringByAppendingPathComponent:NSUUID.UUID.UUIDString];
    [NSFileManager.defaultManager createDirectoryAtPath:self.folder withIntermediateDirectories:YES attributes:nil error:nil];
}

- (void)tearDown {
    [CoverManager freeSharedInstance];
    deadbeef = self.originalApi;
    for (NSValue *track in self.tracks) {
        pl_item_unref ((playItem_t *)track.pointerValue);
    }
    [NSFileManager.defaultManager removeItemAtPath:self.folder error:nil];
    conf_free ();
}

- (ddb_playItem_t *)trackWithCover:(NSData *)data {
    NSString *path = [self.folder stringByAppendingPathComponent:[NSString stringWithFormat:@"%d", (int)self.tracks.count]];
    [data writeToFile:path atomically:NO];
    ddb_playItem_t *track = (ddb_playItem_t *)pl_item_alloc_init (path.fileSystemRepresentation, "stdmpg");
    [self.tracks addObject:[NSValue valueWithPointer:track]];
    return track;
}

/// Loads the cover as a view does
- (NSImage *)loadCoverForTrack:(ddb_playItem_t *)track {
    XCTestExpectation *loaded = [[XCTestExpectation alloc] initWithDescription:@"loaded"];
    __block NSImage *result;
    NSImage *cached = [CoverManager.shared coverForTrack:track completionBlock:^(NSImage *image) {
        result = image;
        [loaded fulfill];
    }];
    if (cached != nil) {
        return cached;
    }
    [self waitForExpectations:@[loaded] timeout:10];
    return result;
}

- (NSImage *)loadCover:(NSData *)data {
    return [self loadCoverForTrack:[self trackWithCover:data]];
}

- (CGFloat)screenScale {
    CGFloat scale = 1;
    for (NSScreen *screen in NSScreen.screens) {
        scale = MAX (scale, screen.backingScaleFactor);
    }
    return scale;
}

- (void)assertImage:(NSImage *)image hasPixels:(CGSize)pixels size:(CGSize)size {
    CGImageRef picture = _picture_of (image);
    XCTAssertEqual (CGImageGetWidth (picture), (size_t)pixels.width);
    XCTAssertEqual (CGImageGetHeight (picture), (size_t)pixels.height);
    XCTAssertEqual (CGImageGetBitsPerPixel (picture), 32);
    XCTAssertEqualWithAccuracy (image.size.width, size.width, 0.01);
    XCTAssertEqualWithAccuracy (image.size.height, size.height, 0.01);
}

#pragma mark - Copies of the views

- (void)test_createScaledImage_smallerSize_hasExactlyThatManyPixels {
    CGImageRef picture = _create_picture (kCGColorSpaceSRGB, kCGImageAlphaPremultipliedLast, 300, 200, (CGFloat[]){ 0.8, 0.2, 0.1, 1 });
    NSImage *image = [[NSImage alloc] initWithCGImage:picture size:NSMakeSize (300, 200)];
    CGImageRelease (picture);

    NSImage *scaled = [CoverManager.shared createScaledImage:image newSize:CGSizeMake (100, 200.0 / 3)];
    [self assertImage:scaled hasPixels:CGSizeMake (100, 67) size:CGSizeMake (100, 200.0 / 3)];

    scaled = [CoverManager.shared createScaledImage:image newSize:CGSizeMake (0.4, 0.3)];
    [self assertImage:scaled hasPixels:CGSizeMake (1, 1) size:CGSizeMake (0.4, 0.3)];
}

- (void)test_createScaledImage_largerSize_returnsTheImage {
    NSImage *image = [[NSImage alloc] initWithData:_square_png (100, 72)];
    XCTAssertEqual ([CoverManager.shared createScaledImage:image newSize:CGSizeMake (100, 100)], image);
    XCTAssertEqual ([CoverManager.shared createScaledImage:image newSize:CGSizeMake (400, 400)], image);
}

- (void)test_createScaledImage_highDpi_isScaledByPixels {
    NSImage *image = [[NSImage alloc] initWithData:_square_png (300, 300)];
    XCTAssertEqualWithAccuracy (image.size.width, 72, 0.1);
    NSImage *scaled = [CoverManager.shared createScaledImage:image newSize:CGSizeMake (100, 100)];
    [self assertImage:scaled hasPixels:CGSizeMake (100, 100) size:CGSizeMake (100, 100)];
}

- (void)test_createScaledImage_colorsAndTransparency_stay {
    struct {
        const char *name;
        CFStringRef colorSpace;
        CGImageAlphaInfo alpha;
        CFStringRef type;
        CGFloat color[5];
    } pictures[] = {
        { "sRGB", kCGColorSpaceSRGB, kCGImageAlphaNoneSkipLast, CFSTR ("public.jpeg"), { 0.8, 0.2, 0.1, 1 } },
        { "Display P3", kCGColorSpaceDisplayP3, kCGImageAlphaNoneSkipLast, CFSTR ("public.png"), { 1, 0, 0, 1 } },
        { "transparent", kCGColorSpaceSRGB, kCGImageAlphaPremultipliedLast, CFSTR ("public.png"), { 0.8, 0.2, 0.1, 0.6 } },
        { "grey", kCGColorSpaceGenericGrayGamma2_2, kCGImageAlphaNone, CFSTR ("public.png"), { 0.4, 1 } },
        { "CMYK", kCGColorSpaceGenericCMYK, kCGImageAlphaNone, CFSTR ("public.jpeg"), { 0.1, 0.9, 0.8, 0.1, 1 } },
        { "indexed", kCGColorSpaceSRGB, kCGImageAlphaNoneSkipLast, CFSTR ("com.compuserve.gif"), { 0.8, 0.2, 0.1, 1 } },
    };
    for (size_t i = 0; i < sizeof (pictures) / sizeof (pictures[0]); i++) {
        CGImageRef picture = _create_picture (pictures[i].colorSpace, pictures[i].alpha, 80, 80, pictures[i].color);
        NSImage *image = [[NSImage alloc] initWithData:_encode (picture, pictures[i].type, 72)];
        CGImageRelease (picture);
        XCTAssertNotNil (image, @"%s", pictures[i].name);

        NSImage *scaled = [CoverManager.shared createScaledImage:image newSize:CGSizeMake (40, 40)];
        XCTAssertEqual (CGImageGetWidth (_picture_of (scaled)), 40, @"%s", pictures[i].name);
        NSData *expected = _draw (image);
        NSData *actual = _draw (scaled);
        for (NSUInteger k = 0; k < expected.length; k++) {
            int difference = ((const uint8_t *)expected.bytes)[k] - ((const uint8_t *)actual.bytes)[k];
            XCTAssertLessThanOrEqual (abs (difference), 4, @"%s, byte %d", pictures[i].name, (int)k);
        }
    }
}

#pragma mark - The shared cover

- (void)test_cover_largerThanTheSetting_hasThePixelsOfTheScreen {
    conf_set_int ("artwork.image_size", 64);
    CGFloat pixels = 64 * self.screenScale;
    [self assertImage:[self loadCover:_square_png (500, 72)] hasPixels:CGSizeMake (pixels, pixels) size:CGSizeMake (64, 64)];
}

- (void)test_cover_neverHasMorePixelsThanTheOriginal {
    conf_set_int ("artwork.image_size", 64);
    CGFloat pixels = MIN (65, 64 * self.screenScale);
    [self assertImage:[self loadCover:_square_png (65, 72)] hasPixels:CGSizeMake (pixels, pixels) size:CGSizeMake (64, 64)];
    [self assertImage:[self loadCover:_square_png (50, 72)] hasPixels:CGSizeMake (50, 50) size:CGSizeMake (50, 50)];
}

- (void)test_cover_highDpi_isScaledByPixels {
    conf_set_int ("artwork.image_size", 64);
    CGFloat pixels = 64 * self.screenScale;
    // 200 pixels, but only 48 points
    [self assertImage:[self loadCover:_square_png (200, 300)] hasPixels:CGSizeMake (pixels, pixels) size:CGSizeMake (48, 48)];
}

#pragma mark - The cache

- (void)test_cache_manyLargeCovers_takeLessThan64MB {
    conf_set_int ("artwork.image_size", 1000);
    // 4 MB each, once they are drawn
    NSData *data = _square_png (1000, 72);
    for (int i = 0; i < 20; i++) {
        XCTAssertNotNil ([self loadCover:data]);
    }
    XCTAssertEqual (_requestCount, 20);

    NSCache *cache = [CoverManager.shared valueForKey:@"cachedCovers"];
    int count = 0;
    for (NSValue *track in self.tracks) {
        if ([cache objectForKey:[CoverManager.shared hashForTrack:track.pointerValue]] != nil) {
            count++;
        }
    }
    XCTAssertGreaterThan (count, 0);
    XCTAssertLessThanOrEqual (count, 16);
}

- (void)test_cache_smallCovers_areKept {
    NSData *data = _square_png (100, 72);
    for (int i = 0; i < 20; i++) {
        [self loadCover:data];
    }
    for (NSValue *track in self.tracks) {
        [self loadCoverForTrack:track.pointerValue];
    }
    XCTAssertEqual (_requestCount, 20);
}

- (void)test_cache_coverLargerThanTheLimit_isDeliveredWithOneRequest {
    conf_set_int ("artwork.image_size", 5000);
    NSImage *image = [self loadCover:_square_png (4200, 72)];
    XCTAssertEqual (CGImageGetWidth (_picture_of (image)), 4200);
    XCTAssertEqual (_requestCount, 1);
}

@end
