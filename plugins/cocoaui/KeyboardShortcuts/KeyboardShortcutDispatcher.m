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

#import "DdbPlatformKeys.h"
#import "DdbTabStrip.h"
#import "KeyboardShortcutConverter.h"
#import "KeyboardShortcutDispatcher.h"
#import "KeyboardShortcutTextField.h"
#import "Weakify.h"

@interface KeyboardShortcutDispatcher ()

@property (nonatomic) KeyboardShortcutManager *manager;
@property (nonatomic) id eventMonitor;

@end

/// The keys which move in a text, a list or among the controls, and which press buttons
static BOOL
_is_control_key (unichar uc) {
    switch (uc) {
    case 0x03: // the keypad's Enter
    case 0x08:
    case 0x09:
    case 0x0d:
    case 0x19:
    case 0x1b:
    case 0x7f:
    case NSUpArrowFunctionKey:
    case NSDownArrowFunctionKey:
    case NSLeftArrowFunctionKey:
    case NSRightArrowFunctionKey:
    case NSDeleteFunctionKey:
    case NSHomeFunctionKey:
    case NSEndFunctionKey:
    case NSPageUpFunctionKey:
    case NSPageDownFunctionKey:
        return YES;
    default:
        return NO;
    }
}

/// The Latin letter of the key on a layout of another script: Command and Control type it there. nil if there is none.
static NSString *
_latin_key_of_event (NSEvent *event) {
    NSString *characters = event.characters;
    unichar typed = [event.charactersIgnoringModifiers characterAtIndex:0];
    if (characters.length != 1 || typed < 0x80 || (typed >= 0xf700 && typed <= 0xf8ff)) {
        return nil;
    }
    unichar uc = [characters characterAtIndex:0];
    if (uc >= 1 && uc <= 26) {
        uc = 'a' + uc - 1; // a control character
    }
    if (uc >= 0x80 || !isalpha (uc)) {
        return nil;
    }
    return [NSString stringWithFormat:@"%c", tolower (uc)];
}

@implementation KeyboardShortcutDispatcher

+ (KeyboardShortcutDispatcher *)shared {
    static KeyboardShortcutDispatcher *instance;
    if (instance == nil) {
        instance = [[KeyboardShortcutDispatcher alloc] initWithManager:KeyboardShortcutManager.shared];
    }
    return instance;
}

- (instancetype)initWithManager:(KeyboardShortcutManager *)manager {
    self = [super init];
    if (self != nil) {
        _manager = manager;
    }
    return self;
}

- (void)dealloc {
    if (_eventMonitor != nil) {
        [NSEvent removeMonitor:_eventMonitor];
    }
}

- (void)start {
    if (self.eventMonitor != nil) {
        return;
    }
    weakify (self);
    self.eventMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent *_Nullable(NSEvent *_Nonnull event) {
        strongify (self);
        return self == nil ? event : [self handleKeyDownEvent:event window:event.window ?: NSApp.keyWindow];
    }];
}

+ (BOOL)key:(NSString *)key modifierFlags:(NSEventModifierFlags)modifierFlags editsTextOfResponder:(NSResponder *)responder {
    // A text field has a text view for its editor, or is the first responder itself, depending on the platform
    BOOL editsText = ([responder isKindOfClass:NSText.class] && ((NSText *)responder).editable)
                     || ([responder isKindOfClass:NSTextField.class] && ((NSTextField *)responder).editable);
    if (!editsText) {
        return NO;
    }
    if (!(modifierFlags & DdbNoTextModifierFlags) || _is_control_key ([key characterAtIndex:0])) {
        return YES;
    }
    NSEventModifierFlags modifiers = DdbMacModifiersFromPhysicalModifiers (modifierFlags)
                                     & (NSEventModifierFlagCommand | NSEventModifierFlagControl | NSEventModifierFlagOption);
    if (modifiers == NSEventModifierFlagCommand) {
        return [@"acvxyz" containsString:key]; // the clipboard, and undo
    }
    if (modifiers == NSEventModifierFlagControl) {
        return [DdbTextEditingControlKeys containsString:key];
    }
    return NO;
}

