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

// The modifier keys and the shortcuts which differ between the platforms: Platform/apple/DdbPlatformKeys.m,
// Platform/ported/DdbPlatformKeys.m (Linux and Windows).
//
// The code of the UI, the stored shortcuts and their settings have the modifiers of the Mac: Command is the usual key of
// a shortcut. On Linux and Windows that key is Ctrl. ApeKitten reports the physical keys there, in events as in menu
// items (Control is Ctrl, Command is the Super/Windows key), and leaves it to the program to map them.

#ifndef DdbPlatformKeys_h
#define DdbPlatformKeys_h

#import <AppKit/AppKit.h>

/// The flag which an event has while the key is held which the Mac calls Command
extern const NSEventModifierFlags DdbCommandModifierFlag;

/// Control+click is the right click on the Mac. Elsewhere Ctrl+click toggles the selection.
extern const BOOL DdbControlClickOpensContextMenu;

/// The flags of an event with which a key types no text, so that a shortcut works while a text is edited.
/// Option types characters on the Mac.
extern const NSEventModifierFlags DdbNoTextModifierFlags;

/// The letters which edit a text together with the Control key of the Mac ("Emacs" keys)
extern NSString *const DdbTextEditingControlKeys;

/// The key which starts to edit the selected row of a table, 0 where there is none
extern const unichar DdbTableEditKey;

/// Modifiers of the Mac -> those of a menu item or an event. Command and Control change places where Command is Ctrl.
NSEventModifierFlags
DdbPhysicalModifiersFromMacModifiers (NSEventModifierFlags modifiers);

/// The other way round
NSEventModifierFlags
DdbMacModifiersFromPhysicalModifiers (NSEventModifierFlags modifiers);

/// Lets all tables toggle a row with the key which the Mac calls Command. AppKit's tables do that already.
void
DdbSetUpTableModifiers (void);

typedef struct {
    __unsafe_unretained NSString *key;
    NSEventModifierFlags modifiers; // those of the Mac
} DdbShortcut;

/// The shortcuts of the main menu which are not the same on all platforms
typedef struct {
    DdbShortcut closeWindow;
    DdbShortcut closeTab;
    DdbShortcut showToolbar;
    DdbShortcut showSidebar;
    DdbShortcut enterFullScreen;
} DdbMainMenuShortcuts;

extern const DdbMainMenuShortcuts ddbMainMenuShortcuts;

#endif /* DdbPlatformKeys_h */
