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

#import <Cocoa/Cocoa.h>
#import "DdbPlatform.h"
#import "Localization.h"
#import "StatusItemController.h"

void
DdbOpenWindowCentered (NSWindow *window) {
    window.crCentersWhenFirstShown = YES;
}

const BOOL DdbMenuBarCanBeHidden = YES;

void
DdbSetMenuBarVisible (BOOL visible) {
    NSMenu.menuBarVisible = visible;
}

const BOOL DdbTrayIconSupported = YES;

StatusItemController *
DdbCreateStatusItemController (NSMenu *menu, NSWindow *window) {
    return [[StatusItemController alloc] initWithMenu:menu window:window];
}

const BOOL DdbFileManagerOpensWindowPerFile = NO;

const BOOL DdbNewErrorRaisesOpenLog = YES;

NSString * const DdbFileManagerName = N_(@"File Manager");

NSString * const DdbUseTrashTitle = N_(@"Use Recycle Bin");
NSString * const DdbFileMovedToTrashText = N_(@"The file will be moved to the Recycle Bin.");
NSString * const DdbFilesMovedToTrashText = N_(@"The files will be moved to the Recycle Bin.");
