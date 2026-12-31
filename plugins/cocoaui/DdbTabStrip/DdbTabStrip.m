/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2015 Oleksiy Yakovenko and other contributors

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

#include <deadbeef/deadbeef.h>
#import "DdbPlatformKeys.h"
#import "DdbShared.h"
#import "DdbTabStrip.h"
#import "Localization.h"
#import "PlaylistCommands.h"
#import "PlaylistContextMenu.h"
#import "PlaylistDropHandler.h"
#import "TrackPropertiesWindowController.h"
#import "Weakify.h"

extern DB_functions_t *deadbeef;

static const int no_tab = -1;
static const NSPoint no_point = { .x = -100000, .y = -100000 };

static const int text_left_padding = 24;
static const int text_right_padding = 24;

static const int tab_overlap_size = 0;
static const int tabs_left_margin = 2;
static const int tab_vert_padding = 0;

static const int min_tab_size = 80;
static const int max_tab_size = 200;

static const int tab_close_btn_size = 12;

@interface DdbTabStrip () <TrackContextMenuDelegate,TrackPropertiesWindowControllerDelegate> {
    int _dragging;
    int _prepare;
    int _movepos;
    int _scroll_direction;
    NSPoint _dragpt;
    int _prev_x;
    int _tab_moved;
    int _pointedTab;
    NSTrackingArea *_trackingArea;
    NSPoint _lastMouseCoord;

    NSRect _closeTabButtonRect;
    BOOL _closeTabCapture;

    // The tab which the keys moved the focus frame to, and the playlist which was current then (both referenced).
    // NULL: the frame is on the current tab.
    ddb_playlist_t *_highlightedPlaylist;
    ddb_playlist_t *_highlightedWhileCurrent;

#ifdef __APPLE__
    NSMutableArray<NSAccessibilityElement *> *_accessibilityTabElements;
#endif
}

@property (nonatomic,readonly) NSColor *tabTextColor;
@property (nonatomic,nullable) NSDictionary *titleAttributes;
@property (nonatomic) BOOL isDarkMode;
@property (nonatomic) BOOL isKeyWindow;
@property (nonatomic,nullable) NSDictionary *titleAttributesSelected;
@property (nonatomic) NSColor *selectedTabBackgroundColor;
@property (nonatomic) NSColor *tabBackgroundColor;

@property (nonatomic) BOOL dragReallyBegan;

@property (nonatomic) int clickedTabIndex;
@property (nonatomic) BOOL needScroll;
@property (nonatomic) CGFloat scrollPos;
@property (nonatomic,readonly) int fullWidth;

@property (nonatomic) TrackPropertiesWindowController *trkProperties;

@property (nonatomic) NSTimer *pickDragTimer;
@property (nonatomic) int dropTabIndex;

@end

// The protocol by which the system asks where to open a context menu which the keyboard asks for
#ifdef __APPLE__
API_AVAILABLE(macos(15.0))
#endif
@interface DdbTabStrip (ContentSelection) <NSViewContentSelectionInfo>
@end

@implementation DdbTabStrip

- (void)dealloc {
    [self.trkProperties close];
    self.trkProperties = nil;
    [self resetHighlight];
    [NSNotificationCenter.defaultCenter removeObserver:self];
}

- (NSColor *)accentColor {
#ifdef MAC_OS_X_VERSION_10_14
    if (@available(macOS 10.14, *)) {
        return NSColor.controlAccentColor;
    }
    else
#endif
    {
        return NSColor.alternateSelectedControlColor;
    }
}

- (NSColor *)tabTextColor {
    NSColor *textColor = NSColor.controlTextColor;
    if (!self.isKeyWindow) {
        textColor = [textColor colorWithAlphaComponent:0.7];
    }
    return textColor;
}

- (void)updateDrawingConfiguration {
    NSString *osxMode = [NSUserDefaults.standardUserDefaults stringForKey:@"AppleInterfaceStyle"];
    BOOL isDarkMode = [osxMode isEqualToString:@"Dark"];

    if (isDarkMode == self.isDarkMode && self.window.isKeyWindow == self.isKeyWindow && self.titleAttributes) {
        return;
    }

    self.isDarkMode = isDarkMode;
    self.isKeyWindow = self.window.isKeyWindow;

    NSMutableParagraphStyle *textStyle = [NSParagraphStyle.defaultParagraphStyle mutableCopy];
    textStyle.alignment = NSTextAlignmentCenter;
    textStyle.lineBreakMode = NSLineBreakByTruncatingTail;

    NSFont *font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize weight:NSFontWeightSemibold];
    NSColor *textColor;
    // Increase contrast of accent color on light/dark background
    if (self.isDarkMode) {
        textColor = [self.accentColor blendedColorWithFraction:0.5 ofColor:NSColor.whiteColor];
    } else {
        textColor = [self.accentColor blendedColorWithFraction:0.2 ofColor:NSColor.blackColor];
    }

    self.titleAttributesSelected = @{
        NSParagraphStyleAttributeName: textStyle,
        NSFontAttributeName:font,
        NSForegroundColorAttributeName:textColor
    };

    textStyle = [[NSParagraphStyle defaultParagraphStyle] mutableCopy];
    textStyle.alignment = NSTextAlignmentCenter;
    textStyle.lineBreakMode = NSLineBreakByTruncatingTail;

    font = [NSFont systemFontOfSize:[NSFont smallSystemFontSize] weight:NSFontWeightMedium];
    textColor = self.tabTextColor;

    self.titleAttributes = @{
        NSParagraphStyleAttributeName: textStyle,
        NSFontAttributeName:font,
        NSForegroundColorAttributeName:textColor
    };

    self.selectedTabBackgroundColor = [
        [NSColor.windowBackgroundColor blendedColorWithFraction:(self.isDarkMode ? 0.15 : 0.55) ofColor:NSColor.whiteColor] colorWithAlphaComponent:(self.isKeyWindow ? 1 : 0.5)
    ];

    self.tabBackgroundColor = [
        [self backgroundColorWithPercentage:self.isDarkMode ? 0.05 : 0.1] colorWithAlphaComponent:self.isKeyWindow ? 1 : 0.5
    ];
}

