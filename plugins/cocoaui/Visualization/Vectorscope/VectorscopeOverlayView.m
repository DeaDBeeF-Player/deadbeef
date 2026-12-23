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

#import "VectorscopeOverlayView.h"
#import "VisualizationSettingsUtil.h"

// From the bottom edge of the vectorscope view to the middle of the bar of the correlation meter
static const CGFloat kMeterBarDistance = 14;
static const CGFloat kMeterBarHeight = 6;
// How far the center tick reaches out of the bar
static const CGFloat kMeterTickExtent = 2;
static const CGFloat kMeterLabelSpacing = 4;
static const CGFloat kLabelInset = 4;

@interface VectorscopeOverlayView ()

@property (nonatomic) VectorscopeSettings *settings;
@property (nonatomic) NSDictionary *textAttrs;
@property (nonatomic) float correlation;
@property (nonatomic) NSView *labelsLayerView;

- (void)drawLabelsIfEnabled;

@end

/// Transparent view above the vectorscope (Metal) view, with the channel labels:
/// the labels are inside of the plot, so they can't be drawn by the view below.
@interface VectorscopeLabelsLayerView : NSView
@end

@implementation VectorscopeLabelsLayerView

- (BOOL)isOpaque {
    return NO;
}

// Let the events (e.g. the context menu) go through
- (NSView *)hitTest:(NSPoint)point {
    return nil;
}

- (void)drawRect:(NSRect)dirtyRect {
    VectorscopeOverlayView *overlay = (VectorscopeOverlayView *)self.superview;

    // The overlay draws in its own coordinates
    [NSGraphicsContext saveGraphicsState];
    NSAffineTransform *transform = [NSAffineTransform transform];
    [transform translateXBy:-self.frame.origin.x yBy:-self.frame.origin.y];
    [transform concat];
    [overlay drawLabelsIfEnabled];
    [NSGraphicsContext restoreGraphicsState];
}

@end

@implementation VectorscopeOverlayView

+ (NSFont *)labelFont {
    return [NSFont systemFontOfSize:10];
}

// The "0" is below the bar, and the height of a line depends on the system's font
+ (CGFloat)meterHeight {
    CGFloat labelHeight = ceil ([@"0" sizeWithAttributes:@{ NSFontAttributeName: self.labelFont }].height);
    return kMeterBarDistance + kMeterBarHeight / 2 + kMeterTickExtent + labelHeight;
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
        NSFontAttributeName: self.class.labelFont,
        NSParagraphStyleAttributeName: paragraphStyle,
        NSForegroundColorAttributeName: [NSColor.whiteColor colorWithAlphaComponent:0.4],
    };
}

// The plot square, in the coordinates of this view
- (NSRect)plotRect {
    NSRect frame = self.subviews[0].frame;
    CGFloat halfSize = VectorscopePlotHalfSize (frame.size, VectorscopePlotMargin);
    CGFloat centerX = NSMidX (frame);
    CGFloat centerY = NSMidY (frame);
    return NSMakeRect (centerX - halfSize, centerY - halfSize, halfSize * 2, halfSize * 2);
}

typedef enum {
    LabelPositionTop,
    LabelPositionRight,
    LabelPositionTopLeft,
    LabelPositionTopRight,
} LabelPosition;

- (void)drawLabel:(NSString *)string at:(LabelPosition)position inRect:(NSRect)plot {
    NSSize extents = [string sizeWithAttributes:self.textAttrs];
    NSPoint point;
    switch (position) {
    case LabelPositionTop:
        point = NSMakePoint (NSMidX (plot) - extents.width / 2, NSMaxY (plot) - extents.height - kLabelInset);
        break;
    case LabelPositionRight:
        point = NSMakePoint (NSMaxX (plot) - extents.width - kLabelInset, NSMidY (plot) - extents.height / 2);
        break;
    case LabelPositionTopLeft:
        point = NSMakePoint (plot.origin.x + kLabelInset, NSMaxY (plot) - extents.height - kLabelInset);
        break;
    case LabelPositionTopRight:
        point = NSMakePoint (NSMaxX (plot) - extents.width - kLabelInset, NSMaxY (plot) - extents.height - kLabelInset);
        break;
    }
    [string drawAtPoint:point withAttributes:self.textAttrs];
}

- (void)drawLabelsIfEnabled {
    if (self.settings.showGraticule && self.subviews.count > 0) {
        [self drawLabels];
    }
}

// Keep the labels above the vectorscope view
- (void)didAddSubview:(NSView *)subview {
    [super didAddSubview:subview];

    if (subview == self.labelsLayerView || self.labelsLayerView != nil) {
        return;
    }

    VectorscopeLabelsLayerView *layerView = [VectorscopeLabelsLayerView new];
    layerView.translatesAutoresizingMaskIntoConstraints = NO;
    self.labelsLayerView = layerView;
    [self addSubview:layerView positioned:NSWindowAbove relativeTo:subview];
    [NSLayoutConstraint activateConstraints:@[
        [layerView.leadingAnchor constraintEqualToAnchor:subview.leadingAnchor],
        [layerView.trailingAnchor constraintEqualToAnchor:subview.trailingAnchor],
        [layerView.topAnchor constraintEqualToAnchor:subview.topAnchor],
        [layerView.bottomAnchor constraintEqualToAnchor:subview.bottomAnchor],
    ]];
}

