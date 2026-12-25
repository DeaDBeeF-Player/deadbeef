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

#import <AppKit/AppKit.h>
#import "KeyboardShortcutManager.h"

NS_ASSUME_NONNULL_BEGIN

/// Runs the actions which the user added when their shortcuts are pressed. The shortcuts of the menu work without it.
@interface KeyboardShortcutDispatcher : NSObject

@property (class, nonatomic, readonly) KeyboardShortcutDispatcher *shared;

/// The keys which operate the controls of a window, such as Return and the arrows, run an action in this window only
@property (nonatomic, weak, nullable) NSWindow *mainWindow;

- (instancetype)initWithManager:(KeyboardShortcutManager *)manager;

/// Begins to listen to the keys of the application
- (void)start;

/// Returns nil if the key press was for an added action, otherwise the event, to go on with it
- (nullable NSEvent *)handleKeyDownEvent:(NSEvent *)event window:(nullable NSWindow *)window;

/// Whether the key belongs to the text which is edited in the responder. The modifiers are those of the event.
+ (BOOL)key:(NSString *)key modifierFlags:(NSEventModifierFlags)modifierFlags editsTextOfResponder:(nullable NSResponder *)responder;

@end

NS_ASSUME_NONNULL_END
