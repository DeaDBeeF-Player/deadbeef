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
#import "keyboard_shortcuts.h"

@interface KeyboardShortcutConverter : NSObject

@property (class, nonatomic, readonly) KeyboardShortcutConverter *shared;

- (NSString *)keyCombinationDisplayStringFromKeyEquivalent:(NSString *)keyEquivalent modifierMask:(NSEventModifierFlags)modifierMask;
- (ddb_keyboard_shortcut_modifiers_t)ddbModifiersFromAppKitModifiers:(NSEventModifierFlags)modifierMask;
- (NSEventModifierFlags)appKitModifiersFromDdbModifiers:(ddb_keyboard_shortcut_modifiers_t)modifiers;

// The key equivalent of a menu item for a stored shortcut. A recorded Backspace is stored as the key press has it, U+007F,
// but AppKit matches that key only with an item which has U+0008 (NSBackspaceCharacter). Forward Delete is another key
// (NSDeleteFunctionKey) and stays as it is.
- (NSString *)menuItemKeyEquivalentFromKeyEquivalent:(NSString *)keyEquivalent;

// The key as shortcuts are stored, for the one of a key press (charactersIgnoringModifiers, a single character).
// Changes the modifiers of the key press to those to store with it.
- (NSString *)keyEquivalentFromTypedKey:(NSString *)key modifierMask:(NSEventModifierFlags *)modifierMask;

// A string which is the same for all ways to write the same shortcut, to compare them; nil if there is no key
- (NSString *)identityOfKeyEquivalent:(NSString *)keyEquivalent modifierMask:(NSEventModifierFlags)modifierMask;

@end
