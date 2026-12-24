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

#import "Localization.h"
#import "SpectrogramSettings.h"
#import "VisualizationSettingsUtil.h"

@implementation SpectrogramSettings

+ (NSString *)titleForPalette:(ddb_spectrogram_palette_t)palette {
    switch (palette) {
    case DDB_SPECTROGRAM_PALETTE_MAGMA:
        return _(@"Magma");
    case DDB_SPECTROGRAM_PALETTE_VIRIDIS:
        return _(@"Viridis");
    case DDB_SPECTROGRAM_PALETTE_GRAYSCALE:
        return _(@"Grayscale");
    case DDB_SPECTROGRAM_PALETTE_RAINBOW:
        return _(@"Rainbow");
    case DDB_SPECTROGRAM_PALETTE_COUNT:
        break;
    }
    return @"";
}

- (instancetype)init {
    self = [super init];
    if (self == nil) {
        return nil;
    }

    [self resetToDefaults];

    return self;
}

- (void)resetToDefaults {
    self.palette = DDB_SPECTROGRAM_PALETTE_MAGMA;
    self.scrollSpeed = 100;
    self.dbLowerBound = -80;
    self.dbUpperBound = 0;
    self.minFrequency = 20;
    self.maxFrequency = 22000;
    self.logarithmicScale = YES;
    self.useCustomBackgroundColor = NO;
    self.customBackgroundColor = nil;
}

- (NSColor *)backgroundColor {
    if (self.useCustomBackgroundColor && self.customBackgroundColor != nil) {
        return self.customBackgroundColor;
    }
    return VisualizationSettingsUtil.shared.backgroundColor;
}

@end