- (NSColor *)backgroundColorWithPercentage:(CGFloat)percentage {
    NSColor *baseColor = NSColor.windowBackgroundColor;
    NSColor *blendColor = self.isDarkMode ? NSColor.whiteColor : NSColor.blackColor;
    return [baseColor blendedColorWithFraction:percentage ofColor:blendColor];
}

- (instancetype)initWithCoder:(NSCoder *)coder {
    self = [super initWithCoder:coder];
    if (!self) {
        return nil;
    }
    [self setup];
    return self;
}

- (id)initWithFrame:(NSRect)frame {
    self = [super initWithFrame:frame];
    if (!self) {
        return nil;
    }
    [self setup];
    return self;
}

- (void)setup {
    _dragging = no_tab;
    self.clickedTabIndex = no_tab;
    self.dropTabIndex = no_tab;
    self.autoresizesSubviews = NO;

    _lastMouseCoord = no_point;
    _pointedTab = no_tab;

    [self setupTrackingArea];

    [self scrollToTabInt:deadbeef->plt_get_curr_idx() redraw:NO];

    [self registerForDraggedTypes:@[ddbPlaylistItemsUTIType, ddbPlaylistDataUTIType, NSFilenamesPboardType]];

    [NSNotificationCenter.defaultCenter addObserver:self
                                           selector:@selector(windowDidBecomeKey:)
                                               name:NSWindowDidBecomeKeyNotification
                                             object:nil];
    [NSNotificationCenter.defaultCenter addObserver:self
                                           selector:@selector(windowDidBecomeKey:)
                                               name:NSWindowDidResignKeyNotification
                                             object:nil];
}

- (void)windowDidBecomeKey:(NSNotification *)notification {
    if (notification.object == self.window) {
        self.needsDisplay = YES;
    }
}

- (int)tabWidthForIndex:(int)tab {
    NSString *title = plt_get_title_wrapper (tab);
    NSSize sz = [title sizeWithAttributes:self.titleAttributesSelected];
    int w = (int)sz.width;
    w += text_left_padding + text_right_padding;
    if (w < min_tab_size) {
        w = min_tab_size;
    }
    else if (w > max_tab_size) {
        w = max_tab_size;
    }
    return w;
}

- (void)recalculateNeedScroll {
    BOOL origValue = self.needScroll;
    self.needScroll = NO;
    int cnt = deadbeef->plt_get_count ();
    int w = 0;
    NSRect a = self.bounds;
    for (int idx = 0; idx < cnt; idx++) {
        w += [self tabWidthForIndex:idx] - tab_overlap_size;
        if (w >= a.size.width) {
            self.needScroll = YES;
            break;
        }
    }
    w += tab_overlap_size + 3;
    if (w >= a.size.width) {
        self.needScroll = YES;
    }
    if (origValue != self.needScroll) {
        self.needsDisplay = YES;
    }
}

- (int)fullWidth {
    int fullwidth = 0;
    int cnt = deadbeef->plt_get_count ();
    for (int idx = 0; idx < cnt; idx++) {
        int tab_w = [self tabWidthForIndex:idx];
        if (idx == cnt-1) {
            tab_w += 3;
        }
        fullwidth += tab_w - tab_overlap_size;
    }
    fullwidth += tab_overlap_size;
    return fullwidth;
}

- (void)setScrollPos:(CGFloat)scrollPos {
    _scrollPos = MAX(0, MIN(self.fullWidth - NSWidth(self.bounds), scrollPos));
    [self focusRingChanged];
}

- (void)scrollToTabInt:(int)tab redraw:(BOOL)redraw {
    int w = tabs_left_margin;
    int cnt = deadbeef->plt_get_count ();
    NSSize a = self.bounds.size;
    int boundary = a.width + self.scrollPos;
    for (int idx = 0; idx < cnt; idx++) {
        int tab_w = [self tabWidthForIndex:idx];
        if (idx == cnt-1) {
            tab_w += 3;
        }
        if (idx == tab) {
            // (with the margin, so that the focus frame around the tab is not cut off)
            if (w - tabs_left_margin < self.scrollPos) {
                self.scrollPos = w - tabs_left_margin;
                if (redraw) {
                    self.needsDisplay = YES;
                }
            }
            else if (w + tab_w + tabs_left_margin >= boundary) {
                self.scrollPos = self.scrollPos + (w + tab_w + tabs_left_margin) - boundary;
                if (redraw) {
                    self.needsDisplay = YES;
                }
            }
            break;
        }
        w += tab_w - tab_overlap_size;
    }
}

- (void)adjustHScroll {
    if (deadbeef->plt_get_count () > 0) {
        self.scrollPos = _scrollPos;
    }
    [self mouseMovedHandler];
}

