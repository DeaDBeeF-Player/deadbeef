//
//  SpectrumAnalyzerSettings.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 28/07/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import "SpectrumAnalyzerSettings.h"

@implementation SpectrumAnalyzerSettings

- (void)resetColorsToDefaults {
    self.useCustomPeakColor = NO;
    self.customPeakColor = nil;
    self.useCustomBarColor = NO;
    self.customBarColor = nil;
    self.useCustomBackgroundColor = NO;
    self.customBackgroundColor = nil;
}

@end
