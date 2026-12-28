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

// Small things which differ between the platforms. Each platform has its own implementation, Platform/*/DdbPlatform.m.

#ifndef DdbPlatform_h
#define DdbPlatform_h

#import <Foundation/Foundation.h>

@class NSMenu;
@class NSWindow;
@class StatusItemController;

/// The origins which the windows are created with place them only on the Mac. Elsewhere a window without a saved frame
/// first opens in the middle of the main window (the main window: of the screen).
void
DdbOpenWindowCentered (NSWindow *window);

/// Whether the main menu is a bar in the main window, which the user can hide. Not on the Mac, where it is the system's.
extern const BOOL DdbMenuBarCanBeHidden;

/// Shows or hides that bar. Does nothing on the Mac.
void
DdbSetMenuBarVisible (BOOL visible);

/// Whether the player can have an icon in the system tray: only on Windows
extern const BOOL DdbTrayIconSupported;

/// Controls that icon, with its menu and the main window. Returns nil if it is not supported.
StatusItemController *
DdbCreateStatusItemController (NSMenu *menu, NSWindow *window);

/// Whether the file manager opens a window for each file it is to show, as on Linux. Elsewhere it opens one for each
/// folder, with all its files selected.
extern const BOOL DdbFileManagerOpensWindowPerFile;

/// Whether the Log comes to the front for each error, without the keys, if it is open already. On the Mac it stays where
/// it is then.
extern const BOOL DdbNewErrorRaisesOpenLog;

// Texts of the UI, in English: _() translates them (needs Localization.h)

/// The program which shows the files and folders: [NSString stringWithFormat:_(@"Show in %@"), _(DdbFileManagerName)]
extern NSString * const DdbFileManagerName;

/// The checkbox which makes "Delete from Disk" move the files to the trash
extern NSString * const DdbUseTrashTitle;

/// What happens to the files then
extern NSString * const DdbFileMovedToTrashText;
extern NSString * const DdbFilesMovedToTrashText;

#endif /* DdbPlatform_h */