- (void)drawTab:(int)idx area:(NSRect)area selectedIdx:(int)selectedIdx {
    [NSGraphicsContext.currentContext saveGraphicsState];
    const NSRect tabRect = area;

    const BOOL selected = idx == selectedIdx;
    const BOOL highlighted = idx == _pointedTab;

    // Layer 1 - Tab background (pill-shaped), only for selected or highlighted.
    const NSRect bgRect = NSInsetRect(tabRect, 0, 2);
    if (selected) {
        NSColor *backgroundColor = self.selectedTabBackgroundColor;
        [backgroundColor set];

        CGFloat radius = NSHeight(bgRect) / 2;
        NSBezierPath *tab = [NSBezierPath bezierPathWithRoundedRect:bgRect xRadius:radius yRadius:radius];
        [tab fill];
    } else if (highlighted && (_dragging == no_tab || !self.dragReallyBegan)) {
        NSColor *backgroundColor = [self.selectedTabBackgroundColor colorWithAlphaComponent:0.5];
        [backgroundColor set];

        CGFloat radius = NSHeight(bgRect) / 2;
        NSBezierPath *tab = [NSBezierPath bezierPathWithRoundedRect:bgRect xRadius:radius yRadius:radius];
        [tab fill];
    }

    // Layer 2 - Tab divider to the right, skipping active and highlighted tab.
    NSBezierPath.defaultLineWidth = 1;
    if ((idx < selectedIdx - 1 || idx > selectedIdx) && (idx < _pointedTab - 1 || idx > _pointedTab)) {
        NSColor *clr = _hiddenVertLine.borderColor;
        [[clr colorWithAlphaComponent:0.25] set];
        NSBezierPath *line = [NSBezierPath bezierPath];
        [line moveToPoint:NSMakePoint(NSMaxX(tabRect) - 0.5, NSMinY(tabRect) + 5)];
        [line lineToPoint:NSMakePoint(NSMaxX(tabRect) - 0.5, NSMaxY(tabRect) - 5)];
        [line stroke];
    }

    // Drop target outline, while dragging something over the tab.
    if (idx == self.dropTabIndex) {
        const NSRect dropRect = NSInsetRect(bgRect, 1, 1);
        CGFloat radius = NSHeight(dropRect) / 2;
        NSBezierPath *outline = [NSBezierPath bezierPathWithRoundedRect:dropRect xRadius:radius yRadius:radius];
        outline.lineWidth = 2;
        [self.accentColor set];
        [outline stroke];
    }

    // Layer 3 - Tab title.
    NSDictionary *attrs = selected ? self.titleAttributesSelected : self.titleAttributes;

    NSString *tab_title = plt_get_title_wrapper (idx);

    NSSize size = [tab_title sizeWithAttributes:attrs];

    NSRect textRect = bgRect;
    // Inset by paddings
    textRect.origin.x += text_left_padding;
    textRect.size.width -= text_left_padding + text_right_padding;
    // Center vertically
    textRect.origin.y = NSMidY(bgRect) - size.height / 2;
    textRect.size.height = size.height;

    [tab_title drawInRect:textRect withAttributes:attrs];

    // Layer 4 - Close button
    if (highlighted && (_dragging == no_tab || !self.dragReallyBegan)) {
        const NSRect closeBgRect = [self tabCloseButtonRectForTabRect:bgRect];
        if (NSPointInRect(_lastMouseCoord, closeBgRect)) {
            NSBezierPath *path = [NSBezierPath bezierPathWithOvalInRect:closeBgRect];
            CGFloat alpha = _closeTabCapture ? 0.4 : 0.2 ;
            if (!self.isKeyWindow) {
                alpha *= 0.7;
            }

            NSColor *closeButtonBackgroundColor = [NSColor.controlTextColor colorWithAlphaComponent:alpha];

            [closeButtonBackgroundColor set];
            [path fill];
        }

        CGFloat closeRadius = closeBgRect.size.width / 2;
        NSRect closeRect = NSInsetRect(closeBgRect, closeRadius / 2, closeRadius / 2);

        [self.tabTextColor set];
        NSBezierPath.defaultLineWidth = 1;
        [NSBezierPath strokeLineFromPoint:NSMakePoint(NSMinX(closeRect), NSMinY(closeRect))
                                  toPoint:NSMakePoint(NSMaxX(closeRect), NSMaxY(closeRect))];
        [NSBezierPath strokeLineFromPoint:NSMakePoint(NSMinX(closeRect), NSMaxY(closeRect))
                                  toPoint:NSMakePoint(NSMaxX(closeRect), NSMinY(closeRect))];
    }

    [NSGraphicsContext.currentContext restoreGraphicsState];
}

- (NSRect)tabRectForXPos:(int)xPos width:(int)tabWidth height:(int)tabHeight {
    return NSMakeRect(xPos, tab_vert_padding, tabWidth, tabHeight);

}

