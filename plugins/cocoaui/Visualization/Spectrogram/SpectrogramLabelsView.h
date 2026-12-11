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
#import "SpectrogramSettings.h"
#include "spectrogram.h"

NS_ASSUME_NONNULL_BEGIN

/// The container of the spectrogram: draws the background, the frequency labels on the left,
/// and the dB color scale legend on the right of the first subview (the spectrogram itself).
@interface SpectrogramLabelsView : NSView

/// Width of the area on the left of the spectrogram, which has the frequency labels
@property (nonatomic, class, readonly) CGFloat frequencyLabelsWidth;

/// Width of the area on the right of the spectrogram, which has the color scale legend
@property (nonatomic, class, readonly) CGFloat legendWidth;

/// Height of the margin above and below the spectrogram
@property (nonatomic, class, readonly) CGFloat verticalMargin;

- (void)updateSettings:(SpectrogramSettings *)settings;

/// Copy the frequency labels. The label positions are in the backing pixels of the spectrogram view.
- (void)updateDrawData:(const ddb_spectrogram_draw_data_t *)drawData;

@end

NS_ASSUME_NONNULL_END