/// Whether the control is operated with the keyboard while it has the focus: Space, Return or the arrow keys
+ (BOOL)isOperatedWithKeys:(nullable NSResponder *)responder {
    return [responder isKindOfClass:NSButton.class] || [responder isKindOfClass:NSPopUpButton.class]
           || [responder isKindOfClass:NSSegmentedControl.class] || [responder isKindOfClass:NSSlider.class]
           || [responder isKindOfClass:NSColorWell.class] || [responder isKindOfClass:DdbTabStrip.class];
}

+ (BOOL)canEditSelectedRowOfTable:(NSTableView *)table {
    NSInteger row = table.selectedRow;
    for (NSInteger column = 0; row >= 0 && column < table.numberOfColumns; column++) {
        NSView *view = [table viewAtColumn:column row:row makeIfNecessary:YES];
        NSTextField *textField = [view isKindOfClass:NSTableCellView.class] ? ((NSTableCellView *)view).textField : (NSTextField *)view;
        if ([textField isKindOfClass:NSTextField.class] && textField.editable && textField.enabled) {
            return YES;
        }
    }
    return NO;
}

- (nullable ddb_keyboard_shortcut_t *)actionForKey:(NSString *)typedKey modifierFlags:(NSEventModifierFlags)modifierFlags responder:(nullable NSResponder *)responder isInMainWindow:(BOOL)isInMainWindow {
    NSString *key = [KeyboardShortcutConverter.shared keyEquivalentFromTypedKey:typedKey modifierMask:&modifierFlags];
    NSEventModifierFlags macModifiers = DdbMacModifiersFromPhysicalModifiers (modifierFlags);
    ddb_keyboard_shortcut_t *shortcut = [self.manager addedActionForKeyEquivalent:key modifierMask:macModifiers];
    if (shortcut == NULL) {
        return NULL;
    }

    if ([KeyboardShortcutDispatcher key:key modifierFlags:modifierFlags editsTextOfResponder:responder]) {
        return NULL;
    }

    unichar uc = [key characterAtIndex:0];
    BOOL hasModifier = (modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl | NSEventModifierFlagOption)) != 0;
    if (!hasModifier && (uc == ' ' || _is_control_key (uc)) && (!isInMainWindow || [KeyboardShortcutDispatcher isOperatedWithKeys:responder])) {
        return NULL;
    }
    if (!hasModifier && !(modifierFlags & NSEventModifierFlagShift) && uc == DdbTableEditKey && [responder isKindOfClass:NSTableView.class]
        && [KeyboardShortcutDispatcher canEditSelectedRowOfTable:(NSTableView *)responder]) {
        return NULL;
    }
    return shortcut;
}

- (nullable ddb_keyboard_shortcut_t *)actionForKey:(NSString *)typedKey modifierFlags:(NSEventModifierFlags)modifierFlags window:(nullable NSWindow *)window {
    return [self actionForKey:typedKey modifierFlags:modifierFlags responder:window.firstResponder isInMainWindow:window == self.mainWindow];
}

- (NSEvent *)handleKeyDownEvent:(NSEvent *)event window:(NSWindow *)window {
    if (KeyboardShortcutTextField.isRecording) {
        return event;
    }
    // As the items of the menu, whose actions are not available then
    if (NSApp.modalWindow != nil || window.sheetParent != nil || window.attachedSheet != nil) {
        return event;
    }
    if (event.charactersIgnoringModifiers.length != 1) {
        return event;
    }

    ddb_keyboard_shortcut_t *shortcut = [self actionForKey:event.charactersIgnoringModifiers modifierFlags:event.modifierFlags window:window];
    if (shortcut == NULL) {
        NSString *latinKey = _latin_key_of_event (event);
        if (latinKey != nil) {
            shortcut = [self actionForKey:latinKey modifierFlags:event.modifierFlags window:window];
        }
    }
    if (shortcut == NULL) {
        return event;
    }

    NSString *name = @(ddb_keyboard_shortcut_get_action (shortcut));
    if ([self.manager.actions titleOfActionWithName:name] == nil) {
        return event;
    }
    if (!event.isARepeat || [KeyboardShortcutActions actionRepeats:name]) {
        [self.manager.actions runActionWithName:name context:ddb_keyboard_shortcut_get_action_context (shortcut)];
    }
    return nil;
}

@end
