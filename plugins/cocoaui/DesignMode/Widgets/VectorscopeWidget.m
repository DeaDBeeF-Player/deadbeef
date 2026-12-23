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

#import "VectorscopeSettings.h"
#import "VectorscopeVisualizationViewController.h"
#import "VectorscopeWidget.h"
#import "VisualizationSettingsUtil.h"
#include <deadbeef/deadbeef.h>

static void *kSettingsContext = &kSettingsContext;

static NSString * const kModeNames[] = {
    @"lissajous",
    @"goniometer",
};

@interface VectorscopeWidget ()

@property (nonatomic, weak) id<DesignModeDepsProtocol> deps;
@property (nonatomic) VectorscopeVisualizationViewController *visualizationViewController;
@property (nonatomic) VectorscopeSettings *settings;

@end

@implementation VectorscopeWidget

+ (NSString *)widgetType {
    return @"Vectorscope";
}

+ (NSArray<NSString *> *)observedSettingsKeys {
    return @[
        @"mode",
        @"gain",
        @"persistence",
        @"persistenceTime",
        @"lineWidth",
        @"showGraticule",
        @"showCorrelation",
        @"useCustomTraceColor",
        @"customTraceColor",
        @"useCustomBackgroundColor",
        @"customBackgroundColor",
    ];
}

- (void)dealloc {
    for (NSString *key in VectorscopeWidget.observedSettingsKeys) {
        [self.settings removeObserver:self forKeyPath:key context:kSettingsContext];
    }
}

- (instancetype)initWithDeps:(id<DesignModeDepsProtocol>)deps {
    self = [super initWithDeps:deps];
    if (self == nil) {
        return nil;
    }

    _deps = deps;

    _visualizationViewController = [VectorscopeVisualizationViewController new];

    [self.topLevelView addSubview:_visualizationViewController.view];
    [_visualizationViewController.view.leadingAnchor constraintEqualToAnchor:self.topLevelView.leadingAnchor].active = YES;
    [_visualizationViewController.view.trailingAnchor constraintEqualToAnchor:self.topLevelView.trailingAnchor].active = YES;
    [_visualizationViewController.view.topAnchor constraintEqualToAnchor:self.topLevelView.topAnchor].active = YES;
    [_visualizationViewController.view.bottomAnchor constraintEqualToAnchor:self.topLevelView.bottomAnchor].active = YES;

    _settings = [VectorscopeSettings new];
    for (NSString *key in VectorscopeWidget.observedSettingsKeys) {
        [_settings addObserver:self forKeyPath:key options:0 context:kSettingsContext];
    }

    _visualizationViewController.settings = _settings;
    [_visualizationViewController updateVectorscopeSettings:_settings];

    return self;
}

- (void)observeValueForKeyPath:(NSString *)keyPath ofObject:(id)object change:(NSDictionary *)change context:(void *)context {
    if (context == kSettingsContext) {
        // update the visualization view and save settings
        [self.visualizationViewController updateVectorscopeSettings:self.settings];
        if ([keyPath isEqualToString:@"customTraceColor"] || [keyPath isEqualToString:@"customBackgroundColor"]) {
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
    d[@"mode"] = kModeNames[self.settings.mode];
    d[@"gain"] = @(self.settings.gain);
    d[@"persistence"] = @(self.settings.persistence);
    d[@"persistenceTime"] = @(self.settings.persistenceTime);
    d[@"lineWidth"] = @(self.settings.lineWidth);
    d[@"showGraticule"] = @(self.settings.showGraticule);
    d[@"showCorrelation"] = @(self.settings.showCorrelation);
    d[@"useCustomTraceColor"] = @(self.settings.useCustomTraceColor);
    NSString *customTraceColor = self.settings.customTraceColor != nil
        ? [VisualizationSettingsUtil.shared stringForColor:self.settings.customTraceColor]
        : nil;
    if (customTraceColor != nil) {
        d[@"customTraceColor"] = customTraceColor;
    }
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
    NSString *modeName = dictionary[@"mode"];
    if ([modeName isKindOfClass:NSString.class]) {
        for (int i = DDB_VECTORSCOPE_LISSAJOUS; i <= DDB_VECTORSCOPE_GONIOMETER; i++) {
            if ([modeName isEqualToString:kModeNames[i]]) {
                self.settings.mode = (ddb_vectorscope_mode_t)i;
                break;
            }
        }
    }

    NSNumber *gain = dictionary[@"gain"];
    if ([gain isKindOfClass:NSNumber.class] && gain.floatValue >= 0.1f && gain.floatValue <= 32) {
        self.settings.gain = gain.floatValue;
    }

    NSNumber *persistence = dictionary[@"persistence"];
    if ([persistence isKindOfClass:NSNumber.class]) {
        self.settings.persistence = persistence.boolValue;
    }

    NSNumber *persistenceTime = dictionary[@"persistenceTime"];
    if ([persistenceTime isKindOfClass:NSNumber.class] && persistenceTime.intValue >= 10 && persistenceTime.intValue <= 5000) {
        self.settings.persistenceTime = persistenceTime.intValue;
    }

    NSNumber *lineWidth = dictionary[@"lineWidth"];
    if ([lineWidth isKindOfClass:NSNumber.class] && lineWidth.intValue >= 0 && lineWidth.intValue <= 8) {
        self.settings.lineWidth = lineWidth.intValue;
    }

    NSNumber *showGraticule = dictionary[@"showGraticule"];
    if ([showGraticule isKindOfClass:NSNumber.class]) {
        self.settings.showGraticule = showGraticule.boolValue;
    }

    NSNumber *showCorrelation = dictionary[@"showCorrelation"];
    if ([showCorrelation isKindOfClass:NSNumber.class]) {
        self.settings.showCorrelation = showCorrelation.boolValue;
    }

    NSNumber *useCustomTraceColor = dictionary[@"useCustomTraceColor"];
    if ([useCustomTraceColor isKindOfClass:NSNumber.class]) {
        self.settings.useCustomTraceColor = useCustomTraceColor.boolValue;
    }

    NSString *customTraceColor = dictionary[@"customTraceColor"];
    if ([customTraceColor isKindOfClass:NSString.class]) {
        self.settings.customTraceColor = [VisualizationSettingsUtil.shared colorForString:customTraceColor];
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
