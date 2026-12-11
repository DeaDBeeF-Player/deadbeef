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
#include "spectrogram.h"

NS_ASSUME_NONNULL_BEGIN

@interface SpectrogramSettings : NSObject

+ (NSString *)titleForPalette:(ddb_spectrogram_palette_t)palette;

@property (nonatomic) ddb_spectrogram_palette_t palette;

/// How fast the image scrolls, in points per second
@property (nonatomic) int scrollSpeed;

/// dB value for the lowest color of the palette
@property (nonatomic) int dbLowerBound;

/// dB value for the highest color of the palette
@property (nonatomic) int dbUpperBound;

@property (nonatomic) int minFrequency;
@property (nonatomic) int maxFrequency;

@property (nonatomic) BOOL logarithmicScale;

@property (nonatomic) BOOL useCustomBackgroundColor;

/// Remembered while @c useCustomBackgroundColor is off, if it was ever chosen
@property (nonatomic, nullable) NSColor *customBackgroundColor;

/// The custom background color, if it's enabled and chosen, otherwise the default background color of the visualizations
@property (nonatomic, readonly) NSColor *backgroundColor;

/// Set all the settings to their default values
- (void)resetToDefaults;

@end

NS_ASSUME_NONNULL_END
