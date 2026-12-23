/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2014 Oleksiy Yakovenko and other contributors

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

int
cocoautil_get_resources_path (char *s, size_t size);

int
cocoautil_get_plugins_path (char *s, size_t size);

void
cocoautil_backtrace (void);

int
cocoautil_get_library_path (char *s, size_t size);

int
cocoautil_get_application_support_path (char *s, size_t size);

void
cocoautil_get_cache_path(char *buffer, size_t size);

// The languages which the user prefers for this application, separated by colons: "de-DE:en-US"
void
cocoautil_get_preferred_languages (char *buffer, size_t size);

// Makes the texts of the system in this process (file panels, standard menu items) use the language, such as "pt_BR".
// To be called before AppKit starts. Nothing is saved.
void
cocoautil_override_language (const char *language);
