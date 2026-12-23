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

#import "SpectrogramSettings.h"
#import "SpectrogramVisualizationViewController.h"
#import "SpectrogramWidget.h"
#import "VisualizationSettingsUtil.h"
#include <deadbeef/deadbeef.h>

static void *kSettingsContext = &kSettingsContext;

static NSString * const kPaletteNames[DDB_SPECTROGRAM_PALETTE_COUNT] = {
    @"magma",
    @"viridis",
    @"grayscale",
    @"rainbow",
};

@interface SpectrogramWidget ()

@property (nonatomic, weak) id<DesignModeDepsProtocol> deps;
@property (nonatomic) SpectrogramVisualizationViewController *visualizationViewController;
@property (nonatomic) SpectrogramSettings *settings;

@end

@implementation SpectrogramWidget

+ (NSString *)widgetType {
    return @"Spectrogram";
}

+ (NSArray<NSString *> *)observedSettingsKeys {
    return @[
        @"palette",
        @"scrollSpeed",
        @"dbLowerBound",
        @"dbUpperBound",
        @"minFrequency",
        @"maxFrequency",
        @"logarithmicScale",
        @"useCustomBackgroundColor",
        @"customBackgroundColor",
    ];
}

- (void)dealloc {
    for (NSString *key in SpectrogramWidget.observedSettingsKeys) {
        [self.settings removeObserver:self forKeyPath:key context:kSettingsContext];
    }
}

- (instancetype)initWithDeps:(id<DesignModeDepsProtocol>)deps {
    self = [super initWithDeps:deps];
    if (self == nil) {
        return nil;
    }

    _deps = deps;

    _visualizationViewController = [SpectrogramVisualizationViewController new];

    [self.topLevelView addSubview:_visualizationViewController.view];
    [_visualizationViewController.view.leadingAnchor constraintEqualToAnchor:self.topLevelView.leadingAnchor].active = YES;
    [_visualizationViewController.view.trailingAnchor constraintEqualToAnchor:self.topLevelView.trailingAnchor].active = YES;
    [_visualizationViewController.view.topAnchor constraintEqualToAnchor:self.topLevelView.topAnchor].active = YES;
    [_visualizationViewController.view.bottomAnchor constraintEqualToAnchor:self.topLevelView.bottomAnchor].active = YES;

    _settings = [SpectrogramSettings new];
    for (NSString *key in SpectrogramWidget.observedSettingsKeys) {
        [_settings addObserver:self forKeyPath:key options:0 context:kSettingsContext];
    }

    _visualizationViewController.settings = _settings;
    [_visualizationViewController updateSpectrogramSettings:_settings];

    return self;
}

- (void)observeValueForKeyPath:(NSString *)keyPath ofObject:(id)object change:(NSDictionary *)change context:(void *)context {
    if (context == kSettingsContext) {
        // update the visualization view and save settings
        [self.visualizationViewController updateSpectrogramSettings:self.settings];
        if ([keyPath isEqualToString:@"customBackgroundColor"]) {
            [self.visualizationViewController message:DB_EV_CONFIGCHANGED ctx:0 p1:0 p2:0]; // redraw
            [self.deps.state layoutIsChangingLive];
        }
        else {
            [self.deps.state layoutDidChange];
        }
    }
    else {
        [super observeValueForKeyPath:keyPath ofObject:object change:change context:context];
    }
}

#pragma mark - Overrides

- (NSDictionary *)serializedSettingsDictionary {
    NSMutableDictionary *d = [NSMutableDictionary new];
    d[@"palette"] = kPaletteNames[self.settings.palette];
    d[@"scrollSpeed"] = @(self.settings.scrollSpeed);
    d[@"dbLowerBound"] = @(self.settings.dbLowerBound);
    d[@"dbUpperBound"] = @(self.settings.dbUpperBound);
    d[@"minFrequency"] = @(self.settings.minFrequency);
    d[@"maxFrequency"] = @(self.settings.maxFrequency);
    d[@"logarithmicScale"] = @(self.settings.logarithmicScale);
    d[@"useCustomBackgroundColor"] = @(self.settings.useCustomBackgroundColor);
    NSString *customBackgroundColor = self.settings.customBackgroundColor != nil
        ? [VisualizationSettingsUtil.shared stringForColor:self.settings.customBackgroundColor]
        : nil;
    if (customBackgroundColor != nil) {
        d[@"customBackgroundColor"] = customBackgroundColor;
    }
    return d.copy;
}

- (BOOL)deserializeFromSettingsDictionary:(NSDictionary *)dictionary {
    NSString *paletteName = dictionary[@"palette"];
    if ([paletteName isKindOfClass:NSString.class]) {
        for (int i = 0; i < DDB_SPECTROGRAM_PALETTE_COUNT; i++) {
            if ([paletteName isEqualToString:kPaletteNames[i]]) {
                self.settings.palette = (ddb_spectrogram_palette_t)i;
                break;
            }
        }
    }

    NSNumber *scrollSpeed = dictionary[@"scrollSpeed"];
    if ([scrollSpeed isKindOfClass:NSNumber.class] && scrollSpeed.intValue >= 1 && scrollSpeed.intValue <= 2000) {
        self.settings.scrollSpeed = scrollSpeed.intValue;
    }

    // the bounds are applied together, only if they make sense
    NSNumber *dbLowerBound = dictionary[@"dbLowerBound"];
    NSNumber *dbUpperBound = dictionary[@"dbUpperBound"];
    if ([dbLowerBound isKindOfClass:NSNumber.class] && [dbUpperBound isKindOfClass:NSNumber.class]
        && dbLowerBound.intValue < dbUpperBound.intValue && dbLowerBound.intValue >= -200 && dbUpperBound.intValue <= 60) {
        self.settings.dbLowerBound = dbLowerBound.intValue;
        self.settings.dbUpperBound = dbUpperBound.intValue;
    }

    NSNumber *minFrequency = dictionary[@"minFrequency"];
    NSNumber *maxFrequency = dictionary[@"maxFrequency"];
    if ([minFrequency isKindOfClass:NSNumber.class] && [maxFrequency isKindOfClass:NSNumber.class]
        && minFrequency.intValue >= 1 && minFrequency.intValue < maxFrequency.intValue && maxFrequency.intValue <= 192000) {
        self.settings.minFrequency = minFrequency.intValue;
        self.settings.maxFrequency = maxFrequency.intValue;
    }

    NSNumber *logarithmicScale = dictionary[@"logarithmicScale"];
    if ([logarithmicScale isKindOfClass:NSNumber.class]) {
        self.settings.logarithmicScale = logarithmicScale.boolValue;
    }

    NSNumber *useCustomBackgroundColor = dictionary[@"useCustomBackgroundColor"];
    if ([useCustomBackgroundColor isKindOfClass:NSNumber.class]) {
        self.settings.useCustomBackgroundColor = useCustomBackgroundColor.boolValue;
    }

    NSString *customBackgroundColor = dictionary[@"customBackgroundColor"];
    if ([customBackgroundColor isKindOfClass:NSString.class]) {
        self.settings.customBackgroundColor = [VisualizationSettingsUtil.shared colorForString:customBackgroundColor];
    }

    return YES;
}

- (void)message:(uint32_t)_id ctx:(uintptr_t)ctx p1:(uint32_t)p1 p2:(uint32_t)p2 {
    [self.visualizationViewController message:_id ctx:ctx p1:p1 p2:p2];
}

@end
