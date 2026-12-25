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

#undef dlopen
#include <dlfcn.h>
#include <stdlib.h>
#include <windows.h>
#include "utils.h"

static int
_is_ascii (const char *s) {
    for (; *s; s++) {
        if ((unsigned char)*s >= 0x80) {
            return 0;
        }
    }
    return 1;
}

// dlopen of dlfcn-win32 uses the ANSI code page. Its handles are those of Windows, so dlsym and dlclose take the ones from
// here too.
void *
win_dlopen (const char *path, int mode) {
    if (!path || _is_ascii (path)) {
        return dlopen (path, mode);
    }
    wchar_t *wpath = win_wide_path (path);
    if (wpath) {
        // the same flags as there
        DWORD old_mode;
        SetThreadErrorMode (SEM_FAILCRITICALERRORS, &old_mode);
        HMODULE module = LoadLibraryExW (wpath, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
        SetThreadErrorMode (old_mode, NULL);
        free (wpath);
        if (module) {
            return (void *)module;
        }
    }
    return dlopen (path, mode); // fails too, and sets the error for dlerror
}
