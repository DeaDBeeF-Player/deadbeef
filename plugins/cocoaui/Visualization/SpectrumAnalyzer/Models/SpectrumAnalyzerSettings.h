//
//  SpectrumAnalyzerSettings.h
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 28/07/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import <Foundation/Foundation.h>
#include "analyzer.h"

NS_ASSUME_NONNULL_BEGIN

@interface SpectrumAnalyzerSettings : NSObject

@property (nonatomic) ddb_analyzer_mode_t mode;
@property (nonatomic) int distanceBetweenBars; // WIDTH/x
@property (nonatomic) int barGranularity; // 24/x

@property (nonatomic) BOOL useCustomPeakColor;
@property (nonatomic) BOOL useCustomBarColor;
@property (nonatomic) BOOL useCustomBackgroundColor;
@property (nonatomic, nullable) NSColor *customPeakColor;
@property (nonatomic, nullable) NSColor *customBarColor;
@property (nonatomic, nullable) NSColor *customBackgroundColor;

- (void)resetColorsToDefaults;

@end

NS_ASSUME_NONNULL_END
