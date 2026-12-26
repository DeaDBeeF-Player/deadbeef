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
#import "DdbPlatformKeys.h"
#import "KeyboardShortcutConverter.h"
#import "Weakify.h"

@interface KeyboardShortcutTextField()
@property (nonatomic) id eventMonitor;
@property (nonatomic, readwrite) NSString *key;
@property (nonatomic, readwrite) NSEventModifierFlags modifierFlags;
@end

static __weak KeyboardShortcutTextField *recordingField;

@implementation KeyboardShortcutTextField

@dynamic delegate;

+ (BOOL)isRecording {
    return recordingField != nil;
}

- (void)dealloc
{
    if (self.eventMonitor != nil) {
        [NSEvent removeMonitor:self.eventMonitor];
    }
}

- (nullable NSEvent *)handleKeyDownEvent:(nonnull NSEvent *)event {
    // The field still records when a question or another window has the keys
    if (event.window != self.window) {
        return event;
    }
    NSString *key = event.charactersIgnoringModifiers;
    NSEventModifierFlags modifierFlags = event.modifierFlags;
    if (key.length != 1) {
        self.stringValue = @"";
        return nil;
    }
    key = [KeyboardShortcutConverter.shared keyEquivalentFromTypedKey:key modifierMask:&modifierFlags];
    modifierFlags = DdbMacModifiersFromPhysicalModifiers (modifierFlags);

    self.key = key;
    self.modifierFlags = modifierFlags;
    NSString *displayString = [KeyboardShortcutConverter.shared keyCombinationDisplayStringFromKeyEquivalent:key modifierMask:modifierFlags];
    self.stringValue = displayString;
    [self stopRecording];
    [self.delegate textFieldDidAssignShortcut:self];
    return nil;
}

- (BOOL)becomeFirstResponder {
    BOOL result = [super becomeFirstResponder];
    if (!result) {
        return NO;
    }

    [self stopRecording];
    recordingField = self;

    // The first responder is the field editor on macOS: a click elsewhere ends the editing, and this field doesn't resign
    [NSNotificationCenter.defaultCenter addObserver:self
                                           selector:@selector(didEndEditing:)
                                               name:NSControlTextDidEndEditingNotification
                                             object:self];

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

- (void)stopRecording {
    [NSNotificationCenter.defaultCenter removeObserver:self name:NSControlTextDidEndEditingNotification object:self];
    if (self.eventMonitor != nil) {
        [NSEvent removeMonitor:self.eventMonitor];
        self.eventMonitor = nil;
    }
    if (recordingField == self) {
        recordingField = nil;
    }
}

- (BOOL)resignFirstResponder {
    [self stopRecording];
    return [super resignFirstResponder];
}

- (void)didEndEditing:(NSNotification *)notification {
    [self stopRecording];
}

@end
