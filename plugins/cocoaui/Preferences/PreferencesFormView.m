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

#import "PreferencesFormView.h"
#import "WrappingCheckbox.h"

static const CGFloat kLabelWidth = 150;
static const CGFloat kColumnSpacing = 8;
static const CGFloat kRowSpacing = 4;
static const CGFloat kDependentIndent = 20;
static const CGFloat kSliderValueSpacing = 8;
static const NSInteger kVisibleComboBoxItems = 5;

/// A combo box whose text is in line with its label
@interface PreferencesComboBox : NSComboBox

@end

@implementation PreferencesComboBox

#ifdef __APPLE__
// AppKit's first baseline of a combo box is almost 3 points above its text. The last one is right, and there is only one line.
- (CGFloat)firstBaselineOffsetFromTop {
    return self.intrinsicContentSize.height - self.lastBaselineOffsetFromBottom;
}
#endif

@end

#pragma mark -

@interface PreferencesFormView ()

@property (nonatomic) NSMapTable<NSComboBox *, NSTextField *> *comboBoxLabels;

@end

@implementation PreferencesFormView

- (instancetype)init {
    self = [super initWithFrame:NSZeroRect];
    if (!self) {
        return nil;
    }

    _comboBoxLabels = [NSMapTable strongToStrongObjectsMapTable];

    self.translatesAutoresizingMaskIntoConstraints = NO;
    self.rowSpacing = kRowSpacing;
    self.columnSpacing = kColumnSpacing;
    self.rowAlignment = NSGridRowAlignmentFirstBaseline;

    // The columns come with the first row
    [self addRowWithViews:@[NSGridCell.emptyContentView, NSGridCell.emptyContentView]];
    [self columnAtIndex:0].width = kLabelWidth;
    [self columnAtIndex:0].xPlacement = NSGridCellPlacementFill;
    [self columnAtIndex:1].xPlacement = NSGridCellPlacementFill;
    [self removeRowAtIndex:0];

    return self;
}

- (nullable NSTextField *)addRowWithOptionalLabel:(NSString *)label view:(NSView *)view {
    if (label == nil) {
        [self addRowWithViews:@[NSGridCell.emptyContentView, view]];
        return nil;
    }

    NSTextField *labelView = [NSTextField wrappingLabelWithString:label];
    labelView.selectable = NO;
    labelView.alignment = NSTextAlignmentRight;
    labelView.preferredMaxLayoutWidth = kLabelWidth;
    [labelView setContentCompressionResistancePriority:NSLayoutPriorityRequired forOrientation:NSLayoutConstraintOrientationVertical];

    [self addRowWithViews:@[labelView, view]];
    return labelView;
}

- (void)addRowWithLabel:(NSString *)label view:(NSView *)view {
    [self addRowWithOptionalLabel:label view:view];
}

- (NSTextField *)addTextFieldWithLabel:(NSString *)label target:(id)target action:(SEL)action {
    NSTextField *field = [NSTextField textFieldWithString:@""];
    field.target = target;
    field.action = action;
    [self addRowWithOptionalLabel:label view:field];
    return field;
}

