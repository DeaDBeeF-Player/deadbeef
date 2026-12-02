/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2021 Oleksiy Yakovenko and other contributors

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



#import "DdbVolumeBar.h"

@implementation DdbVolumeBar

- (instancetype)initWithFrame:(NSRect)frameRect {
    self = [super initWithFrame:frameRect];
    [self setup];
    return self;
}

- (instancetype)initWithCoder:(NSCoder *)coder {
    self = [super initWithCoder:coder];
    [self setup];
    return self;
}

- (void)setup {
    NSLayoutConstraint *widthConstraint = [self.widthAnchor constraintEqualToConstant:96];
    widthConstraint.priority = NSLayoutPriorityDefaultHigh;
    [NSLayoutConstraint activateConstraints:@[
        widthConstraint,
    ]];
}

- (void)scrollWheel:(NSEvent *)event {
    // Ignore trackpad inertia, so that the volume stops changing when the fingers are lifted
    if (event.momentumPhase != NSEventPhaseNone) {
        return;
    }

    CGFloat delta = event.scrollingDeltaY;
    if (delta == 0) {
        [super scrollWheel:event];
        return;
    }

    // Scrolling up should always increase the volume, regardless of the natural scrolling setting
    if (event.isDirectionInvertedFromDevice) {
        delta = -delta;
    }

    double range = self.maxValue - self.minValue;
    double change = event.hasPreciseScrollingDeltas
        ? delta * range / MAX(1, NSWidth(self.bounds))
        : copysign(range * 0.05, delta);
    double value = MIN(self.maxValue, MAX(self.minValue, self.doubleValue + change));
    if (value != self.doubleValue) {
        self.doubleValue = value;
        [self sendAction:self.action to:self.target];
    }
}

@end
