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
#include "vectorscope.h"

NS_ASSUME_NONNULL_BEGIN

@interface VectorscopeSettings : NSObject

+ (NSString *)titleForMode:(ddb_vectorscope_mode_t)mode;

@property (nonatomic) ddb_vectorscope_mode_t mode;

/// Amplitude multiplier
@property (nonatomic) float gain;

/// Leave the afterglow of the trace
@property (nonatomic) BOOL persistence;

/// Time for the afterglow to fade by about 2/3, ms
@property (nonatomic) int persistenceTime;

/// Width of the trace in backing pixels. 0 is Auto: 1 point, i.e. 2 pixels on a Retina display.
@property (nonatomic) int lineWidth;

@property (nonatomic) BOOL showGraticule;
@property (nonatomic) BOOL showCorrelation;

@property (nonatomic) BOOL useCustomTraceColor;

/// Remembered while @c useCustomTraceColor is off, if it was ever chosen
@property (nonatomic, nullable) NSColor *customTraceColor;

/// The custom trace color, if it's enabled and chosen, otherwise the base color of the visualizations
@property (nonatomic, readonly) NSColor *traceColor;

@property (nonatomic) BOOL useCustomBackgroundColor;

/// Remembered while @c useCustomBackgroundColor is off, if it was ever chosen
@property (nonatomic, nullable) NSColor *customBackgroundColor;

/// The custom background color, if it's enabled and chosen, otherwise the default background color of the visualizations
@property (nonatomic, readonly) NSColor *backgroundColor;

/// Set all the settings to their default values
- (void)resetToDefaults;

@end

NS_ASSUME_NONNULL_END
