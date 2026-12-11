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

#import "SpectrogramLabelsView.h"
#import "VisualizationSettingsUtil.h"

static const CGFloat kFrequencyLabelsWidth = 40;
static const CGFloat kLegendWidth = 44;
static const CGFloat kVerticalMargin = 8;
static const CGFloat kLegendBarWidth = 8;
static const CGFloat kLegendBarGap = 6;
static const int kLegendGradientColorCount = 32;

@interface SpectrogramLabelsView () {
    ddb_spectrogram_draw_data_t _labels;
}

@property (nonatomic) SpectrogramSettings *settings;
@property (nonatomic) NSDictionary *textAttrs;

@end

@implementation SpectrogramLabelsView

+ (CGFloat)frequencyLabelsWidth {
    return kFrequencyLabelsWidth;
}

+ (CGFloat)legendWidth {
    return kLegendWidth;
}

+ (CGFloat)verticalMargin {
    return kVerticalMargin;
}

- (instancetype)initWithFrame:(NSRect)frame {
    self = [super initWithFrame:frame];
    if (self == nil) {
        return nil;
    }

    [self setup];

    return self;
}

- (instancetype)initWithCoder:(NSCoder *)coder {
    self = [super initWithCoder:coder];
    if (self == nil) {
        return nil;
    }

    [self setup];

    return self;
}

- (void)setup {
    NSMutableParagraphStyle *paragraphStyle = [NSMutableParagraphStyle new];
    paragraphStyle.alignment = NSTextAlignmentLeft;

    self.textAttrs = @{
        NSFontAttributeName: [NSFont fontWithName:@"HelveticaNeue" size:10],
        NSParagraphStyleAttributeName: paragraphStyle,
        NSForegroundColorAttributeName: [NSColor.whiteColor colorWithAlphaComponent:0.4],
    };
}

- (void)drawFrequencyLabels {
    NSRect frame = self.subviews[0].frame;
    CGFloat scale = self.window.backingScaleFactor;

    for (int i = 0; i < _labels.label_freq_count; i++) {
        CGFloat y = frame.origin.y + _labels.label_freq_positions[i] / scale;
        if (y < frame.origin.y || y > NSMaxY (frame)) {
            continue;
        }

        NSString *string = @(_labels.label_freq_texts[i]);
        NSSize extents = [string sizeWithAttributes:self.textAttrs];
        CGFloat x = frame.origin.x - extents.width - 4;
        [string drawAtPoint:NSMakePoint (x, y - extents.height / 2) withAttributes:self.textAttrs];
    }
}

- (void)drawLegend {
    NSRect frame = self.subviews[0].frame;
    NSRect barRect = NSMakeRect (NSMaxX (frame) + kLegendBarGap, frame.origin.y, kLegendBarWidth, frame.size.height);

    // gradient of the palette, the highest level is at the top
    uint8_t rgba[kLegendGradientColorCount * 4];
    ddb_spectrogram_palette_fill (self.settings.palette, rgba, kLegendGradientColorCount);
    NSMutableArray<NSColor *> *colors = [NSMutableArray new];
    for (int i = 0; i < kLegendGradientColorCount; i++) {
        [colors addObject:[NSColor colorWithSRGBRed:rgba[i * 4] / 255.0
                                              green:rgba[i * 4 + 1] / 255.0
                                               blue:rgba[i * 4 + 2] / 255.0
                                              alpha:1]];
    }
    NSGradient *gradient = [[NSGradient alloc] initWithColors:colors];
    [gradient drawInRect:barRect angle:90];

    // dB labels
    int lower = self.settings.dbLowerBound;
    int upper = self.settings.dbUpperBound;
    int range = upper - lower;
    if (range <= 0) {
        return;
    }
    const int step = 10;

    // multiples of the step within the range
    int first = (int)ceil ((double)lower / step) * step;
    for (int db = first; db <= upper; db += step) {
        CGFloat y = barRect.origin.y + (CGFloat)(db - lower) / range * barRect.size.height;
        NSString *string = [NSString stringWithFormat:@"%d", db];
        NSSize extents = [string sizeWithAttributes:self.textAttrs];
        [string drawAtPoint:NSMakePoint (NSMaxX (barRect) + 4, y - extents.height / 2) withAttributes:self.textAttrs];
    }
}

- (void)drawRect:(NSRect)dirtyRect {
    [super drawRect:dirtyRect];

    [(self.settings != nil ? self.settings.backgroundColor : VisualizationSettingsUtil.shared.backgroundColor) setFill];
    NSRectFill (dirtyRect);

    if (self.subviews.count == 0 || self.settings == nil) {
        return;
    }

    [self drawFrequencyLabels];
    [self drawLegend];
}

- (void)updateDrawData:(const ddb_spectrogram_draw_data_t *)drawData {
    BOOL changed = drawData->label_freq_count != _labels.label_freq_count
        || memcmp (drawData->label_freq_positions, _labels.label_freq_positions, sizeof (_labels.label_freq_positions)) != 0
        || memcmp (drawData->label_freq_texts, _labels.label_freq_texts, sizeof (_labels.label_freq_texts)) != 0;

    if (!changed) {
        return;
    }

    memcpy (_labels.label_freq_positions, drawData->label_freq_positions, sizeof (_labels.label_freq_positions));
    memcpy (_labels.label_freq_texts, drawData->label_freq_texts, sizeof (_labels.label_freq_texts));
    _labels.label_freq_count = drawData->label_freq_count;
    self.needsDisplay = YES;
}

- (void)updateSettings:(SpectrogramSettings *)settings {
    self.settings = settings;
    self.needsDisplay = YES;
}

@end
