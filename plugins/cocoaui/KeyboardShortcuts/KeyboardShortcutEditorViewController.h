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

#import <Cocoa/Cocoa.h>
#import "KeyboardShortcutActions.h"
#import "KeyboardShortcutViewItem.h"

/// Posts KeyboardShortcutManagerDidChangeNotification after each change
@protocol KeyboardShortcutModelProtocol
- (nullable KeyboardShortcutViewItem *)createViewItems;
- (void)updateShortcut:(nonnull ddb_keyboard_shortcut_t *)shortcut keyCharacter:(nonnull NSString *)keyCharacter modifiers:(NSEventModifierFlags)modifiers;
/// The other menu items and actions with the same shortcut, as pointers to ddb_keyboard_shortcut_t
- (nonnull NSArray<NSValue *> *)shortcutsInConflictWithShortcut:(nonnull ddb_keyboard_shortcut_t *)shortcut;
/// Gives the menu items their default shortcuts. The added actions stay as they are.
- (void)resetAllShortcutsToDefaults;

/// The actions which are neither in the menu nor added
- (nonnull NSArray<KeyboardShortcutActionGroup *> *)actionsToAdd;
/// Returns the identifier of the view item
- (nonnull NSString *)addAction:(nonnull KeyboardShortcutAction *)action context:(ddb_action_context_t)context;
- (void)removeAddedAction:(nonnull ddb_keyboard_shortcut_t *)shortcut;
@end

@interface KeyboardShortcutEditorViewController : NSViewController

@property (nonatomic, nullable) id<KeyboardShortcutModelProtocol> model;

- (void)updateWithViewItem:(nonnull KeyboardShortcutViewItem *)viewItem;

@end