- (void)drawRect:(NSRect)dirtyRect {
    [super drawRect:dirtyRect];

    [self updateDrawingConfiguration];

    const CGFloat bg_radius = NSHeight(self.bounds) / 2;
    NSBezierPath* bg = [NSBezierPath bezierPathWithRoundedRect:self.bounds xRadius:bg_radius yRadius:bg_radius];
    [bg setClip];

    [self.tabBackgroundColor set];
    [bg fill];

    int cnt = deadbeef->plt_get_count ();
    int hscroll = self.scrollPos;

    int x = -hscroll;
    int w = 0;
    int tab_selected = deadbeef->plt_get_curr_idx ();
    if (tab_selected == no_tab) {
        return;
    }

    int need_draw_moving = 0;
    int idx;
    int widths[cnt];
    for (idx = 0; idx < cnt; idx++) {
        widths[idx] = [self tabWidthForIndex:idx];
    }

    [NSGraphicsContext.currentContext saveGraphicsState];

    // draw selected
    // calc position for drawin selected tab
    x = -hscroll;
    for (idx = 0; idx < tab_selected && idx < cnt; idx++) {
        x += widths[idx] - tab_overlap_size;
    }
    x += tabs_left_margin;
    NSRect selectedTabRect;
    if (_dragging < 0 || _prepare || tab_selected != _dragging) {
        idx = tab_selected;
        w = widths[tab_selected];
        selectedTabRect = [self tabRectForXPos:x width:w height:self.bounds.size.height];
        [self drawTab:idx area:selectedTabRect selectedIdx:tab_selected];
    }
    else {
        need_draw_moving = 1;
    }
    if (need_draw_moving) {
        x = -hscroll + tabs_left_margin;
        for (idx = 0; idx < cnt; idx++) {
            w = widths[idx];
            if (idx == _dragging) {
                x = _movepos;
                if (x >= self.bounds.size.width) {
                    break;
                }
                if (w > 0) {
                    // ***** draw dragging tab here *****
                    selectedTabRect = [self tabRectForXPos:x width:w height:self.bounds.size.height];
                    [self drawTab:tab_selected area:selectedTabRect selectedIdx:tab_selected];

                    NSBezierPath *clipPath = [NSBezierPath bezierPath];

                    if (selectedTabRect.origin.x > 0) {
                        NSRect clipLeft = NSMakeRect(0, 0, selectedTabRect.origin.x, selectedTabRect.size.height);
                        [clipPath appendBezierPathWithRect:clipLeft];
                    }
                    int xx = selectedTabRect.origin.x+selectedTabRect.size.width;
                    NSRect clipRight = NSMakeRect(xx, 0, self.bounds.size.width - xx, selectedTabRect.size.height);
                    [clipPath appendBezierPathWithRect:clipRight];
                    [clipPath setClip];
                }
                int undercursor = [self tabUnderCursor:_lastMouseCoord];
                if (undercursor == _dragging) {
                    [self updatePointedTab:idx];
                }
                break;
            }
            x += w - tab_overlap_size;
        }
    }

    x = -hscroll + tabs_left_margin;

    // draw tabs on the left
    int c = tab_selected == no_tab ? cnt : tab_selected;
    for (idx = 0; idx < c; idx++) {
        w = widths[idx];
        NSRect area = [self tabRectForXPos:x width:w height:self.bounds.size.height];
        [self drawTab:idx area:area selectedIdx:tab_selected];
        x += w - tab_overlap_size;
    }
    // draw tabs on the right
    if (tab_selected != no_tab && tab_selected != cnt-1) {
        x = -hscroll + tabs_left_margin;
        for (idx = 0; idx < cnt; idx++) {
            x += widths[idx] - tab_overlap_size;
        }
        for (idx = cnt-1; idx > tab_selected; idx--) {
            w = widths[idx];
            x -= w - tab_overlap_size;
            NSRect area = [self tabRectForXPos:x width:w height:self.bounds.size.height];
            [self drawTab:idx area:area selectedIdx:tab_selected];
        }
    }

    [NSGraphicsContext.currentContext restoreGraphicsState];

#ifndef __APPLE__
    // macOS draws its own focus ring, see drawFocusRingMask
    if (self.window.firstResponder == self && self.window.isKeyWindow) {
        NSBezierPath *frame = [self highlightedTabPath];
        frame.lineWidth = 2;
        [self.accentColor set];
        [frame stroke];
    }
#endif
}

#pragma mark - Keyboard focus

/// The event which is being handled
- (NSEvent *)currentEvent {
    return NSApp.currentEvent;
}

- (BOOL)acceptsFirstResponder {
    // The keyboard gives the focus to the strip, a click never does: it stays where it is, in the track list for example
    switch (self.currentEvent.type) {
    case NSEventTypeLeftMouseDown:
    case NSEventTypeRightMouseDown:
    case NSEventTypeOtherMouseDown:
        return NO;
    default:
        return YES;
    }
}

#ifdef __APPLE__
- (BOOL)canBecomeKeyView {
    // A Tab stop only with "Keyboard navigation" in the system settings, as buttons are
    return NSApp.fullKeyboardAccessEnabled && [super canBecomeKeyView];
}
#endif

- (BOOL)becomeFirstResponder {
    if (![super becomeFirstResponder]) {
        return NO;
    }
    // The frame starts on the current tab
    [self resetHighlight];
    [self scrollToTab:deadbeef->plt_get_curr_idx ()];
    [self focusRingChanged];
    self.needsDisplay = YES;
    return YES;
}

- (BOOL)resignFirstResponder {
    [self resetHighlight];
    self.needsDisplay = YES;
    return [super resignFirstResponder];
}

- (void)resetHighlight {
    if (_highlightedPlaylist != NULL) {
        deadbeef->plt_unref (_highlightedPlaylist);
        _highlightedPlaylist = NULL;
    }
    if (_highlightedWhileCurrent != NULL) {
        deadbeef->plt_unref (_highlightedWhileCurrent);
        _highlightedWhileCurrent = NULL;
    }
}

/// The tab with the focus frame. It stays with its playlist when tabs are moved. It is the current one again when the
/// current playlist has changed or its own tab is closed.
- (int)highlightedTab {
    if (_highlightedPlaylist != NULL) {
        ddb_playlist_t *current = deadbeef->plt_get_curr ();
        if (current != NULL) {
            deadbeef->plt_unref (current);
        }
        int tab = deadbeef->plt_get_idx (_highlightedPlaylist);
        if (tab >= 0 && current == _highlightedWhileCurrent) {
            return tab;
        }
        [self resetHighlight];
    }
    return deadbeef->plt_get_curr_idx ();
}

/// Moves the focus frame, without switching the playlist
- (void)highlightTab:(int)tab {
    if (_dragging != no_tab) {
        return; // the mouse is moving a tab
    }
    if (tab >= 0 && tab < deadbeef->plt_get_count ()) {
        [self resetHighlight];
        if (tab != deadbeef->plt_get_curr_idx ()) {
            _highlightedPlaylist = deadbeef->plt_get_for_idx (tab);
            _highlightedWhileCurrent = deadbeef->plt_get_curr ();
        }
    }
    [self scrollToTab:self.highlightedTab];
    [self focusRingChanged];
    self.needsDisplay = YES;
    [self postAccessibilityFocusChange];
}

- (void)switchToHighlightedTab {
    if (_dragging != no_tab) {
        return; // the mouse is moving a tab
    }
    int tab = self.highlightedTab;
    if (tab < 0 || tab == deadbeef->plt_get_curr_idx ()) {
        return;
    }
    deadbeef->plt_set_curr_idx (tab);
    [self resetHighlight];
    [self scrollToTab:tab];
    [self focusRingChanged];
    self.needsDisplay = YES;
#ifdef __APPLE__
    NSArray *tabs = self.accessibilityChildren;
    if (tab < (int)tabs.count) {
        NSAccessibilityPostNotification (tabs[tab], NSAccessibilityValueChangedNotification);
    }
#endif
}

