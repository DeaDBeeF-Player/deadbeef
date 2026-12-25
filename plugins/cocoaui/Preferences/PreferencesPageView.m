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
#import "PreferencesPageView.h"

static const CGFloat kPageWidth = 520;
static const CGFloat kPageMargin = 20;
static const CGFloat kViewBelowSpacing = 4;
static const CGFloat kTabTopMargin = 10;
static const CGFloat kTabBottomMargin = 14;

@interface PreferencesPageView ()

@property (nonatomic) PreferencesFormView *form;
@property (nonatomic, readwrite, nullable) NSTabView *tabView;
@property (nonatomic) CGFloat heightBelowForm;

@end

@implementation PreferencesPageView

- (instancetype)initWithForm:(PreferencesFormView *)form {
    self = [super initWithFrame:NSMakeRect (0, 0, kPageWidth, kPageWidth)];
    if (!self) {
        return nil;
    }

    _form = form;
    [self addFormToView:self topMargin:kPageMargin];
    return self;
}

- (instancetype)initWithForm:(PreferencesFormView *)form viewBelow:(NSView *)viewBelow {
    self = [self initWithForm:form];
    if (!self) {
        return nil;
    }

    CGFloat height = viewBelow.frame.size.height;
    _heightBelowForm = kViewBelowSpacing + height;

    viewBelow.translatesAutoresizingMaskIntoConstraints = NO;
    [self addSubview:viewBelow];
    [NSLayoutConstraint activateConstraints:@[
        [viewBelow.topAnchor constraintEqualToAnchor:form.bottomAnchor constant:kViewBelowSpacing],
        [viewBelow.leadingAnchor constraintEqualToAnchor:form.leadingAnchor],
        [viewBelow.trailingAnchor constraintEqualToAnchor:form.trailingAnchor],
        [viewBelow.heightAnchor constraintEqualToConstant:height],
    ]];
    return self;
}

- (instancetype)initWithForm:(PreferencesFormView *)form tabLabel:(NSString *)tabLabel {
    self = [super initWithFrame:NSMakeRect (0, 0, kPageWidth, kPageWidth)];
    if (!self) {
        return nil;
    }

    _form = form;

    NSTabView *tabView = [[NSTabView alloc] initWithFrame:NSZeroRect];
    tabView.translatesAutoresizingMaskIntoConstraints = NO;
    [self addSubview:tabView];
    _tabView = tabView;

    NSView *formTabView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, kPageWidth, kPageWidth)];
    [self addFormToView:formTabView topMargin:kTabTopMargin];

    NSTabViewItem *formTab = [[NSTabViewItem alloc] initWithIdentifier:@"Form"];
    formTab.label = tabLabel;
    formTab.view = formTabView;
    [tabView addTabViewItem:formTab];

    [NSLayoutConstraint activateConstraints:@[
        [tabView.topAnchor constraintEqualToAnchor:self.topAnchor constant:kPageMargin],
        [tabView.leadingAnchor constraintEqualToAnchor:self.leadingAnchor constant:kPageMargin],
        [tabView.trailingAnchor constraintEqualToAnchor:self.trailingAnchor constant:-kPageMargin],
        [tabView.bottomAnchor constraintEqualToAnchor:self.bottomAnchor constant:-kPageMargin],
    ]];
    return self;
}

- (void)addFormToView:(NSView *)view topMargin:(CGFloat)topMargin {
    [view addSubview:self.form];
    [NSLayoutConstraint activateConstraints:@[
        [self.form.topAnchor constraintEqualToAnchor:view.topAnchor constant:topMargin],
        [self.form.leadingAnchor constraintEqualToAnchor:view.leadingAnchor constant:kPageMargin],
        [self.form.trailingAnchor constraintEqualToAnchor:view.trailingAnchor constant:-kPageMargin],
    ]];
}

/// The window would become wider when a tab is selected which needs more room than the form
- (CGFloat)widthForOtherTabs {
    CGFloat width = 0;
    for (NSTabViewItem *item in self.tabView.tabViewItems) {
        if (item.view != self.form.superview) {
            width = MAX (width, item.view.fittingSize.width);
        }
    }
    return width + self.frame.size.width - self.tabView.contentRect.size.width;
}

- (void)sizeToFitWidth:(CGFloat)width {
    if (self.tabView != nil) {
        [self layoutSubtreeIfNeeded];
        width = MAX (width, ceil ([self widthForOtherTabs]));
    }
    self.frameSize = NSMakeSize (width, self.frame.size.height);
    [self layoutSubtreeIfNeeded];

    NSSize formArea = self.bounds.size;
    CGFloat margins = 2 * kPageMargin + self.heightBelowForm;
    if (self.tabView != nil) {
        // The view of a tab which is not selected still has its old size
        formArea = self.tabView.contentRect.size;
        margins = kTabTopMargin + kTabBottomMargin;
        self.form.superview.frameSize = formArea;
        [self.form.superview layoutSubtreeIfNeeded];
    }

    CGFloat extraHeight = formArea.height - margins - self.form.frame.size.height;
    self.frameSize = NSMakeSize (width, ceil (self.frame.size.height - extraHeight));
    [self layoutSubtreeIfNeeded];
}

@end
