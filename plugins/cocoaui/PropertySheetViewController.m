#import "Localization.h"
#import "PropertySheetViewController.h"
#import "PropertySheetContentView.h"
// FIXME: needed for referencing other object lists
//#import "ItemListViewController.h"
#include "parser.h"
#include "pluginsettings.h"
#import "BrowseButton.h"

static const CGFloat kDefaultLabelFixedWidth = 120;
static const CGFloat kGridMargin = 8;
static const CGFloat kGridRowSpacing = 8;
static const CGFloat kGridColumnSpacing = 8;
static const CGFloat kSliderValueFieldWidth = 100;

#pragma mark - PropertySheetViewController

@interface PropertySheetViewController ()

@property (nonatomic,readwrite) NSSize contentSize;
@property (nonatomic) NSMutableArray *bindings;
@property (nonatomic) settings_data_t settingsData;

@property (nonatomic) NSFont *fontLabel;
@property (nonatomic) NSFont *fontContent;

@property (nonatomic) NSArray<NSLayoutConstraint *> *clipViewConstraints;
@property (nonatomic) NSLayoutConstraint *emptyHeightConstraint;

@end

@implementation PropertySheetViewController

- (instancetype)initWithNibName:(NSNibName)nibNameOrNil bundle:(NSBundle *)nibBundleOrNil {
    self = [super initWithNibName:nibNameOrNil bundle:nibBundleOrNil];
    if (self) {
        [self initDefaults];
    }
    return self;
}

- (instancetype)initWithCoder:(NSCoder *)coder {
    self = [super initWithCoder:coder];
    if (self) {
        [self initDefaults];
    }
    return self;
}

- (void)initDefaults {
    _labelFontSize = [NSFont systemFontSize];
    _contentFontSize = [NSFont systemFontSize];
    _topMargin = 0;
    _autoAlignLabels = YES;
    _labelFixedWidth = kDefaultLabelFixedWidth;
    _sliderLabelWidth = 76;
    _unitSpacing = 8;
}

- (void)viewDidLoad {
    [super viewDidLoad];

    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(projectDataItemChanged:) name:@"ProjectDataItemChanged" object:nil];
}

- (void)dealloc {
    [[NSNotificationCenter defaultCenter] removeObserver:self];
    settings_data_free (&_settingsData);
}

- (void)projectDataItemChanged:(NSNotification *)notification {
    if ((notification.userInfo)[@"sender"] == self) {
        return;
    }
    id obj = notification.object;
    if (obj == self.item) {
        // reload properties
        [self reload];
    }
}

- (void)reload {
    for (int i = 0; i < _settingsData.nprops; i++) {
        // find binding with the same propname
        for (NSDictionary *binding in _bindings) {
            if (_settingsData.props[i].key
                && [binding[@"propname"] isEqualToString:@(_settingsData.props[i].key)]) {
                NSControl *ctl = binding[@"sender"];
                NSString *key = @(_settingsData.props[i].key);
                NSString *def = @(_settingsData.props[i].def);
                NSString *value = [self.dataSource propertySheet:self valueForKey:key def:def item:self.item];
                if ([ctl isKindOfClass:[NSPopUpButton class]]) {
                    NSPopUpButton *pb = (NSPopUpButton *)ctl;
                    // the value is the index of the item
                    NSInteger index = value.integerValue;
                    if (index >= 0 && index < pb.numberOfItems) {
                        [pb selectItemAtIndex:index];
                    }
                }
                else {
                    if (binding[@"isInteger"] && [binding[@"isInteger"] boolValue]) {
                        ctl.integerValue = value.integerValue;
                    }
                    else if (binding[@"isFloat"] && [binding[@"isFloat"] boolValue]) {
                        ctl.floatValue = value.floatValue;
                    }
                    else {
                        ctl.stringValue = value;
                    }
                }
            }
        }
    }
}

#pragma mark - Grid / Widget Builders

- (CGFloat)effectiveLabelWidth {
    return self.labelFixedWidth > 0 ? self.labelFixedWidth : kDefaultLabelFixedWidth;
}

- (NSUInteger)skipItemAtIndex:(NSUInteger)index {
    if (index >= (NSUInteger)_settingsData.nprops) {
        return index;
    }
    int type = _settingsData.props[index].type;
    if (type == PROP_HBOX || type == PROP_VBOX) {
        char token[MAX_TOKEN];
        const char *script = _settingsData.props[index].select_options;
        script = gettoken (script, token);
        if (!script) {
            return index + 1;
        }
        int nestedCount = atoi (token);
        NSUInteger i = index + 1;
        while (nestedCount-- > 0 && i < (NSUInteger)_settingsData.nprops) {
            i = [self skipItemAtIndex:i];
        }
        return i;
    }
    return index + 1;
}

