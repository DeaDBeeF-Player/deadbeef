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

const NSEventModifierFlags DdbCommandModifierFlag = NSEventModifierFlagControl;
const BOOL DdbControlClickOpensContextMenu = NO;
const NSEventModifierFlags DdbNoTextModifierFlags = NSEventModifierFlagControl | NSEventModifierFlagOption;
NSString *const DdbTextEditingControlKeys = @"";
const unichar DdbTableEditKey = NSF2FunctionKey;

// An involution, so both directions are the same
static NSEventModifierFlags
swapCommandAndControl (NSEventModifierFlags modifiers) {
    NSEventModifierFlags swapped = modifiers & ~(NSEventModifierFlagControl | NSEventModifierFlagCommand);
    if (modifiers & NSEventModifierFlagControl) {
        swapped |= NSEventModifierFlagCommand;
    }
    if (modifiers & NSEventModifierFlagCommand) {
        swapped |= NSEventModifierFlagControl;
    }
    return swapped;
}

NSEventModifierFlags
DdbPhysicalModifiersFromMacModifiers (NSEventModifierFlags modifiers) {
    return swapCommandAndControl (modifiers);
}

NSEventModifierFlags
DdbMacModifiersFromPhysicalModifiers (NSEventModifierFlags modifiers) {
    return swapCommandAndControl (modifiers);
}

// The class default covers the tables made by the stock code (the media library, Track Properties, the preferences),
// which the playlist view, with its own mouse handling, is not.
void
DdbSetUpTableModifiers (void) {
    [NSTableView setDefaultToggleSelectionModifierMask:DdbCommandModifierFlag];
}

const DdbMainMenuShortcuts ddbMainMenuShortcuts = {
    // The Mac's Control+Command+W has no counterpart here: Ctrl+W closes the tab, Ctrl+Shift+W the window
    .closeWindow = { @"w", NSEventModifierFlagCommand | NSEventModifierFlagShift },
    .closeTab = { @"w", NSEventModifierFlagCommand },
    // Ctrl+Alt+T is "open a terminal" on many Linux desktops
    .showToolbar = { @"t", NSEventModifierFlagCommand | NSEventModifierFlagShift },
    // The Mac's Control+Command items are F9 (NSF9FunctionKey) and F11 (NSF11FunctionKey) here
    .showSidebar = { @"\uF70C", 0 },
    .enterFullScreen = { @"\uF70E", 0 },
};
