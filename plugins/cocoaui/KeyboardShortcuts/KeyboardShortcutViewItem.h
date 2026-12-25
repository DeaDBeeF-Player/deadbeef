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



#import <Foundation/Foundation.h>
#import "keyboard_shortcuts.h"

@interface KeyboardShortcutViewItem : NSObject

@property (nonatomic, nullable) ddb_keyboard_shortcut_t *shortcut;
@property (nonatomic, nonnull) NSString *displayText;
/// The name with what is above it, "Window ▸ Minimize", to mention the item elsewhere
@property (nonatomic, nullable) NSString *pathText;
/// What an added action is applied to; shown behind the name
@property (nonatomic, nullable) NSString *detailText;
/// The same for the item each time when the view items are created
@property (nonatomic, nullable) NSString *identifier;
/// An action which the user added, and can remove
@property (nonatomic) BOOL isAddedAction;
/// The plugin or the shell command of the added action is not there
@property (nonatomic) BOOL isMissing;
@property (nonatomic, nullable) NSArray<KeyboardShortcutViewItem *> *children;

@end
