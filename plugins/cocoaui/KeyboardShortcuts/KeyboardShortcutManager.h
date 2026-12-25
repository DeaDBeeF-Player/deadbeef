/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2024 Oleksiy Yakovenko and other contributors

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

#import <AppKit/AppKit.h>
#import "KeyboardShortcutActions.h"
#import "KeyboardShortcutViewItem.h"

/// The shortcuts are other ones, or are replaced: the pointers to them in view items which were created before are not
/// valid any more. Posted on the main thread, at once.
extern NSString *_Nonnull const KeyboardShortcutManagerDidChangeNotification;

/// The shortcuts of the main menu, and those of the actions which the user added. Main thread only.
@interface KeyboardShortcutManager : NSObject

@property (class,nonatomic,readonly,nonnull) KeyboardShortcutManager *shared;

@property (nonatomic, readonly, nonnull) KeyboardShortcutActions *actions;

/// The setting with the shortcuts. Tests keep it elsewhere.
@property (nonatomic, copy, nonnull) NSString *storedShortcuts;

- (nonnull instancetype)initWithActions:(nonnull KeyboardShortcutActions *)actions;

/// Reads the menu and the stored shortcuts, and gives the menu items their shortcuts
- (void)updateWithMenu:(nonnull NSMenu *)menu;

/// To be called when the items of plugins in the menu were replaced
- (void)pluginActionsDidChange;

- (nullable KeyboardShortcutViewItem *)createViewItems;

/// The action which the user added for this shortcut, or NULL. A menu item with the same shortcut goes before it.
/// The modifiers are those of the Mac (DdbPlatformKeys.h).
- (nullable ddb_keyboard_shortcut_t *)addedActionForKeyEquivalent:(nonnull NSString *)keyEquivalent modifierMask:(NSEventModifierFlags)modifierMask;

@end
