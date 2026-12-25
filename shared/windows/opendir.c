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

#include <dirent.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "utils.h"

// The callers have a pointer to it as DIR *, and only give it to these functions
typedef struct {
    _WDIR *dir;
    struct dirent entry;
} win_dir_t;

DIR *
win_opendir (const char *path) {
    wchar_t *wpath = win_wide_path (path);
    win_dir_t *res = calloc (1, sizeof (win_dir_t));
    if (!wpath || !res) {
        errno = wpath ? ENOMEM : EINVAL;
        free (wpath);
        free (res);
        return NULL;
    }
    res->dir = _wopendir (wpath);
    free (wpath);
    if (!res->dir) {
        free (res);
        return NULL;
    }
    return (DIR *)res;
}

struct dirent *
win_readdir (DIR *dir) {
    win_dir_t *d = (win_dir_t *)dir;
    struct _wdirent *entry;
    while ((entry = _wreaddir (d->dir))) {
        // A long name can need more bytes in UTF-8 than d_name has. Such a file is left out.
        if (WideCharToMultiByte (CP_UTF8, 0, entry->d_name, -1, d->entry.d_name, sizeof (d->entry.d_name), NULL, NULL) > 0) {
            d->entry.d_namlen = (unsigned short)strlen (d->entry.d_name);
            return &d->entry;
        }
    }
    return NULL;
}

int
win_closedir (DIR *dir) {
    win_dir_t *d = (win_dir_t *)dir;
    int res = _wclosedir (d->dir);
    free (d);
    return res;
}