- (NSPopUpButton *)addPopUpButtonWithLabel:(NSString *)label titles:(NSArray<NSString *> *)titles target:(id)target action:(SEL)action {
    NSPopUpButton *popUpButton = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    [popUpButton addItemsWithTitles:titles];
    popUpButton.target = target;
    popUpButton.action = action;
    [popUpButton setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
    [self addRowWithOptionalLabel:label view:popUpButton];
    return popUpButton;
}

- (NSComboBox *)comboBoxWithValues:(NSArray<NSString *> *)values target:(id)target action:(SEL)action {
    NSComboBox *comboBox = [[PreferencesComboBox alloc] initWithFrame:NSZeroRect];
    comboBox.completes = NO;
    comboBox.numberOfVisibleItems = kVisibleComboBoxItems;
    [comboBox addItemsWithObjectValues:values];
    comboBox.target = target;
    comboBox.action = action;
    return comboBox;
}

- (NSComboBox *)addComboBoxWithLabel:(NSString *)label values:(NSArray<NSString *> *)values target:(id)target action:(SEL)action {
    NSComboBox *comboBox = [self comboBoxWithValues:values target:target action:action];
    NSTextField *labelView = [self addRowWithOptionalLabel:label view:comboBox];
    [self.comboBoxLabels setObject:labelView forKey:comboBox];
    return comboBox;
}

- (void)addDependentRowWithView:(NSView *)view {
    NSStackView *stackView = [NSStackView stackViewWithViews:@[view]];
    stackView.distribution = NSStackViewDistributionFill;
    stackView.alignment = NSLayoutAttributeFirstBaseline;
    stackView.edgeInsets = NSEdgeInsetsMake (0, kDependentIndent, 0, 0);
    [self addRowWithOptionalLabel:nil view:stackView];
}

- (NSComboBox *)addDependentComboBoxWithLabel:(NSString *)label values:(NSArray<NSString *> *)values target:(id)target action:(SEL)action {
    NSTextField *labelView = [NSTextField wrappingLabelWithString:label];
    labelView.selectable = NO;
    [labelView setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
    [labelView setContentCompressionResistancePriority:NSLayoutPriorityRequired forOrientation:NSLayoutConstraintOrientationVertical];
    [self addDependentRowWithView:labelView];

    NSComboBox *comboBox = [self comboBoxWithValues:values target:target action:action];
    [self addDependentRowWithView:comboBox];
    [self.comboBoxLabels setObject:labelView forKey:comboBox];
    return comboBox;
}

- (void)setComboBox:(NSComboBox *)comboBox enabled:(BOOL)enabled {
    comboBox.enabled = enabled;
    NSTextField *label = [self.comboBoxLabels objectForKey:comboBox];
    label.enabled = enabled;
    // (AppKit doesn't make a label grey by itself)
    label.textColor = enabled ? NSColor.labelColor : NSColor.tertiaryLabelColor;
}

- (NSTextField *)addSlider:(NSSlider *)slider label:(NSString *)label widestValues:(NSArray<NSString *> *)widestValues {
    NSTextField *valueLabel = [NSTextField labelWithString:@""];
    valueLabel.alignment = NSTextAlignmentRight;

    CGFloat width = 0;
    for (NSString *value in widestValues) {
        width = MAX (width, ceil ([NSTextField labelWithString:value].intrinsicContentSize.width));
    }
    [valueLabel.widthAnchor constraintEqualToConstant:width].active = YES;

    NSStackView *stackView = [NSStackView stackViewWithViews:@[slider, valueLabel]];
    stackView.alignment = NSLayoutAttributeFirstBaseline;
    stackView.spacing = kSliderValueSpacing;
    [self addRowWithOptionalLabel:label view:stackView];
    return valueLabel;
}

- (NSButton *)addCheckboxWithTitle:(NSString *)title target:(id)target action:(SEL)action {
    WrappingCheckbox *checkbox = [[WrappingCheckbox alloc] initWithTitle:title target:target action:action];
    [self addRowWithOptionalLabel:nil view:checkbox];
    return checkbox.button;
}

- (NSButton *)addDependentCheckboxWithTitle:(NSString *)title target:(id)target action:(SEL)action {
    WrappingCheckbox *checkbox = [[WrappingCheckbox alloc] initWithTitle:title target:target action:action];
    checkbox.edgeInsets = NSEdgeInsetsMake (0, kDependentIndent, 0, 0);
    [self addRowWithOptionalLabel:nil view:checkbox];
    return checkbox.button;
}

- (void)addWideView:(NSView *)view placement:(NSGridCellPlacement)placement {
    NSGridRow *row = [self addRowWithViews:@[view, NSGridCell.emptyContentView]];
    [row mergeCellsInRange:NSMakeRange (0, 2)];
    row.rowAlignment = NSGridRowAlignmentNone;
    [row cellAtIndex:0].xPlacement = placement;
}

- (void)addHeaderWithTitle:(NSString *)title {
    NSTextField *header = [NSTextField labelWithString:title];
    header.font = [NSFont boldSystemFontOfSize:NSFont.systemFontSize];
    [self addWideView:header placement:NSGridCellPlacementLeading];
}

- (void)addSeparator {
    NSBox *separator = [[NSBox alloc] initWithFrame:NSMakeRect (0, 0, 100, 1)];
    separator.boxType = NSBoxSeparator;
    [self addWideView:separator placement:NSGridCellPlacementFill];
}

@end
