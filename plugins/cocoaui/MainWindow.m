//
//  MainWindow.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 21/02/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import <objc/runtime.h>
#import "MainWindow.h"
#import "DesignModeEventHandler.h"
#import "DesignModeDeps.h"
#import "DdbVolumeBar.h"
#import "Localization.h"

#ifndef __APPLE__
// ApeKitten implements the method, but doesn't declare it
@interface NSWindow (MenuValidation)
- (BOOL)validateMenuItem:(NSMenuItem *)menuItem;
@end
#endif

@interface MainWindow()

@property (nonatomic) DesignModeEventHandler *designModeEventHandler;

@end


@implementation MainWindow

- (instancetype)initWithContentRect:(NSRect)contentRect styleMask:(NSWindowStyleMask)style backing:(NSBackingStoreType)backingStoreType defer:(BOOL)flag {
    self = [super initWithContentRect:contentRect styleMask:style backing:backingStoreType defer:flag];
    if (self) {
        _designModeEventHandler = [[DesignModeEventHandler alloc] initWithDeps:DesignModeDeps.sharedInstance];
    }
    return self;
}

- (void)awakeFromNib {
    _designModeEventHandler = [[DesignModeEventHandler alloc] initWithDeps:DesignModeDeps.sharedInstance];
}

- (void)sendEvent:(NSEvent *)event {
    if ([self.designModeEventHandler sendEvent:event]) {
        return;
    }

    if ([self toolbarContextMenuHandlerWithEvent:event]) {
        return;
    }

    [super sendEvent:event];
}

- (BOOL)toolbarContextMenuHandlerWithEvent:(NSEvent *)event {
    if (event.type != NSEventTypeRightMouseDown) {
        return NO;
    }

    NSView *windowView = self.contentView.superview;
    NSView *view = [self findHitViewWithMouseLocation:NSEvent.mouseLocation view:windowView];
    if ([view isKindOfClass:DdbVolumeBar.class]) {
        [view rightMouseDown:event];
        return YES;
    }

    return NO;
}

- (NSView *)findHitViewWithMouseLocation:(NSPoint)mouseLocation view:(NSView *)view {
    NSRect windowRect =  [view convertRect:view.bounds toView:nil];
    NSRect screenRect = [view.window convertRectToScreen:windowRect];

    if (!NSPointInRect(mouseLocation, screenRect)) {
        return nil;
    }

    for (NSView *subview in view.subviews) {
        NSView *hitView = [self findHitViewWithMouseLocation:mouseLocation view:subview];
        if ([hitView isKindOfClass:DdbVolumeBar.class]) {
            return hitView;
        }
    }

    return view;
}

#ifndef __APPLE__
// Formatted as a C string: stringWithFormat: does not take the bytes of %s as UTF-8 everywhere
static NSString *
titleWithName (const char *format, NSString *name) {
    char title[1024];
    snprintf (title, sizeof (title), format, name.UTF8String);
    return [NSString stringWithUTF8String:title] ?: name;
}

// ApeKitten sets the English titles of these items, depending on the state of the window
- (BOOL)validateMenuItem:(NSMenuItem *)menuItem {
    BOOL valid = [super validateMenuItem:menuItem];

    if (sel_isEqual (menuItem.action, @selector(toggleToolbarShown:))) {
        menuItem.title = self.toolbar.visible ? _(@"Hide Toolbar") : _(@"Show Toolbar");
    }
    else if (sel_isEqual (menuItem.action, @selector(toggleFullScreen:))) {
        // The window doesn't tell its state otherwise: look up the title it has set
        static NSString *const titles[] = { N_(@"Enter Full Screen"), N_(@"Exit Full Screen") };
        for (size_t i = 0; i < sizeof (titles) / sizeof (titles[0]); i++) {
            if ([menuItem.title isEqualToString:titles[i]]) {
                menuItem.title = _(titles[i]);
                break;
            }
        }
    }
    else if (sel_isEqual (menuItem.action, NSSelectorFromString (@"undo:"))) {
        NSString *name = self.undoManager.undoActionName;
        menuItem.title = name.length ? titleWithName (_("Undo %s"), name) : _(@"Undo");
    }
    else if (sel_isEqual (menuItem.action, NSSelectorFromString (@"redo:"))) {
        NSString *name = self.undoManager.redoActionName;
        menuItem.title = name.length ? titleWithName (_("Redo %s"), name) : _(@"Redo");
    }

    return valid;
}
#endif

@end