- (BOOL)rangeHasLabelsFromIndex:(NSUInteger)index count:(NSUInteger)count {
    NSUInteger i = index;
    NSUInteger remaining = count;
    while (remaining-- && i < (NSUInteger)_settingsData.nprops) {
        int type = _settingsData.props[i].type;
        if (type == PROP_HBOX || type == PROP_VBOX) {
            i = [self skipItemAtIndex:i];
            continue;
        }
        if (type != PROP_LABEL && type != PROP_CHECKBOX && ![self isVerticalSliderAtIndex:i]) {
            return YES;
        }
        i++;
    }
    return NO;
}

- (NSGridView *)createGridViewWithTwoColumns:(BOOL)twoColumns {
    NSGridView *gridView = [NSGridView gridViewWithNumberOfColumns:twoColumns ? 2 : 1 rows:0];
    gridView.translatesAutoresizingMaskIntoConstraints = NO;
    gridView.rowSpacing = kGridRowSpacing;
    gridView.columnSpacing = twoColumns ? kGridColumnSpacing : 0;
    gridView.rowAlignment = twoColumns ? NSGridRowAlignmentFirstBaseline : NSGridRowAlignmentNone;
    gridView.yPlacement = NSGridCellPlacementCenter;
    [gridView setContentHuggingPriority:1 forOrientation:NSLayoutConstraintOrientationHorizontal];

    if (twoColumns) {
        [gridView columnAtIndex:0].xPlacement = NSGridCellPlacementTrailing;
        [gridView columnAtIndex:0].width = [self effectiveLabelWidth];
        [gridView columnAtIndex:1].xPlacement = NSGridCellPlacementFill;
    }
    else {
        [gridView columnAtIndex:0].xPlacement = NSGridCellPlacementFill;
    }
    return gridView;
}

