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

#include <deadbeef/deadbeef.h>
#import "DdbPlatform.h"
#import "MenuBarVisibility.h"

extern DB_functions_t *deadbeef;

static const char kVisibleSetting[] = "cocoaui.menubar.visible";

@implementation MenuBarVisibility

+ (BOOL)isVisible {
    return deadbeef->conf_get_int (kVisibleSetting, 1) != 0;
}

+ (void)setVisible:(BOOL)visible {
    deadbeef->conf_set_int (kVisibleSetting, visible);
    deadbeef->conf_save ();
    DdbSetMenuBarVisible (visible);
}

+ (void)restore {
    DdbSetMenuBarVisible (MenuBarVisibility.visible);
}

@end