- (void)postAccessibilityFocusChange {
#ifdef __APPLE__
    if (self.window.firstResponder != self) {
        return;
    }
    int tab = self.highlightedTab;
    NSArray *tabs = self.accessibilityChildren;
    if (tab >= 0 && tab < (int)tabs.count) {
        NSAccessibilityPostNotification (tabs[tab], NSAccessibilityFocusedUIElementChangedNotification);
    }
#endif
}

- (NSRect)highlightedTabCapsuleRect {
    int highlighted = self.highlightedTab;
    if (highlighted < 0 || highlighted >= deadbeef->plt_get_count ()) {
        return NSZeroRect;
    }
    int x = tabs_left_margin - (int)self.scrollPos;
    for (int idx = 0; idx < highlighted; idx++) {
        x += [self tabWidthForIndex:idx] - tab_overlap_size;
    }
    if (_dragging == highlighted && !_prepare) {
        x = _movepos; // drawn where it is dragged to
    }
    NSRect rect = [self tabRectForXPos:x width:[self tabWidthForIndex:highlighted] height:self.bounds.size.height];
    return NSInsetRect(rect, 0, 2);
}

- (NSBezierPath *)highlightedTabPath {
    NSRect rect = self.highlightedTabCapsuleRect;
    CGFloat radius = NSHeight(rect) / 2;
    return [NSBezierPath bezierPathWithRoundedRect:rect xRadius:radius yRadius:radius];
}

- (NSRect)focusRingMaskBounds {
    return NSIntersectionRect(self.highlightedTabCapsuleRect, self.bounds);
}

- (void)drawFocusRingMask {
    [self.highlightedTabPath fill];
}

- (void)focusRingChanged {
#ifdef __APPLE__
    [self noteFocusRingMaskChanged];
#endif
}

- (void)keyDown:(NSEvent *)event {
    NSString *characters = event.charactersIgnoringModifiers;
    NSEventModifierFlags modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagShift);
    if (modifiers == 0 && characters.length == 1) {
        switch ([characters characterAtIndex:0]) {
        case NSLeftArrowFunctionKey:
            [self highlightTab:self.highlightedTab - 1];
            return;
        case NSRightArrowFunctionKey:
            [self highlightTab:self.highlightedTab + 1];
            return;
        case NSHomeFunctionKey:
            [self highlightTab:0];
            return;
        case NSEndFunctionKey:
            [self highlightTab:deadbeef->plt_get_count () - 1];
            return;
        case ' ':
            // As a segmented control: only Space switches, not Return
            [self switchToHighlightedTab];
            return;
        case NSF2FunctionKey:
            [self renameHighlightedPlaylist];
            return;
        }
    }
    // Everything else goes on: shortcuts and the context menu keys
    [super keyDown:event];
}

- (void)renameHighlightedPlaylist {
    int highlighted = self.highlightedTab;
    if (highlighted < 0) {
        return;
    }
    ddb_playlist_t *plt = deadbeef->plt_get_for_idx (highlighted);
    if (plt == NULL) {
        return;
    }
    [self scrollToTab:highlighted];
    weakify(self);
    [self.playlistCommands renamePlaylist:plt relativeToRect:self.focusRingMaskBounds ofView:self preferredEdge:NSRectEdgeMaxY completion:^{
        strongify(self);
        [self scrollToTab:self.highlightedTab];
    }];
    deadbeef->plt_unref (plt);
}

- (PlaylistCommands *)playlistCommands {
    return _playlistCommands ?: PlaylistCommands.sharedInstance;
}

/// Where the context menu opens which the keyboard asks for. menuForEvent: gets a right click in its middle.
- (NSRect)selectionAnchorRect {
    int highlighted = self.highlightedTab;
    if (highlighted < 0) {
        return NSRectFromCGRect(CGRectNull);
    }
    [self scrollToTab:highlighted];
    return self.focusRingMaskBounds;
}

#ifdef __APPLE__
#pragma mark - Accessibility

- (BOOL)isAccessibilityElement {
    return YES;
}

- (NSAccessibilityRole)accessibilityRole {
    return NSAccessibilityTabGroupRole;
}

- (NSString *)accessibilityLabel {
    return _(@"Playlists");
}

- (NSArray *)accessibilityChildren {
    if (_accessibilityTabElements == nil) {
        _accessibilityTabElements = [NSMutableArray new];
    }
    int cnt = deadbeef->plt_get_count ();
    while ((int)_accessibilityTabElements.count > cnt) {
        [_accessibilityTabElements removeLastObject];
    }
    while ((int)_accessibilityTabElements.count < cnt) {
        [_accessibilityTabElements addObject:[NSAccessibilityElement accessibilityElementWithRole:NSAccessibilityRadioButtonRole frame:NSZeroRect label:@"" parent:self]];
    }
    int current = deadbeef->plt_get_curr_idx ();
    int focused = self.window.firstResponder == self ? self.highlightedTab : no_tab;
    int x = tabs_left_margin - (int)self.scrollPos;
    for (int idx = 0; idx < cnt; idx++) {
        int width = [self tabWidthForIndex:idx];
        NSAccessibilityElement *element = _accessibilityTabElements[idx];
        element.accessibilityLabel = plt_get_title_wrapper (idx);
        // The current playlist is the selected tab, the focus is on the one with the frame
        element.accessibilityValue = @(idx == current);
        element.accessibilitySelected = idx == current;
        element.accessibilityFocused = idx == focused;
        element.accessibilityFrame = NSAccessibilityFrameInView(self, [self tabRectForXPos:x width:width height:self.bounds.size.height]);
        x += width - tab_overlap_size;
    }
    return _accessibilityTabElements;
}

