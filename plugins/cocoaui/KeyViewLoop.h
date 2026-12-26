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

NS_ASSUME_NONNULL_BEGIN

/// Makes Tab and Shift+Tab reach all controls in every window, dialog and sheet of the program, in the order of their
/// places, also those which are added later. AppKit does so by itself only in a window which has no
/// `initialFirstResponder` and whose views don't change after it was shown.
@interface KeyViewLoop : NSObject

/// Begins to watch the windows of the application
+ (void)start;

@end

NS_ASSUME_NONNULL_END
