/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2016 Oleksiy Yakovenko and other contributors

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
#include <deadbeef/deadbeef.h>

@protocol CoverManagerListener
- (void)coverManagerDidReset;
@end

@interface CoverManager : NSObject

@property (class,nonatomic,readonly,nonnull) CoverManager *shared;

+ (void)freeSharedInstance;

@property (atomic) BOOL isTerminating;

- (void)addListener:(nonnull id<CoverManagerListener>)observer;
- (void)removeListener:(nonnull id<CoverManagerListener>) observer;

// Tracks with the same hash share the cover.
- (nonnull NSString *)hashForTrack:(nonnull DB_playItem_t *)track;

- (nullable NSImage *)coverForTrack:(nonnull DB_playItem_t *)track sourceId:(int64_t)sourceId completionBlock:(nonnull void (^) (NSImage * _Nullable img))completionBlock;
- (nullable NSImage *)coverForTrack:(nonnull DB_playItem_t *)track completionBlock:(nonnull void (^) (NSImage * _Nullable img))completionBlock;
/// @c size is in pixels, not in points. Returns the image itself if it doesn't have more pixels than that.
- (nullable NSImage *)createScaledImage:(NSImage * _Nonnull)image newSize:(CGSize)size;
- (CGSize)desiredSizeForImageSize:(CGSize)imageSize availableSize:(CGSize)availableSize;

@end
