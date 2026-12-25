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

#import "ActionDisplayName.h"
#import "Localization.h"
#include "actiontitle.h"

static const char *
localize (const char *text) {
    return _(text);
}

NSString *
DdbActionDisplayName (const char *name, size_t len) {
    char *text = action_title_copy_display_name (name, len, localize);
    NSString *result = @(text) ?: @"";
    free (text);
    return result;
}

NSArray<NSString *> *
DdbActionDisplayPath (const char *title) {
    NSMutableArray<NSString *> *path = [NSMutableArray new];
    for (;;) {
        const char *separator = action_title_find_separator (title);
        size_t len = separator != NULL ? (size_t)(separator - title) : strlen (title);
        if (len != 0) {
            [path addObject:DdbActionDisplayName (title, len)];
        }
        if (separator == NULL) {
            return path;
        }
        title = separator + 1;
    }
}