- (NSArray *)accessibilityTabs {
    return self.accessibilityChildren;
}

- (id)accessibilityFocusedUIElement {
    int highlighted = self.window.firstResponder == self ? self.highlightedTab : no_tab;
    NSArray *tabs = self.accessibilityChildren;
    if (highlighted >= 0 && highlighted < (int)tabs.count) {
        return tabs[highlighted];
    }
    return self;
}
#endif

#pragma mark -

-(int)tabUnderCursor:(NSPoint)point {
    if (NSEqualPoints(point, no_point)) {
        return no_tab;
    }

    int x = point.x;

    int hscroll = self.scrollPos;

    int idx;
    int cnt = deadbeef->plt_get_count ();
    int fw = tabs_left_margin - hscroll;
    for (idx = 0; idx < cnt; idx++) {
        int w = [self tabWidthForIndex:idx];
        fw += w;
        fw -= tab_overlap_size;
        if (fw > x) {
            return idx;
        }
    }
    return no_tab;
}

-(void)scrollToTab:(int)tab {
    [self scrollToTabInt:tab redraw:YES];
}

-(void)scrollLeft {
    int tab = deadbeef->plt_get_curr_idx ();
    if (tab > 0) {
        tab--;
        deadbeef->plt_set_curr_idx (tab);
    }
    [self scrollToTab:tab];
}

-(void)scrollRight {
    int tab = deadbeef->plt_get_curr_idx ();
    if (tab < deadbeef->plt_get_count () - 1) {
        tab++;
        deadbeef->plt_set_curr_idx (tab);
    }
    [self scrollToTab:tab];
}

-(void)updatePointedTab:(int)tab {
    if (!_closeTabCapture) {
        _pointedTab = tab;
        self.needsDisplay = YES;
    }
    else if (_closeTabCapture) {
        self.needsDisplayInRect = _closeTabButtonRect;
    }
}

-(void)closePointedTab {
    if (_pointedTab != no_tab) {
        self.clickedTabIndex = _pointedTab;
        _pointedTab = no_tab;
        [self closePlaylist:self];
    }
}

-(void)scrollWheel:(NSEvent*)event {
    CGFloat newScroll;
    if (event.hasPreciseScrollingDeltas) {
        // Precision Scrolling - Apple Trackpad and Magic mouse.
        newScroll = self.scrollPos - (event.scrollingDeltaX + event.scrollingDeltaY);
    } else {
        // Non precision scrolling - discrete wheel scroolling mice.
        newScroll = self.scrollPos - (event.deltaX + event.deltaY) * 4;
    }
    self.scrollPos = newScroll;
    self.needsDisplay = YES;
}

-(NSRect)tabCloseButtonRectForTabRect:(NSRect)tabRect {
    NSSize size = NSMakeSize(tab_close_btn_size, tab_close_btn_size);
    CGFloat offset = (tabRect.size.height - size.height) / 2;
    NSPoint from = NSMakePoint(tabRect.origin.x + offset, tabRect.origin.y + offset);
    NSRect atRect;
    atRect.origin = from;
    atRect.size = size;
    return atRect;
}

- (BOOL)handleClickedTabCloseRect {
    int hscroll = self.scrollPos;
    int x = -hscroll + tabs_left_margin;
    int idx;
    for (idx = 0; idx < self.clickedTabIndex; idx++) {
        int width = [self tabWidthForIndex:idx];
        x += width - tab_overlap_size;
    }
    int w = [self tabWidthForIndex:_clickedTabIndex];

    NSRect tabRect = [self tabRectForXPos:x width:w height:self.bounds.size.height];

    NSRect atRect = [self tabCloseButtonRectForTabRect:tabRect];

    if (!NSPointInRect(_lastMouseCoord, atRect)) {
        return NO;
    }

    _closeTabButtonRect = atRect;
    _closeTabCapture = YES;
    self.needsDisplayInRect = atRect;
    return YES;
}

- (void)mouseDown:(NSEvent *)event {
    NSPoint coord = [self convertPoint:event.locationInWindow fromView:nil];
    _lastMouseCoord = coord;
    _clickedTabIndex = [self tabUnderCursor:coord];
    if (event.type == NSEventTypeLeftMouseDown) {

        if (_clickedTabIndex != no_tab) {
            if ([self handleClickedTabCloseRect]) {
                return;
            }
            deadbeef->plt_set_curr_idx (_clickedTabIndex);

            if (event.clickCount == 2) {
                ddb_playlist_t *plt = deadbeef->plt_get_curr ();
                int cur = deadbeef->plt_get_cursor (plt, PL_MAIN);
                deadbeef->plt_unref (plt);

                if (cur == -1) {
                    cur = 0;
                }
                deadbeef->sendmessage (DB_EV_PLAY_NUM, 0, cur, 0);
            }
        }
        else {
            if (event.clickCount == 2) {
                // new tab
                int playlist = cocoaui_add_new_playlist ();
                if (playlist != -1) {
                    deadbeef->plt_set_curr_idx (playlist);
                }
                return;
            }
            return;
        }

        // adjust scroll if clicked tab spans border
        if (self.needScroll) {
            [self scrollToTab:_clickedTabIndex];
        }

        int hscroll = self.scrollPos;
        int x = -hscroll + tabs_left_margin;
        int idx;
        for (idx = 0; idx < _clickedTabIndex; idx++) {
            int width = [self tabWidthForIndex:idx];
            x += width - tab_overlap_size;
        }

        _dragpt = coord;
        _dragpt.x -= x;
        _prepare = 1;
        _dragging = _clickedTabIndex;
        _prev_x = _dragpt.x;
        _tab_moved = 0;
        _movepos = coord.x - _dragpt.x;
        self.dragReallyBegan = NO;
    }
}

