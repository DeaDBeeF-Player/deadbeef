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

#include <stdlib.h>
#include <string.h>
#include "actiontitle.h"

const char *
action_title_find_separator (const char *title) {
    const char *slash = title;
    while (NULL != (slash = strchr (slash, '/'))) {
        if (slash == title || *(slash - 1) != '\\') {
            return slash;
        }
        slash++;
    }
    return NULL;
}

char *
action_title_copy_display_name (const char *name, size_t len, const char *(*localize) (const char *text)) {
    char *original = malloc (len + 1);
    memcpy (original, name, len);
    original[len] = 0;

    // An empty text is not a name, and looking it up can give the header of the translations
    const char *text = len != 0 ? localize (original) : original;

    char *result = malloc (strlen (text) + 1);
    char *dst = result;
    while (*text) {
        if (*text == '\\' && *(text + 1) == '/') {
            text++;
        }
        *dst++ = *text++;
    }
    *dst = 0;

    free (original);
    return result;
}