- (NSTextField *)createWrappingLabelWithTitle:(NSString *)title fixedWidth:(CGFloat)fixedWidth {
    NSTextField *lbl = [NSTextField wrappingLabelWithString:title];
    lbl.selectable = NO;
    lbl.font = self.fontLabel;
    lbl.toolTip = title;
    lbl.alignment = fixedWidth > 0 ? NSTextAlignmentRight : NSTextAlignmentLeft;
    lbl.translatesAutoresizingMaskIntoConstraints = NO;
    if (fixedWidth > 0) {
        lbl.preferredMaxLayoutWidth = fixedWidth;
        [lbl.widthAnchor constraintEqualToConstant:fixedWidth].active = YES;
    }
    else {
        [lbl setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
    }
    [lbl setContentCompressionResistancePriority:NSLayoutPriorityRequired forOrientation:NSLayoutConstraintOrientationVertical];
    [lbl setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];
    return lbl;
}

- (BOOL)isVerticalSliderAtIndex:(NSUInteger)i {
    if (_settingsData.props[i].type != PROP_SLIDER) {
        return NO;
    }
    const char *opts = _settingsData.props[i].select_options;
    if (!opts) {
        return NO;
    }
    char token[MAX_TOKEN];
    const char *script = opts;
    while ((script = gettoken (script, token)) && strcmp (token, ";")) {
        if (!strcmp (token, "vert")) {
            return YES;
        }
    }
    return NO;
}

- (NSView *)createVerticalSliderViewForIndex:(NSUInteger)i noclip:(BOOL)noclip itemWidth:(int)itemWidth isReadonly:(BOOL)isReadonly {
    NSView *container = [NSView new];
    container.translatesAutoresizingMaskIntoConstraints = NO;
    if (noclip) {
        container.wantsLayer = YES;
        container.layer = [CALayer new];
        container.layer.masksToBounds = NO;
    }

    NSString *title = @(_(_settingsData.props[i].title));
    NSTextField *lbl = [NSTextField new];
    lbl.stringValue = title;
    lbl.bezeled = NO;
    lbl.drawsBackground = NO;
    lbl.editable = NO;
    lbl.selectable = NO;
    lbl.toolTip = title;
    lbl.cell.truncatesLastVisibleLine = YES;
    lbl.cell.scrollable = NO;
    lbl.cell.wraps = NO;
    lbl.cell.lineBreakMode = self.autoAlignLabels ? NSLineBreakByClipping : NSLineBreakByTruncatingTail;
    lbl.font = self.fontLabel;
    lbl.translatesAutoresizingMaskIntoConstraints = NO;
    [container addSubview:lbl];

    [lbl.topAnchor constraintEqualToAnchor:container.topAnchor constant:0].active = YES;
    [lbl.centerXAnchor constraintEqualToAnchor:container.centerXAnchor constant:0].active = YES;
    if (!noclip) {
        [lbl.leftAnchor constraintGreaterThanOrEqualToAnchor:container.leftAnchor constant:0].active = YES;
        [lbl.rightAnchor constraintLessThanOrEqualToAnchor:container.rightAnchor constant:0].active = YES;
    }

    NSString *propname = @(_settingsData.props[i].key);
    NSString *def = @(_settingsData.props[i].def);
    NSString *value = [self.dataSource propertySheet:self valueForKey:propname def:def item:self.item];

    NSSlider *slider = [NSSlider new];
    slider.vertical = YES;

    const char *opts = _settingsData.props[i].select_options;
    float min = 0, max = 1, step = 1;
    sscanf (opts, "%f,%f,%f", &min, &max, &step);

    if (min > max) {
        slider.minValue = max;
        slider.maxValue = min;
    }
    else {
        slider.minValue = min;
        slider.maxValue = max;
    }
    slider.continuous = YES;
    if (step == 1) {
        slider.intValue = value.intValue;
    }
    else {
        slider.floatValue = value.floatValue;
    }
    slider.target = self;
    slider.action = @selector(valueChanged:);
    slider.enabled = !isReadonly;
    slider.translatesAutoresizingMaskIntoConstraints = NO;
    [container addSubview:slider];

    NSTextField *valueedit = [NSTextField new];
    valueedit.bezeled = NO;
    valueedit.drawsBackground = NO;
    valueedit.editable = NO;
    valueedit.selectable = NO;
    valueedit.cell.truncatesLastVisibleLine = YES;
    valueedit.cell.scrollable = NO;
    valueedit.cell.wraps = NO;
    valueedit.font = self.fontLabel;
    valueedit.alignment = NSTextAlignmentCenter;

    NSNumberFormatter *f = [[NSNumberFormatter alloc] init];
    f.allowsFloats = YES;
    f.alwaysShowsDecimalSeparator = NO;
    f.numberStyle = NSNumberFormatterDecimalStyle;
    f.maximumFractionDigits = 2;
    valueedit.cell.formatter = f;
    valueedit.floatValue = value.floatValue;
    valueedit.delegate = self;
    valueedit.translatesAutoresizingMaskIntoConstraints = NO;
    [container addSubview:valueedit];

    [_bindings addObject:@{@"sender":slider,
                           @"propname":propname,
                           @"valueview":valueedit,
                           @"isInteger":@(step == 1),
                           @"isFloat":@(step != 1),
                           @"default":@(_settingsData.props[i].def)
    }];
    [_bindings addObject:@{@"sender":valueedit,
                           @"propname":propname,
                           @"valueview":slider,
                           @"isInteger":@(step == 1),
                           @"isFloat":@(step != 1),
                           @"default":@(_settingsData.props[i].def)
    }];

    [slider.topAnchor constraintEqualToAnchor:lbl.bottomAnchor constant:0].active = YES;
    [slider.centerXAnchor constraintEqualToAnchor:container.centerXAnchor constant:0].active = YES;
    if (!noclip) {
        [slider.leadingAnchor constraintGreaterThanOrEqualToAnchor:container.leadingAnchor constant:0].active = YES;
        [slider.trailingAnchor constraintLessThanOrEqualToAnchor:container.trailingAnchor constant:0].active = YES;
    }
    if (itemWidth >= 0) {
        [slider.widthAnchor constraintEqualToConstant:itemWidth].active = YES;
    }

    [valueedit.topAnchor constraintEqualToAnchor:slider.bottomAnchor constant:0].active = YES;
    if (noclip) {
        [valueedit.centerXAnchor constraintEqualToAnchor:container.centerXAnchor constant:0].active = YES;
    }
    else {
        [valueedit.leadingAnchor constraintEqualToAnchor:container.leadingAnchor constant:0].active = YES;
        [valueedit.trailingAnchor constraintEqualToAnchor:container.trailingAnchor constant:0].active = YES;
    }
    [valueedit.bottomAnchor constraintEqualToAnchor:container.bottomAnchor constant:0].active = YES;

    return container;
}

- (NSView *)createControlForPropertyIndex:(NSUInteger)i isReadonly:(BOOL)isReadonly {
    NSString *propname = @(_settingsData.props[i].key);
    NSString *def = @(_settingsData.props[i].def);
    NSString *value = [self.dataSource propertySheet:self valueForKey:propname def:def item:self.item];

    switch (_settingsData.props[i].type) {
    case PROP_ENTRY:
    case PROP_PASSWORD:
    case PROP_FILE:
    case PROP_DIR: {
        NSTextField *tf = _settingsData.props[i].type == PROP_PASSWORD ? [NSSecureTextField new] : [NSTextField new];
        tf.font = self.fontContent;
        tf.usesSingleLineMode = YES;
        tf.cell.scrollable = YES;
        tf.stringValue = value;
        tf.target = self;
        tf.delegate = self;
        tf.translatesAutoresizingMaskIntoConstraints = NO;
        [tf setContentCompressionResistancePriority:1 forOrientation:NSLayoutConstraintOrientationHorizontal];
        [tf setContentHuggingPriority:1 forOrientation:NSLayoutConstraintOrientationHorizontal];

        if (isReadonly) {
            tf.enabled = YES;
            tf.editable = NO;
            tf.selectable = YES;
        }

        [_bindings addObject:@{@"sender":tf,
                               @"propname":propname,
                               @"default":@(_settingsData.props[i].def)
        }];

        if (_settingsData.props[i].type == PROP_FILE || _settingsData.props[i].type == PROP_DIR) {
            BrowseButton *btn = [BrowseButton new];
            btn.isDir = _settingsData.props[i].type == PROP_DIR;
            btn.initialPath = value;
            btn.enabled = !isReadonly;
            btn.fileSelectedBlock = ^(NSString * _Nonnull path) {
                tf.stringValue = path;
                [self valueChanged:tf];
            };
            btn.translatesAutoresizingMaskIntoConstraints = NO;
            [btn setContentHuggingPriority:NSLayoutPriorityRequired forOrientation:NSLayoutConstraintOrientationHorizontal];
            [btn setContentCompressionResistancePriority:NSLayoutPriorityRequired forOrientation:NSLayoutConstraintOrientationHorizontal];

            NSStackView *rowStack = [NSStackView stackViewWithViews:@[tf, btn]];
            rowStack.orientation = NSUserInterfaceLayoutOrientationHorizontal;
            rowStack.distribution = NSStackViewDistributionFill;
            rowStack.alignment = NSLayoutAttributeCenterY;
            rowStack.spacing = 8;
            rowStack.translatesAutoresizingMaskIntoConstraints = NO;
            [rowStack setHuggingPriority:1 forOrientation:NSLayoutConstraintOrientationHorizontal];
            [rowStack setContentHuggingPriority:1 forOrientation:NSLayoutConstraintOrientationHorizontal];
            [btn.heightAnchor constraintEqualToAnchor:tf.heightAnchor].active = YES;
            return rowStack;
        }

        return tf;
    }
    case PROP_CHECKBOX: {
        NSButton *checkbox = [NSButton new];
        checkbox.buttonType = NSButtonTypeSwitch;
        checkbox.title = @(_(_settingsData.props[i].title));
        checkbox.state = value.intValue ? NSControlStateValueOn : NSControlStateValueOff;
        checkbox.font = self.fontContent;
        checkbox.target = self;
        checkbox.action = @selector(valueChanged:);
        checkbox.enabled = !isReadonly;
        checkbox.translatesAutoresizingMaskIntoConstraints = NO;
        [checkbox setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];

        [_bindings addObject:@{@"sender":checkbox,
                               @"propname":propname,
                               @"default":@(_settingsData.props[i].def)
        }];

        return checkbox;
    }
    case PROP_SLIDER: {
        NSSlider *slider = [NSSlider new];
        const char *opts = _settingsData.props[i].select_options;
        float min = 0, max = 1, step = 1;
        sscanf (opts, "%f,%f,%f", &min, &max, &step);

        if (min > max) {
            slider.minValue = max;
            slider.maxValue = min;
        }
        else {
            slider.minValue = min;
            slider.maxValue = max;
        }
        slider.continuous = YES;
        if (step == 1) {
            slider.intValue = value.intValue;
        }
        else {
            slider.floatValue = value.floatValue;
        }
        slider.target = self;
        slider.action = @selector(valueChanged:);
        slider.enabled = !isReadonly;
        slider.translatesAutoresizingMaskIntoConstraints = NO;
        [slider setContentHuggingPriority:1 forOrientation:NSLayoutConstraintOrientationHorizontal];
        [slider setContentCompressionResistancePriority:1 forOrientation:NSLayoutConstraintOrientationHorizontal];

        NSTextField *valueedit = [NSTextField new];
        valueedit.font = self.fontContent;
        valueedit.usesSingleLineMode = YES;
        valueedit.cell.scrollable = YES;
        valueedit.editable = !isReadonly;
        valueedit.selectable = YES;
        valueedit.floatValue = value.floatValue;
        valueedit.delegate = self;
        valueedit.translatesAutoresizingMaskIntoConstraints = NO;
        [valueedit.widthAnchor constraintEqualToConstant:kSliderValueFieldWidth].active = YES;
        [valueedit setContentHuggingPriority:NSLayoutPriorityRequired forOrientation:NSLayoutConstraintOrientationHorizontal];
        [valueedit setContentCompressionResistancePriority:NSLayoutPriorityRequired forOrientation:NSLayoutConstraintOrientationHorizontal];

        [_bindings addObject:@{@"sender":slider,
                               @"propname":propname,
                               @"valueview":valueedit,
                               @"isInteger":@(step == 1),
                               @"isFloat":@(step != 1),
                               @"default":@(_settingsData.props[i].def)
        }];

        [_bindings addObject:@{@"sender":valueedit,
                               @"propname":propname,
                               @"valueview":slider,
                               @"isInteger":@(step == 1),
                               @"isFloat":@(step != 1),
                               @"default":@(_settingsData.props[i].def)
        }];

        NSStackView *rowStack = [NSStackView stackViewWithViews:@[slider, valueedit]];
        rowStack.orientation = NSUserInterfaceLayoutOrientationHorizontal;
        rowStack.distribution = NSStackViewDistributionFill;
        rowStack.alignment = NSLayoutAttributeFirstBaseline;
        rowStack.spacing = 8;
        rowStack.translatesAutoresizingMaskIntoConstraints = NO;
        [rowStack setHuggingPriority:1 forOrientation:NSLayoutConstraintOrientationHorizontal];
        [rowStack setContentHuggingPriority:1 forOrientation:NSLayoutConstraintOrientationHorizontal];
        return rowStack;
    }
    case PROP_SELECT: {
        NSPopUpButton *popUpButton = [NSPopUpButton new];
        popUpButton.font = self.fontContent;

        char token[MAX_TOKEN];
        const char *script = _settingsData.props[i].select_options;
        int selectedIdx = value.intValue;

        while ((script = gettoken (script, token)) && strcmp (token, ";")) {
            // The value is the index of the item. NSPopUpButton's addItemWithTitle: would remove an earlier item with
            // the same title, which two translations can have.
            [popUpButton.menu addItemWithTitle:@(_(token)) action:nil keyEquivalent:@""];
            if (selectedIdx == popUpButton.numberOfItems - 1) {
                [popUpButton selectItemAtIndex:popUpButton.numberOfItems - 1];
            }
        }

        [_bindings addObject:@{@"sender":popUpButton,
                               @"propname":propname,
                               @"default":@(_settingsData.props[i].def)
        }];

        popUpButton.target = self;
        popUpButton.action = @selector(valueChanged:);
        popUpButton.enabled = !isReadonly;
        popUpButton.translatesAutoresizingMaskIntoConstraints = NO;
        [popUpButton setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
        [popUpButton setContentHuggingPriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
        return popUpButton;
    }
    case PROP_ITEMSELECT: {
        NSPopUpButton *popUpButton = [NSPopUpButton new];
        popUpButton.font = self.fontContent;

        [popUpButton addItemWithTitle:@""];

        // enumerateItemsOfType is optional and no data source implements it yet: without it the list stays empty.
        if ([self.dataSource respondsToSelector:@selector(propertySheet:enumerateItemsOfType:block:)]) {
            [self.dataSource propertySheet:self enumerateItemsOfType:@(_settingsData.props[i].itemlist_type) block:^BOOL(id item) {
                NSString *name = [self.dataSource propertySheet:self valueForKey:@"name" def:@"Undefined" item:item];
                [popUpButton addItemWithTitle:name];
                if ([value isEqualToString:name]) {
                    [popUpButton selectItemAtIndex:popUpButton.numberOfItems - 1];
                }
                return NO;
            }];
        }

        [_bindings addObject:@{@"sender":popUpButton,
                               @"propname":propname,
                               @"default":@(_settingsData.props[i].def)
        }];

        popUpButton.target = self;
        popUpButton.action = @selector(valueChanged:);
        popUpButton.enabled = !isReadonly;
        popUpButton.translatesAutoresizingMaskIntoConstraints = NO;
        [popUpButton setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
        [popUpButton setContentHuggingPriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
        return popUpButton;
    }
    default:
        return nil;
    }
}

- (NSUInteger)buildBoxViewAtIndex:(NSUInteger)index isReadonly:(BOOL)isReadonly outView:(NSView **)outView {
    char token[MAX_TOKEN];
    const char *script = _settingsData.props[index].select_options;

    script = gettoken (script, token);
    if (!script) {
        *outView = nil;
        return index + 1;
    }

    int nestedCount = atoi (token);

    int hmg = 0;
    int fill = 1;
    __unused int expand = 1;
    int border = 0;
    int spacing = 0;
    int width = -1;
    int height = -1;
    int noclip = 0;
    int itemwidth = -1;

    while ((script = gettoken (script, token)) && strcmp (token, ";")) {
        if (!strcmp (token, "hmg")) {
            hmg = 1;
        }
        else if (!strcmp (token, "fill")) {
            fill = 1;
        }
        else if (!strcmp (token, "expand")) {
            expand = 1;
        }
        else if (!strncmp (token, "border=", 7)) {
            border = atoi (token + 7);
        }
        else if (!strncmp (token, "spacing=", 8)) {
            spacing = atoi (token + 8);
        }
        else if (!strncmp (token, "width=", 6)) {
            width = atoi (token + 6);
        }
        else if (!strncmp (token, "height=", 7)) {
            height = atoi (token + 7);
        }
        else if (!strncmp (token, "noclip", 6)) {
            noclip = 1;
        }
        else if (!strncmp (token, "itemwidth=", 10)) {
            itemwidth = atoi (token + 10);
        }
    }

    NSView *boxView = nil;
    NSUInteger nextIndex = index + 1;

    if (_settingsData.props[index].type == PROP_VBOX) {
        BOOL hasLabels = [self rangeHasLabelsFromIndex:index + 1 count:nestedCount];
        NSGridView *nestedGrid = [self createGridViewWithTwoColumns:hasLabels];
        if (spacing > 0) {
            nestedGrid.rowSpacing = spacing;
        }
        nextIndex = [self addFieldsToGrid:nestedGrid fromIndex:index + 1 count:nestedCount isReadonly:isReadonly];

        if (border > 0) {
            NSView *wrapper = [NSView new];
            wrapper.translatesAutoresizingMaskIntoConstraints = NO;
            [wrapper addSubview:nestedGrid];
            [NSLayoutConstraint activateConstraints:@[
                [nestedGrid.leadingAnchor constraintEqualToAnchor:wrapper.leadingAnchor constant:border],
                [nestedGrid.trailingAnchor constraintEqualToAnchor:wrapper.trailingAnchor constant:-border],
                [nestedGrid.topAnchor constraintEqualToAnchor:wrapper.topAnchor constant:border],
                [nestedGrid.bottomAnchor constraintEqualToAnchor:wrapper.bottomAnchor constant:-border],
            ]];
            boxView = wrapper;
        }
        else {
            boxView = nestedGrid;
        }
    }
    else {
        NSStackView *sv = [NSStackView new];
        sv.orientation = NSUserInterfaceLayoutOrientationHorizontal;
        if (fill) {
            sv.distribution = hmg ? NSStackViewDistributionFillEqually : NSStackViewDistributionFill;
        }
        sv.spacing = spacing;
        CGFloat horizInset = noclip ? border + 8 : border;
        sv.edgeInsets = NSEdgeInsetsMake(border, horizInset, border, horizInset);
        sv.translatesAutoresizingMaskIntoConstraints = NO;

        nextIndex = [self addFieldsToStackView:sv fromIndex:index + 1 count:nestedCount noclip:noclip itemWidth:itemwidth isReadonly:isReadonly];
        boxView = sv;
    }

    if (height != -1) {
        [boxView.heightAnchor constraintGreaterThanOrEqualToConstant:height].active = YES;
    }
    if (width != -1) {
        NSLayoutConstraint *widthConstraint = [boxView.widthAnchor constraintGreaterThanOrEqualToConstant:width];
        widthConstraint.priority = NSLayoutPriorityDefaultHigh;
        widthConstraint.active = YES;
    }

    *outView = boxView;
    return nextIndex;
}

- (NSUInteger)addFieldsToStackView:(NSStackView *)stackView fromIndex:(NSUInteger)index count:(NSUInteger)count noclip:(BOOL)noclip itemWidth:(int)itemWidth isReadonly:(BOOL)isReadonly {
    NSUInteger i = index;
    NSUInteger remaining = count;

    while (remaining-- && i < (NSUInteger)_settingsData.nprops) {
        if (_settingsData.props[i].type == PROP_HBOX || _settingsData.props[i].type == PROP_VBOX) {
            NSView *nestedView = nil;
            i = [self buildBoxViewAtIndex:i isReadonly:isReadonly outView:&nestedView];
            if (nestedView) {
                [stackView addArrangedSubview:nestedView];
            }
            continue;
        }

        if ([self isVerticalSliderAtIndex:i]) {
            NSView *sliderView = [self createVerticalSliderViewForIndex:i noclip:noclip itemWidth:itemWidth isReadonly:isReadonly];
            [stackView addArrangedSubview:sliderView];
            i++;
            continue;
        }

        BOOL hasLabels = [self rangeHasLabelsFromIndex:i count:1];
        NSGridView *itemGrid = [self createGridViewWithTwoColumns:hasLabels];
        i = [self addFieldsToGrid:itemGrid fromIndex:i count:1 isReadonly:isReadonly];
        [stackView addArrangedSubview:itemGrid];
    }

    return i;
}

- (NSUInteger)addFieldsToGrid:(NSGridView *)gridView fromIndex:(NSUInteger)index count:(NSUInteger)count isReadonly:(BOOL)isReadonly {
    NSUInteger i = index;
    NSUInteger remaining = count;
    BOOL twoColumns = gridView.numberOfColumns == 2;

    while (remaining-- && i < (NSUInteger)_settingsData.nprops) {
        int type = _settingsData.props[i].type;

        if (type == PROP_HBOX || type == PROP_VBOX) {
            NSView *boxView = nil;
            i = [self buildBoxViewAtIndex:i isReadonly:isReadonly outView:&boxView];
            if (boxView) {
                NSGridRow *row = twoColumns
                    ? [gridView addRowWithViews:@[boxView, NSGridCell.emptyContentView]]
                    : [gridView addRowWithViews:@[boxView]];
                if (twoColumns) {
                    [row mergeCellsInRange:NSMakeRange(0, 2)];
                }
                row.rowAlignment = NSGridRowAlignmentNone;
                [row cellAtIndex:0].xPlacement = NSGridCellPlacementFill;
                [row cellAtIndex:0].yPlacement = NSGridCellPlacementFill;
            }
            continue;
        }

        if (type == PROP_LABEL) {
            NSString *title = @(_(_settingsData.props[i].title));
            NSTextField *lbl = [self createWrappingLabelWithTitle:title fixedWidth:0];
            switch (_settingsData.props[i].label_alignment) {
            case PROP_LABEL_ALIGN_LEFT:
                lbl.alignment = NSTextAlignmentLeft;
                break;
            case PROP_LABEL_ALIGN_RIGHT:
                lbl.alignment = NSTextAlignmentRight;
                break;
            default:
                lbl.alignment = NSTextAlignmentCenter;
                break;
            }
            NSGridRow *row = twoColumns
                ? [gridView addRowWithViews:@[lbl, NSGridCell.emptyContentView]]
                : [gridView addRowWithViews:@[lbl]];
            if (twoColumns) {
                [row mergeCellsInRange:NSMakeRange(0, 2)];
            }
            row.rowAlignment = NSGridRowAlignmentNone;
            [row cellAtIndex:0].xPlacement = NSGridCellPlacementFill;
            i++;
            continue;
        }

        if (type == PROP_CHECKBOX) {
            NSView *checkbox = [self createControlForPropertyIndex:i isReadonly:isReadonly];
            if (checkbox) {
                if (twoColumns) {
                    [gridView addRowWithViews:@[NSGridCell.emptyContentView, checkbox]];
                }
                else {
                    [gridView addRowWithViews:@[checkbox]];
                }
            }
            i++;
            continue;
        }

        if ([self isVerticalSliderAtIndex:i]) {
            NSView *sliderView = [self createVerticalSliderViewForIndex:i noclip:NO itemWidth:-1 isReadonly:isReadonly];
            NSGridRow *row = twoColumns
                ? [gridView addRowWithViews:@[sliderView, NSGridCell.emptyContentView]]
                : [gridView addRowWithViews:@[sliderView]];
            if (twoColumns) {
                [row mergeCellsInRange:NSMakeRange(0, 2)];
            }
            row.rowAlignment = NSGridRowAlignmentNone;
            [row cellAtIndex:0].xPlacement = NSGridCellPlacementCenter;
            i++;
            continue;
        }

        NSView *control = [self createControlForPropertyIndex:i isReadonly:isReadonly];
        if (control) {
            NSString *title = @(_(_settingsData.props[i].title));
            NSTextField *lbl = [self createWrappingLabelWithTitle:title fixedWidth:[self effectiveLabelWidth]];
            [gridView addRowWithViews:@[lbl, control]];
        }
        i++;
    }

    return i;
}

- (void)setDataSource:(NSObject<PropertySheetDataSource> *)dataSource {
    _dataSource = dataSource;

    self.contentView.translatesAutoresizingMaskIntoConstraints = NO;
    self.contentView.contentSize = NSZeroSize;

    _bindings = [NSMutableArray new];

    settings_data_free (&_settingsData);

    BOOL have_settings = YES;
    NSString *config = [dataSource propertySheet:self configForItem:self.item];
    BOOL isReadonly = NO;
    if ([dataSource respondsToSelector:@selector(propertySheet:itemIsReadonly:)]) {
        isReadonly = [dataSource propertySheet:self itemIsReadonly:self.item];
    }
    if (!config || settings_data_init (&_settingsData, config.UTF8String) < 0) {
        have_settings = NO;
    }

    NSView *view = self.contentView;
    while (view.subviews.count > 0) {
        [view.subviews.lastObject removeFromSuperview];
    }

    NSClipView *clipView = [view.superview isKindOfClass:NSClipView.class] ? (NSClipView *)view.superview : nil;
    if (clipView && !self.clipViewConstraints) {
        self.clipViewConstraints = @[
            [view.leadingAnchor constraintEqualToAnchor:clipView.leadingAnchor],
            [view.trailingAnchor constraintEqualToAnchor:clipView.trailingAnchor],
            [view.topAnchor constraintEqualToAnchor:clipView.topAnchor],
        ];
        [NSLayoutConstraint activateConstraints:self.clipViewConstraints];
    }

    if (self.emptyHeightConstraint) {
        self.emptyHeightConstraint.active = NO;
        self.emptyHeightConstraint = nil;
    }

    if (!have_settings) {
        NSTextField *lbl = [NSTextField new];
        lbl.stringValue = _(@"No properties available");
        lbl.alignment = NSTextAlignmentCenter;
        lbl.bezeled = NO;
        lbl.drawsBackground = NO;
        lbl.editable = NO;
        lbl.selectable = NO;
        lbl.translatesAutoresizingMaskIntoConstraints = NO;
        [view addSubview:lbl];
        [lbl.centerXAnchor constraintEqualToAnchor:view.centerXAnchor].active = YES;
        [lbl.centerYAnchor constraintEqualToAnchor:view.centerYAnchor].active = YES;
        if (clipView) {
            self.emptyHeightConstraint = [view.heightAnchor constraintEqualToAnchor:clipView.heightAnchor];
            self.emptyHeightConstraint.active = YES;
        }
        return;
    }

    self.fontLabel = [NSFont systemFontOfSize:_labelFontSize weight:NSFontWeightRegular];
    self.fontContent = [NSFont systemFontOfSize:_contentFontSize weight:NSFontWeightRegular];

    BOOL hasLabels = [self rangeHasLabelsFromIndex:0 count:self.settingsData.nprops];
    NSGridView *gridView = [self createGridViewWithTwoColumns:hasLabels];
    [self addFieldsToGrid:gridView fromIndex:0 count:self.settingsData.nprops isReadonly:isReadonly];

    CGFloat margin = kGridMargin;
    if (!clipView
        && self.settingsData.nprops > 0
        && (self.settingsData.props[0].type == PROP_HBOX || self.settingsData.props[0].type == PROP_VBOX)) {
        margin = 0;
    }

    [view addSubview:gridView];
    [NSLayoutConstraint activateConstraints:@[
        [gridView.leadingAnchor constraintEqualToAnchor:view.leadingAnchor constant:margin],
        [gridView.trailingAnchor constraintEqualToAnchor:view.trailingAnchor constant:-margin],
        [gridView.topAnchor constraintEqualToAnchor:view.topAnchor constant:margin + self.topMargin],
        [gridView.bottomAnchor constraintEqualToAnchor:view.bottomAnchor constant:-margin],
    ]];

    if (clipView) {
        [clipView scrollToPoint:NSZeroPoint];
        [clipView.enclosingScrollView reflectScrolledClipView:clipView];
    }
}

- (void)save {
    [self.dataSource propertySheetBeginChanges];
    for (NSDictionary *binding in _bindings) {
        if (binding[@"sender"] && binding[@"propname"]) {
            id sender = binding[@"sender"];
            NSString *value;
            if (binding[@"isInteger"] && [binding[@"isInteger"] boolValue]) {
                value = (@([sender integerValue])).stringValue;
            }
            else if (binding[@"isFloat"] && [binding[@"isFloat"] boolValue]) {
                value = (@([sender floatValue])).stringValue;
            }
            else if ([sender isKindOfClass:[NSPopUpButton class]]) {
                value = (@([sender indexOfSelectedItem])).stringValue;
            }
            else {
                value = [sender stringValue];
            }
            [self.dataSource propertySheet:self setValue:value forKey:binding[@"propname"] item:self.item];
        }
    }
    [self.dataSource propertySheetCommitChanges];
}

- (void)reset {
    for (NSDictionary *binding in _bindings) {
        if (binding[@"sender"] && binding[@"default"]) {
            NSControl *sender = binding[@"sender"];
            if ([sender isKindOfClass:[NSPopUpButton class]]) {
                [((NSPopUpButton *)sender) selectItemAtIndex:[binding[@"default"] intValue]];
            }
#if 0
            else if ([sender isKindOfClass:[ItemListViewController class]]) {
                // FIXME
            }
#endif
            else {
                sender.stringValue = binding[@"default"];
            }
        }
    }

    [self save];
}

- (void)controlTextDidEndEditing:(NSNotification *)obj {
    NSTextField *tf = obj.object;
    [self valueChanged:tf];
}

- (void)valueChanged:(id)sender {
    for (NSDictionary *binding in _bindings) {
        if (binding[@"sender"] == sender) {
            // synchronize dependent widgets, e.g. slider with its textfield
            if (binding[@"valueview"]) {
                if (binding[@"isInteger"] && [binding[@"isInteger"] boolValue]) {
                    ((NSControl *)binding[@"valueview"]).integerValue = [sender integerValue];
                }
                else if (binding[@"isFloat"] && [binding[@"isFloat"] boolValue]) {
                    ((NSControl *)binding[@"valueview"]).floatValue = [sender floatValue];
                }
                else {
                    ((NSControl *)binding[@"valueview"]).stringValue = [sender stringValue];
                }
            }

            // update config
            NSString *value;
            if (binding[@"isInteger"] && [binding[@"isInteger"] boolValue]) {
                value = (@([sender integerValue])).stringValue;
            }
            else if (binding[@"isFloat"] && [binding[@"isFloat"] boolValue]) {
                value = (@([sender floatValue])).stringValue;
            }
            else if ([sender isKindOfClass:[NSPopUpButton class]]) {
                NSUInteger idx = [sender indexOfSelectedItem];
                value = @(idx).stringValue;
            }
            else {
                value = [sender stringValue];
            }
            [self.dataSource propertySheet:self setValue:value forKey:binding[@"propname"] item:self.item];

            break;
        }
    }
}

@end
