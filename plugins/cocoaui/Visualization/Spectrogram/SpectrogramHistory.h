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

#ifndef DISABLE_METAL

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "spectrogram.h"

NS_ASSUME_NONNULL_BEGIN

/// The scrolling history of the spectrogram: a ring buffer of columns, stored in a GPU texture,
/// and mirrored in memory to keep the newest columns when the view gets resized.
/// All methods must be called on the main thread.
@interface SpectrogramHistory : NSObject

+ (instancetype)new NS_UNAVAILABLE;
- (instancetype)init NS_UNAVAILABLE;
- (instancetype)initWithMetalDevice:(id<MTLDevice>)device NS_DESIGNATED_INITIALIZER;

/// Width (columns) x height (rows) texture, or nil when the size is empty. Index 0 of the row axis is the lowest frequency.
@property (nonatomic, readonly, nullable) id<MTLTexture> texture;

/// 1D texture with the RGBA gradient of the palette
@property (nonatomic, readonly) id<MTLTexture> paletteTexture;

@property (nonatomic, readonly) NSUInteger width;
@property (nonatomic, readonly) NSUInteger height;

/// Index of the column, which gets overwritten by the next appended column. It is the oldest column of the ring.
@property (nonatomic, readonly) NSUInteger writeColumn;

@property (nonatomic) ddb_spectrogram_palette_t palette;

/// Change the size. When only the width changes, the newest columns are kept, and the rest is cleared.
/// When the height changes, the history is cleared.
- (void)resizeToWidth:(NSUInteger)width height:(NSUInteger)height;

/// Append the column of normalized values (0..1) @c count times.
/// Ignored if @c rowCount doesn't match the height.
- (void)appendColumn:(const float *)values rowCount:(NSUInteger)rowCount count:(NSUInteger)count;

/// Fill the history with silence
- (void)clear;

@end

NS_ASSUME_NONNULL_END

#endif
