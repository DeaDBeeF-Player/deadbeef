//
//  SpectrumAnalyzerPreferencesWindowController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 14/11/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import "Localization.h"
#import "SpectrumAnalyzerPreferencesViewController.h"
#import "SpectrumAnalyzerPreferencesWindowController.h"

@interface SpectrumAnalyzerPreferencesWindowController ()

@property (nonatomic) SpectrumAnalyzerPreferencesViewController *viewController;

@end

@implementation SpectrumAnalyzerPreferencesWindowController

- (NSNibName)windowNibName {
    return @"";
}

- (void)loadWindow {
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable | NSWindowStyleMaskUtilityWindow;
    NSPanel *panel = [[NSPanel alloc] initWithContentRect:NSMakeRect (167, 88, 291, 122)
                                                styleMask:styleMask
                                                  backing:NSBackingStoreBuffered
                                                    defer:NO];
    panel.title = _(@"Spectrum Analyzer");
    panel.allowsToolTipsWhenApplicationIsInactive = NO;
    panel.autorecalculatesKeyViewLoop = NO;
    panel.hidesOnDeactivate = YES;
    panel.releasedWhenClosed = NO;

    self.window = panel;
}

- (void)windowDidLoad {
    [super windowDidLoad];

    self.viewController = [SpectrumAnalyzerPreferencesViewController new];
    self.viewController.settings = self.settings;

    self.contentViewController = self.viewController;
}

@end