- (void)closePlaylist:(id)sender {
    ddb_playlist_t *plt = deadbeef->plt_get_for_idx (_clickedTabIndex);
    if (plt == NULL) {
        return;
    }
    weakify(self);
    [PlaylistCommands.sharedInstance removePlaylist:plt window:self.window completion:^{
        strongify(self);
        [self clickedPlaylistRemoved];
    }];
    deadbeef->plt_unref (plt);
}

- (void)clickedPlaylistRemoved {
    self.clickedTabIndex = no_tab;
    self.needsDisplay = YES; // NOTE: this was added to redraw after a context menu
}

- (NSMenu *)menuForEvent:(NSEvent *)theEvent {
    NSPoint coord = [self convertPoint:theEvent.locationInWindow fromView:nil];
    _clickedTabIndex = [self tabUnderCursor:coord];
    // (a menu which the keyboard asks for gets a right mouse down too, with the button number 0 on macOS)
    if (theEvent.type == NSEventTypeRightMouseDown
        || (theEvent.type == NSEventTypeLeftMouseDown
            && (theEvent.buttonNumber == 1
                || (DdbControlClickOpensContextMenu && theEvent.buttonNumber == 0 && (theEvent.modifierFlags & NSEventModifierFlagControl))))) {
        PlaylistContextMenu *menu = [[PlaylistContextMenu alloc] initWithView:self];
        menu.parentView = self;
        menu.clickPoint = coord;
        menu.delegate = self;
        weakify(self);
        menu.playlistRenamed = ^{
            strongify(self);
            [self scrollToTab:self.clickedTabIndex];
        };
        menu.playlistRemoved = ^{
            strongify(self);
            [self clickedPlaylistRemoved];
        };
        menu.autoenablesItems = YES;

        ddb_playlist_t *plt = deadbeef->plt_get_for_idx ((int)_clickedTabIndex);
        deadbeef->action_set_playlist (plt);
        [menu updateWithPlaylist:plt];
        if (plt) {
            deadbeef->plt_unref (plt);
        }
        return menu;
    }
    return nil;
}

-(void)otherMouseDown:(NSEvent *)event {
    if (self.window.attachedSheet != nil) {
        return;
    }

    NSPoint coord = [self convertPoint:event.locationInWindow fromView:nil];
    _clickedTabIndex = [self tabUnderCursor:coord];
    if (event.type == NSEventTypeOtherMouseDown) {
        if (_clickedTabIndex == no_tab) {
            // new tab
            int playlist = cocoaui_add_new_playlist ();
            if (playlist != -1) {
                deadbeef->plt_set_curr_idx (playlist);
            }
            return;
        }
        else if (deadbeef->conf_get_int ("cocoaui.mmb_delete_playlist", 1)) {
            if (_clickedTabIndex != no_tab) {
                [self closePlaylist:self];
            }
        }
    }
}

-(void)mouseUp:(NSEvent *)event
{
    if (event.type == NSEventTypeLeftMouseUp) {
        if (_prepare || _dragging >= 0) {
            int dragged = _dragging;
            _dragging = no_tab;
            _prepare = 0;
            [self focusRingChanged];
            if (dragged != no_tab) {
                [self updatePointedTab:dragged];
            }
            self.needsDisplay = YES;
        }
        if (_closeTabCapture) {
            _closeTabCapture = NO;
            if (NSPointInRect(_lastMouseCoord, _closeTabButtonRect)) {
                [self closePointedTab];
            }
            else {
                self.needsDisplayInRect = _closeTabButtonRect;
            }
        }
    }
}

- (void)setupTrackingArea {
    // setup tracking area covering entire view, for managing the tab close buttons and tooltips
    if (_trackingArea) {
        [self removeTrackingArea:_trackingArea];
        _trackingArea = nil;
    }

    _trackingArea = [[NSTrackingArea alloc] initWithRect:NSZeroRect options:NSTrackingInVisibleRect|NSTrackingMouseMoved|NSTrackingMouseEnteredAndExited|NSTrackingActiveAlways owner:self userInfo:nil];
    [self addTrackingArea:_trackingArea];
}

- (void)setFrame:(NSRect)frame {
    super.frame = frame;
    [self frameDidChange];
}

- (void)frameDidChange {
    [self recalculateNeedScroll];
    [self adjustHScroll];
    [self setupTrackingArea];
    [self focusRingChanged];
}

- (void)mouseDragged:(NSEvent *)event {
    NSPoint coord = [self convertPoint:event.locationInWindow fromView:nil];
    _lastMouseCoord = coord;

    if (_closeTabCapture) {
        self.needsDisplayInRect = _closeTabButtonRect;
        return;
    }

    if (([NSEvent pressedMouseButtons] & 1) && _prepare) {
        if (fabs (coord.x - _prev_x) > 3) {
            _prepare = 0;
        }
    }
    if (!_prepare && _dragging >= 0) {
        _movepos = coord.x - _dragpt.x;
        self.dragReallyBegan = YES;

        // find closest tab to the left
        int idx;
        int hscroll = self.scrollPos;
        int x = -hscroll + tabs_left_margin;
        int inspos = no_tab;
        int cnt = deadbeef->plt_get_count ();
        int dw = [self tabWidthForIndex:_dragging] - tab_overlap_size;
        for (idx = 0; idx < cnt; idx++) {
            int width = [self tabWidthForIndex:idx] - tab_overlap_size;

            if (idx < _dragging && _movepos <= x + width/2) {
                inspos = idx;
                break;
            }
            else if (idx > _dragging && _movepos > x + width/2 - dw) {
                inspos = idx;
            }

            x += width;
        }

        if (inspos >= 0 && inspos != _dragging) {
            deadbeef->plt_move (_dragging, inspos);
            _tab_moved = 1;
            _dragging = inspos;
            deadbeef->plt_set_curr_idx (_dragging);
            deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_POSITION, 0);
        }
        [self focusRingChanged];
        self.needsDisplay = YES;
    }
}