- (void)drawLabels {
    NSRect plot = [self plotRect];
    if (plot.size.width <= 0) {
        return;
    }

    switch (self.settings.mode) {
    case DDB_VECTORSCOPE_LISSAJOUS:
        // L is on the X axis, R is on the Y axis, the diagonals are the mono (L=R) and the side (L=-R) signals
        [self drawLabel:@"R" at:LabelPositionTop inRect:plot];
        [self drawLabel:@"L" at:LabelPositionRight inRect:plot];
        [self drawLabel:@"S" at:LabelPositionTopLeft inRect:plot];
        [self drawLabel:@"M" at:LabelPositionTopRight inRect:plot];
        break;
    case DDB_VECTORSCOPE_GONIOMETER:
        // M is vertical, S is horizontal, and L and R are on the diagonals
        [self drawLabel:@"M" at:LabelPositionTop inRect:plot];
        [self drawLabel:@"S" at:LabelPositionRight inRect:plot];
        [self drawLabel:@"L" at:LabelPositionTopLeft inRect:plot];
        [self drawLabel:@"R" at:LabelPositionTopRight inRect:plot];
        break;
    }
}

- (void)drawCorrelationMeter {
    NSRect plot = [self plotRect];
    NSRect frame = self.subviews[0].frame;

    NSString *minus = @"-1";
    NSString *zero = @"0";
    NSString *plus = @"+1";
    NSSize minusExtents = [minus sizeWithAttributes:self.textAttrs];
    NSSize zeroExtents = [zero sizeWithAttributes:self.textAttrs];
    NSSize plusExtents = [plus sizeWithAttributes:self.textAttrs];

    // below the vectorscope view, with room for the labels at both ends
    CGFloat labelRoom = MAX (minusExtents.width, plusExtents.width) + kMeterLabelSpacing + kLabelInset;
    CGFloat width = MIN (MIN (plot.size.width, 240), frame.size.width - labelRoom * 2);
    if (width <= 0) {
        return;
    }
    CGFloat barY = frame.origin.y - kMeterBarDistance - kMeterBarHeight / 2;
    NSRect track = NSMakeRect (NSMidX (frame) - width / 2, barY, width, kMeterBarHeight);

    [[NSColor.whiteColor colorWithAlphaComponent:0.12] setFill];
    [[NSBezierPath bezierPathWithRoundedRect:track xRadius:kMeterBarHeight / 2 yRadius:kMeterBarHeight / 2] fill];

    // the value is drawn from the center of the track
    CGFloat centerX = NSMidX (track);
    CGFloat valueX = centerX + self.correlation * width / 2;
    NSRect valueRect = NSMakeRect (MIN (centerX, valueX), track.origin.y, fabs (valueX - centerX), kMeterBarHeight);
    NSColor *valueColor = self.correlation >= 0
        ? [NSColor colorWithSRGBRed:0.3 green:0.85 blue:0.4 alpha:0.9]
        : [NSColor colorWithSRGBRed:0.95 green:0.3 blue:0.3 alpha:0.9];
    [valueColor setFill];
    NSRectFill (valueRect);

    // center tick
    [[NSColor.whiteColor colorWithAlphaComponent:0.5] setFill];
    NSRectFill (NSMakeRect (centerX - 0.5, track.origin.y - kMeterTickExtent, 1, kMeterBarHeight + kMeterTickExtent * 2));

    // labels
    CGFloat labelY = track.origin.y + kMeterBarHeight / 2 - minusExtents.height / 2;
    [minus drawAtPoint:NSMakePoint (track.origin.x - minusExtents.width - kMeterLabelSpacing, labelY) withAttributes:self.textAttrs];
    [plus drawAtPoint:NSMakePoint (NSMaxX (track) + kMeterLabelSpacing, labelY) withAttributes:self.textAttrs];
    [zero drawAtPoint:NSMakePoint (centerX - zeroExtents.width / 2, track.origin.y - kMeterTickExtent - zeroExtents.height) withAttributes:self.textAttrs];
}

- (void)drawRect:(NSRect)dirtyRect {
    [super drawRect:dirtyRect];

    [(self.settings != nil ? self.settings.backgroundColor : VisualizationSettingsUtil.shared.backgroundColor) setFill];
    NSRectFill (dirtyRect);

    if (self.subviews.count == 0 || self.settings == nil) {
        return;
    }

    if (self.settings.showCorrelation) {
        [self drawCorrelationMeter];
    }
}

- (void)updateSettings:(VectorscopeSettings *)settings {
    self.settings = settings;
    self.needsDisplay = YES;
    self.labelsLayerView.needsDisplay = YES;
}

- (void)updateCorrelation:(float)correlation {
    if (!self.settings.showCorrelation || fabsf (correlation - self.correlation) < 0.005f) {
        self.correlation = correlation;
        return;
    }
    self.correlation = correlation;
    self.needsDisplay = YES;
}

@end
