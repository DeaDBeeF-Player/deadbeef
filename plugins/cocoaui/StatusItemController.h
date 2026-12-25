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

NS_ASSUME_NONNULL_BEGIN

/// The icon in the system tray of Windows: a click shows or hides the main window, a middle click pauses, and a right
/// click opens the menu. It is there only while it is switched on in the preferences.
/// Only Windows has this class: DdbCreateStatusItemController makes an instance, and returns nil elsewhere.
@interface StatusItemController : NSObject

- (instancetype)initWithMenu:(NSMenu *)menu window:(NSWindow *)window NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;

/// The text shown when the mouse is over the icon, nil: the name of the application
@property (nonatomic, copy, nullable) NSString *trackDescription;

/// Shows or removes the icon, as the configuration says. A window hidden in the tray comes back when the icon goes.
- (void)configChanged;

/// Hides the main window instead of closing it, if this is switched on and there is an icon to bring it back with.
/// Returns NO if the window was not hidden.
- (BOOL)hideWindowInsteadOfClosing;

/// Brings the main window forward, also when it is hidden or minimized
- (void)showWindow;

@end

NS_ASSUME_NONNULL_END
