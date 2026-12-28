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

#import "KeyboardShortcutConverter.h"
#import "Localization.h"

// macOS shows keys as symbols. They are not usual on Linux and Windows, and not in all fonts there: the keys have the
// names which are printed on the keyboards of the language.
#ifdef __APPLE__
#    define KEY_NAME(symbol, name) (symbol)
#else
#    define KEY_NAME(symbol, name) (name)
#endif

@implementation KeyboardShortcutConverter

+ (KeyboardShortcutConverter *)shared {
    static KeyboardShortcutConverter *instance;
    if (instance == nil) {
        instance = [KeyboardShortcutConverter new];
    }
    return instance;
}

- (NSString *)keyCombinationDisplayStringFromKeyEquivalent:(NSString *)keyEquivalent modifierMask:(NSEventModifierFlags)modifierMask {
    if (keyEquivalent == nil || [keyEquivalent isEqualToString:@""]) {
        return @"";
    }

    NSString *result = keyEquivalent.uppercaseString;

    unichar uc = [result characterAtIndex:0];

    if (uc == 0x7f || uc == 0x08) { // a recorded Backspace, and the one of a menu item
        result = KEY_NAME (@"⌫", C_("key", @"Backspace"));
    }
    else if (uc == 63272) {
        result = KEY_NAME (@"⌦", C_("key", @"Del"));
        modifierMask &= ~NSEventModifierFlagFunction;
    }
    else if (uc == 0x1b) {
        result = KEY_NAME (@"⎋", C_("key", @"Esc"));
    }
    else if (uc == 0x0d) {
        result = KEY_NAME (@"⏎", C_("key", @"Enter"));
    }
    else if (uc == 0x03) {
        result = KEY_NAME (@"⌤", C_("key", @"Keypad Enter"));
    }
    else if (uc == 63276) {
        result = KEY_NAME (@"⇞", C_("key", @"PgUp"));
        modifierMask &= ~NSEventModifierFlagFunction;
    }
    else if (uc == 63277) {
        result = KEY_NAME (@"⇟", C_("key", @"PgDn"));
        modifierMask &= ~NSEventModifierFlagFunction;
    }
    else if (uc == 63273) {
        result = KEY_NAME (@"⇱", C_("key", @"Home"));
        modifierMask &= ~NSEventModifierFlagFunction;
    }
    else if (uc == 63275) {
        result = KEY_NAME (@"⇲", C_("key", @"End"));
        modifierMask &= ~NSEventModifierFlagFunction;
    }
    else if (uc == 63232) {
        result = KEY_NAME (@"↑", C_("key", @"Up"));
        modifierMask &= ~NSEventModifierFlagFunction;
    }
    else if (uc == 63233) {
        result = KEY_NAME (@"↓", C_("key", @"Down"));
        modifierMask &= ~NSEventModifierFlagFunction;
    }
    else if (uc == 63234) {
        result = KEY_NAME (@"←", C_("key", @"Left"));
        modifierMask &= ~NSEventModifierFlagFunction;
    }
    else if (uc == 63235) {
        result = KEY_NAME (@"→", C_("key", @"Right"));
        modifierMask &= ~NSEventModifierFlagFunction;
    }
    else if (uc == 0x2327) {
        result = KEY_NAME (@"⌧", C_("key", @"Clear"));
    }
    else if (uc == 0x09) {
        result = KEY_NAME (@"⇥", C_("key", @"Tab"));
    }
    else if (uc == 0x19) { // backtab: Shift is among the modifiers
        result = KEY_NAME (@"⇤", C_("key", @"Tab"));
    }
    else if (uc == 0x2423 || uc == 0x20) {
        result = KEY_NAME (@"␣", C_("key", @"Space"));
    }
    else if (uc >= 63236 && uc <= 63270) { // F1 to F35
        result = [NSString stringWithFormat:@"F%d", uc-63235];
        modifierMask &= ~NSEventModifierFlagFunction;
    }

#ifndef __APPLE__
    if (uc == NSMenuFunctionKey) { // (keyboards of the Mac don't have it)
        result = C_("key", @"Menu");
        modifierMask &= ~NSEventModifierFlagFunction;
    }

    // The Mac modifier symbols are not in the fonts of most Linux and Windows systems, and the keys are Ctrl, Alt and
    // Super (the Windows key) there. These are the modifiers of a stored shortcut, where Command stands for Ctrl and
    // Control for Super (DdbPlatformKeys.h).
    NSString *prefix = @"";
    if (modifierMask & NSEventModifierFlagCommand) {
        prefix = [prefix stringByAppendingFormat:@"%@+", C_("key", @"Ctrl")];
    }
    if (modifierMask & NSEventModifierFlagOption) {
        prefix = [prefix stringByAppendingFormat:@"%@+", C_("key", @"Alt")];
    }
    if (modifierMask & NSEventModifierFlagShift) {
        prefix = [prefix stringByAppendingFormat:@"%@+", C_("key", @"Shift")];
    }
    if (modifierMask & NSEventModifierFlagControl) {
#ifdef _WIN32
        prefix = [prefix stringByAppendingFormat:@"%@+", C_("key", @"Win")];
#else
        prefix = [prefix stringByAppendingFormat:@"%@+", C_("key", @"Super")];
#endif
    }
    result = [prefix stringByAppendingString:result];
#else
    if (modifierMask & NSEventModifierFlagCommand) {
        result = [@"⌘" stringByAppendingString:result];
    }

    if (modifierMask & NSEventModifierFlagShift) {
        result = [@"⇧" stringByAppendingString:result];
    }

    if (modifierMask & NSEventModifierFlagOption) {
        result = [@"⌥" stringByAppendingString:result];
    }

    if (modifierMask & NSEventModifierFlagControl) {
        result = [@"⌃" stringByAppendingString:result];
    }

    if (modifierMask & NSEventModifierFlagFunction) {
        result = [@"🌐" stringByAppendingString:result];
    }
#endif

    return result;
}