- (BOOL)mouseDownCanMoveWindow {
    return NO;
}

-(void)mouseMovedHandler {
    int tab = [self tabUnderCursor:_lastMouseCoord];
    if (tab >= 0) {
        NSString *s = plt_get_title_wrapper (tab);

        int width = [self tabWidthForIndex:tab];
        width += text_left_padding + text_right_padding;
        if (width > max_tab_size) {
            self.toolTip = s;
        }
        else {
            self.toolTip = nil;
        }
    }
    else {
        self.toolTip = nil;
    }

    [self updatePointedTab:tab];
}

-(void)mouseMoved:(NSEvent *)event {
    _lastMouseCoord = [self convertPoint:event.locationInWindow fromView:nil];
    [self mouseMovedHandler];
}

-(void)mouseExited:(NSEvent *)event {
    _lastMouseCoord = no_point;
    if (_pointedTab != no_tab) {
        [self updatePointedTab:no_tab];
        self.needsDisplay = YES;
    }
}

- (BOOL)wantsPeriodicDraggingUpdates {
    // we only want to be informed of dnd drag updates when mouse moves
    return NO;
}

- (NSDragOperation)draggingEntered:(id<NSDraggingInfo>)sender {
    return [self draggingUpdated:sender];
}

- (NSDragOperation)draggingUpdated:(id<NSDraggingInfo>)sender {
    [self.pickDragTimer invalidate];

    NSPoint coord = sender.draggingLocation;
    coord = [self convertPoint:coord fromView:nil];
    weakify(self);
    self.pickDragTimer = [NSTimer scheduledTimerWithTimeInterval:0.5 repeats:NO block:^(NSTimer * _Nonnull timer) {
        strongify(self);
        if (self == nil) {
            return;
        }
        int tabUnderCursor = [self tabUnderCursor:coord];
        if (tabUnderCursor != no_tab) {
            deadbeef->plt_set_curr_idx (tabUnderCursor);
        }
        self.pickDragTimer = nil;
    }];

    NSDragOperation operation = NSDragOperationNone;
    int tab = [self tabUnderCursor:coord];
    if (tab != no_tab) {
        operation = [PlaylistDropHandler.sharedInstance appendOperationForDraggingInfo:sender];
    }
    [self updateDropTab:operation != NSDragOperationNone ? tab : no_tab];

    return operation;
}

- (void)draggingExited:(id<NSDraggingInfo>)sender {
    [self endDragTracking];
}

- (void)draggingEnded:(id<NSDraggingInfo>)sender {
    [self endDragTracking];
}

- (BOOL)performDragOperation:(id<NSDraggingInfo>)sender {
    [self endDragTracking];

    int tab = [self tabUnderCursor:[self convertPoint:sender.draggingLocation fromView:nil]];
    if (tab == no_tab) {
        return NO;
    }

    ddb_playlist_t *plt = deadbeef->plt_get_for_idx (tab);
    if (plt == NULL) {
        return NO;
    }
    BOOL result = [PlaylistDropHandler.sharedInstance appendDraggingInfo:sender toPlaylist:plt];
    deadbeef->plt_unref (plt);
    return result;
}

- (void)endDragTracking {
    [self.pickDragTimer invalidate];
    self.pickDragTimer = nil;
    [self updateDropTab:no_tab];
}

- (void)updateDropTab:(int)tab {
    if (self.dropTabIndex != tab) {
        self.dropTabIndex = tab;
        self.needsDisplay = YES;
    }
}

- (int)widgetMessage:(uint32_t)_id ctx:(uintptr_t)ctx p1:(uint32_t)p1 p2:(uint32_t)p2 {
    // redraw if playlist switches, recalculate tabs when title changes
    if (_id == DB_EV_PLAYLISTSWITCHED || _id == DB_EV_PLAYLISTCHANGED) {
        weakify(self);
        dispatch_async(dispatch_get_main_queue(), ^{
            strongify(self);
            switch (_id) {
            case DB_EV_PLAYLISTSWITCHED:
                [self frameDidChange];
                [self scrollToTab:self.highlightedTab];
                self.needsDisplay = YES;
                [self postAccessibilityFocusChange];
                break;
            case DB_EV_PLAYLISTCHANGED:
                // (the frame leaves a closed tab for the current one, which may be out of sight)
                if (p1 == DDB_PLAYLIST_CHANGE_DELETED && self.window.firstResponder == self) {
                    [self scrollToTab:self.highlightedTab];
                    [self postAccessibilityFocusChange];
                }
                [self focusRingChanged];
                self.needsDisplay = YES;
                break;
            }
        });
    }
    return 0;
}

- (int)clickedTab {
    return _clickedTabIndex;
}

#pragma mark - TrackContextMenuDelegate


- (void)trackContextMenuDidDeleteFiles:(nonnull TrackContextMenu *)trackContextMenu cancelled:(BOOL)cancelled {
}

- (void)trackContextMenuDidReloadMetadata:(nonnull TrackContextMenu *)trackContextMenu {
    // (the playlist of the menu may be another one than the current)
    deadbeef->pl_save_all ();
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
}

- (void)trackContextMenuShowTrackProperties:(nonnull TrackContextMenu *)trackContextMenu {
    if (!self.trkProperties) {
        self.trkProperties = [TrackPropertiesWindowController new];
        self.trkProperties.delegate = self;
    }
    ddb_playlist_t *plt = deadbeef->plt_get_for_idx ((int)self.clickedTabIndex);
    [self.trkProperties setPlaylist:plt context:DDB_ACTION_CTX_PLAYLIST];
    deadbeef->plt_unref (plt);
    [self.trkProperties showWindow:self];
}

#pragma mark - TrackPropertiesWindowControllerDelegate

- (void)trackPropertiesWindowControllerDidUpdateTracks:(TrackPropertiesWindowController *)windowController {
}

@end
