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

#import "WrappingCheckbox.h"

static const CGFloat kTextSpacing = 6;

@interface WrappingCheckboxButton : NSButton

@property (nonatomic, weak) NSTextField *label;

@end

@implementation WrappingCheckboxButton

- (void)setEnabled:(BOOL)enabled {
    [super setEnabled:enabled];
    // (AppKit doesn't make a label grey by itself)
    self.label.textColor = enabled ? NSColor.labelColor : NSColor.tertiaryLabelColor;
}

- (void)setToolTip:(NSString *)toolTip {
    [super setToolTip:toolTip];
    self.label.toolTip = toolTip;
}

@end

#pragma mark -

@interface WrappingCheckbox ()

@property (nonatomic, readwrite) NSButton *button;
@property (nonatomic) BOOL isPressed;

@end

@implementation WrappingCheckbox

- (instancetype)initWithTitle:(NSString *)title target:(id)target action:(SEL)action {
    self = [super initWithFrame:NSZeroRect];
    if (!self) {
        return nil;
    }

    // The title is not shown, so AppKit doesn't make it the accessibility name
    WrappingCheckboxButton *button = [WrappingCheckboxButton checkboxWithTitle:title target:target action:action];
    button.imagePosition = NSImageOnly;
    button.cell.accessibilityLabel = title;
    [button setContentHuggingPriority:NSLayoutPriorityRequired forOrientation:NSLayoutConstraintOrientationHorizontal];
    [button setContentCompressionResistancePriority:NSLayoutPriorityRequired forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *label = [NSTextField wrappingLabelWithString:title];
    label.selectable = NO;
    label.cell.accessibilityElement = NO;
    [label setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
    [label setContentCompressionResistancePriority:NSLayoutPriorityRequired forOrientation:NSLayoutConstraintOrientationVertical];

    button.label = label;
    _button = button;

    self.orientation = NSUserInterfaceLayoutOrientationHorizontal;
    self.distribution = NSStackViewDistributionFill;
    self.alignment = NSLayoutAttributeFirstBaseline;
    self.spacing = kTextSpacing;
    [self addArrangedSubview:button];
    [self addArrangedSubview:label];

    return self;
}

#pragma mark - Clicks on the text

- (NSView *)hitTest:(NSPoint)point {
    NSView *view = [super hitTest:point];
    return view == nil || view == self.button ? view : self;
}

- (BOOL)acceptsFirstMouse:(NSEvent *)event {
    return YES;
}

- (void)press:(BOOL)isPressed {
    self.isPressed = isPressed;
    [self.button highlight:isPressed];
}

- (void)mouseDown:(NSEvent *)event {
    if (self.button.enabled) {
        [self press:YES];
    }
}

- (void)mouseDragged:(NSEvent *)event {
    if (self.button.enabled) {
        [self press:NSPointInRect ([self convertPoint:event.locationInWindow fromView:nil], self.bounds)];
    }
}

- (void)mouseUp:(NSEvent *)event {
    if (self.isPressed) {
        [self press:NO];
        [self.button performClick:nil];
    }
}

@end
