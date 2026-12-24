/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2015 Oleksiy Yakovenko and other contributors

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

#ifndef deadbeef_DdbShared_h
#define deadbeef_DdbShared_h

#import <Foundation/Foundation.h>

// The key which the Mac calls Command, on the platform the program runs on. ApeKitten (Linux, Windows) reports the
// physical modifiers, Control is Ctrl and Command is the Super/Windows key, and does not map them, so the program
// does: the key of the Mac's Command shortcuts is Ctrl there. Macros (not a constant), the flags are AppKit's.
#ifdef __APPLE__
#define DdbCommandModifierFlag NSEventModifierFlagCommand
// Control+click is the right click on the Mac
#define DdbControlClickOpensContextMenu 1
#else
#define DdbCommandModifierFlag NSEventModifierFlagControl
// Ctrl+click toggles the selection
#define DdbControlClickOpensContextMenu 0
#endif

// The key equivalent of the menu items which delete the selection: the key which the Mac calls Delete is Backspace on the
// other keyboards, which have a Del key for this (NSDeleteFunctionKey)
#ifdef __APPLE__
#define DdbDeleteKeyEquivalent @"\b"
#else
#define DdbDeleteKeyEquivalent @"\uF728"
#endif

// The modifiers to look at when an exact combination is needed. Caps Lock is a state of the keyboard, and some keys
// set Function and NumericPad themselves.
#define DdbModifierFlagsMask \
    (NSEventModifierFlagShift | NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagCommand)

// The origins which the windows are created with place them only on the Mac. Elsewhere a window without a saved frame
// first opens in the middle of the main window (the main window: of the screen).
#ifdef __APPLE__
#define DdbOpenWindowCentered(window) ((void)0)
#else
#define DdbOpenWindowCentered(window) ((window).crCentersWhenFirstShown = YES)
#endif

// The program which shows the files and folders, for the texts of the UI (needs Localization.h):
// [NSString stringWithFormat:_(@"Show in %@"), _(DdbFileManagerName)]
#ifdef __APPLE__
#define DdbFileManagerName N_(@"Finder")
#else
#define DdbFileManagerName N_(@"File Manager")
#endif

extern NSString * const ddbPlaylistItemsUTIType;
extern NSString * const ddbPlaylistDataUTIType;

int
cocoaui_add_new_playlist (void);

NSString *
conf_get_nsstr (const char *key, const char *def);

void
conf_set_nsstr (const char *key, NSString *value);

NSString *
plt_get_title_wrapper (int plt);

#endif
