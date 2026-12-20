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

#import "KeyboardShortcutTextField.h"
#import "KeyboardShortcutConverter.h"
#import "Weakify.h"

@interface KeyboardShortcutTextField()
@property (nonatomic) id eventMonitor;
@property (nonatomic, readwrite) NSString *key;
@property (nonatomic, readwrite) NSEventModifierFlags modifierFlags;
@end

@implementation KeyboardShortcutTextField

@dynamic delegate;

- (void)dealloc
{
    if (self.eventMonitor != nil) {
        [NSEvent removeMonitor:self.eventMonitor];
    }
}

- (nullable NSEvent *)handleKeyDownEvent:(nonnull NSEvent *)event {
    NSString *key = event.charactersIgnoringModifiers;
    NSEventModifierFlags modifierFlags = event.modifierFlags;
    if (key.length != 1) {
        self.stringValue = @"";
        return nil;
    }
    // "ignoring modifiers" still applies Shift, so a letter arrives in uppercase:
    // store it in lowercase, with Shift kept as a modifier
    NSString *lowercaseKey = key.lowercaseString;
    if (lowercaseKey.length == 1 && ![lowercaseKey isEqualToString:key.uppercaseString]) {
        key = lowercaseKey;
    }
#ifdef __APPLE__
    // A symbol typed with Shift, such as "!", is matched by AppKit without Shift, and with Control or Option only
    // without it. The other keys (space, Return, Tab, arrows, F-keys, keypad) need Shift to stay.
    // ApeKitten compares the modifiers exactly, so it needs Shift for the symbols too.
    else if (!(modifierFlags & NSEventModifierFlagNumericPad)) {
        unichar uc = [key characterAtIndex:0];
        BOOL isFunctionKey = uc >= 0xf700 && uc <= 0xf8ff;
        if (uc > ' ' && uc != 0x7f && !isFunctionKey) {
            modifierFlags &= ~NSEventModifierFlagShift;
        }
    }
#endif
#ifndef __APPLE__
    // An event carries Ctrl as Control and Super as Command; a key equivalent has them the other way round
    NSEventModifierFlags swapped = modifierFlags & ~(NSEventModifierFlagControl | NSEventModifierFlagCommand);
    if (modifierFlags & NSEventModifierFlagControl) {
        swapped |= NSEventModifierFlagCommand;
    }
    if (modifierFlags & NSEventModifierFlagCommand) {
        swapped |= NSEventModifierFlagControl;
    }
    modifierFlags = swapped;
#endif

    self.key = key;
    self.modifierFlags = modifierFlags;
    NSString *displayString = [KeyboardShortcutConverter.shared keyCombinationDisplayStringFromKeyEquivalent:key modifierMask:modifierFlags];
    self.stringValue = displayString;
    [NSEvent removeMonitor:self.eventMonitor];
    self.eventMonitor = nil;
    [self.delegate textFieldDidAssignShortcut:self];
    return nil;
}

- (BOOL)becomeFirstResponder {
    BOOL result = [super becomeFirstResponder];
    if (!result) {
        return NO;
    }

    NSEventMask eventMask = (NSEventMaskKeyDown | NSEventMaskFlagsChanged);
    weakify(self);
    self.eventMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:eventMask handler:^NSEvent * _Nullable(NSEvent * _Nonnull event) {
        strongify(self);
        if (event.type != NSEventTypeKeyDown) {
            return event;
        }
        if (self == nil) {
            return event;
        }

        return [self handleKeyDownEvent:event];
    }];

    return YES;
}

- (BOOL)resignFirstResponder {
    if (self.eventMonitor != nil) {
        [NSEvent removeMonitor:self.eventMonitor];
        self.eventMonitor = nil;
    }
    return [super resignFirstResponder];
}

@end
