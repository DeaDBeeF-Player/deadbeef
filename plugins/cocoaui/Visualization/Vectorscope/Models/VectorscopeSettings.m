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
#import "VectorscopeSettings.h"
#import "VisualizationSettingsUtil.h"

@implementation VectorscopeSettings

+ (NSString *)titleForMode:(ddb_vectorscope_mode_t)mode {
    switch (mode) {
    case DDB_VECTORSCOPE_LISSAJOUS:
        return _(@"Lissajous");
    case DDB_VECTORSCOPE_GONIOMETER:
        return _(@"Goniometer");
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
    self.mode = DDB_VECTORSCOPE_GONIOMETER;
    self.gain = 1;
    self.persistence = YES;
    self.persistenceTime = 300;
    self.lineWidth = 0;
    self.showGraticule = YES;
    self.showCorrelation = YES;
    self.useCustomTraceColor = NO;
    self.customTraceColor = nil;
    self.useCustomBackgroundColor = NO;
    self.customBackgroundColor = nil;
}

- (NSColor *)traceColor {
    if (self.useCustomTraceColor && self.customTraceColor != nil) {
        return self.customTraceColor;
    }
    return VisualizationSettingsUtil.shared.baseColor;
}

- (NSColor *)backgroundColor {
    if (self.useCustomBackgroundColor && self.customBackgroundColor != nil) {
        return self.customBackgroundColor;
    }
    return VisualizationSettingsUtil.shared.backgroundColor;
}

@end