- (NSString *)menuItemKeyEquivalentFromKeyEquivalent:(NSString *)keyEquivalent {
    if ([keyEquivalent isEqualToString:@"\x7f"]) {
        return @"\b";
    }
    return keyEquivalent;
}

- (NSString *)keyEquivalentFromTypedKey:(NSString *)key modifierMask:(NSEventModifierFlags *)modifierMask {
    // "ignoring modifiers" still applies Shift, so a letter arrives in uppercase:
    // store it in lowercase, with Shift kept as a modifier
    NSString *lowercaseKey = key.lowercaseString;
    if (lowercaseKey.length == 1 && ![lowercaseKey isEqualToString:key.uppercaseString]) {
        return lowercaseKey;
    }
    // A symbol typed with Shift, such as "!", is matched by AppKit without Shift, and with Control or Option only
    // without it. The other keys (space, Return, Tab, arrows, F-keys, keypad) need Shift to stay.
    // (Shortcuts which Linux and Windows stored with Shift before still work: ApeKitten matches "!" with it too.)
    if (!(*modifierMask & NSEventModifierFlagNumericPad)) {
        unichar uc = [key characterAtIndex:0];
        BOOL isFunctionKey = uc >= 0xf700 && uc <= 0xf8ff;
        if (uc > ' ' && uc != 0x7f && !isFunctionKey) {
            *modifierMask &= ~NSEventModifierFlagShift;
        }
    }
    return key;
}

- (NSString *)identityOfKeyEquivalent:(NSString *)keyEquivalent modifierMask:(NSEventModifierFlags)modifierMask {
    if (keyEquivalent.length == 0) {
        return nil;
    }
    NSString *key = keyEquivalent.lowercaseString;
    unichar uc = [key characterAtIndex:0];
    BOOL isFunctionKey = uc >= 0xf700 && uc <= 0xf8ff;

    switch (uc) {
    case 0x08: // a recorded Backspace, and the one of a menu item
        uc = 0x7f;
        break;
    case 0x19: // backtab: Shift is among the modifiers
        uc = 0x09;
        break;
    case 0x2423:
        uc = ' ';
        break;
    }

    // The keys which are not on all keyboards have the flag from some of them only
    if (isFunctionKey || uc == 0x03) {
        modifierMask &= ~NSEventModifierFlagFunction;
    }
    // See keyEquivalentFromTypedKey: a symbol can be stored with Shift and without it
    BOOL hasCase = ![key isEqualToString:keyEquivalent.uppercaseString];
    BOOL isDigit = uc >= '0' && uc <= '9';
    if (uc > ' ' && uc != 0x7f && !isFunctionKey && !hasCase && !isDigit) {
        modifierMask &= ~NSEventModifierFlagShift;
    }
    return [NSString stringWithFormat:@"%d %d", (int)[self ddbModifiersFromAppKitModifiers:modifierMask], (int)uc];
}

- (ddb_keyboard_shortcut_modifiers_t)ddbModifiersFromAppKitModifiers:(NSEventModifierFlags)modifierMask {
    ddb_keyboard_shortcut_modifiers_t result = 0;

    if (modifierMask & NSEventModifierFlagCommand) {
        result |= ddb_keyboard_shortcut_modifiers_super;
    }

    if (modifierMask & NSEventModifierFlagShift) {
        result |= ddb_keyboard_shortcut_modifiers_shift;
    }

    if (modifierMask & NSEventModifierFlagOption) {
        result |= ddb_keyboard_shortcut_modifiers_option;
    }

    if (modifierMask & NSEventModifierFlagControl) {
        result |= ddb_keyboard_shortcut_modifiers_control;
    }

    if (modifierMask & NSEventModifierFlagFunction) {
        result |= ddb_keyboard_shortcut_modifiers_fn;
    }

    return result;
}

- (NSEventModifierFlags)appKitModifiersFromDdbModifiers:(ddb_keyboard_shortcut_modifiers_t)modifiers {
    NSEventModifierFlags result = 0;

    if (modifiers & ddb_keyboard_shortcut_modifiers_super) {
        result |= NSEventModifierFlagCommand;
    }

    if (modifiers & ddb_keyboard_shortcut_modifiers_shift) {
        result |= NSEventModifierFlagShift;
    }

    if (modifiers & ddb_keyboard_shortcut_modifiers_option) {
        result |= NSEventModifierFlagOption;
    }

    if (modifiers & ddb_keyboard_shortcut_modifiers_control) {
        result |= NSEventModifierFlagControl;
    }

    if (modifiers & ddb_keyboard_shortcut_modifiers_fn) {
        result |= NSEventModifierFlagFunction;
    }

    return result;
}

@end
