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
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "utils.h"

// The callers have a pointer to it as DIR *, and only give it to these functions
typedef struct {
    _WDIR *dir;
    struct dirent *entry; // can be larger than the struct: d_name, the last field, has the space which the name needs
    size_t entry_size;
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
    struct _wdirent *entry = _wreaddir (d->dir);
    if (!entry) {
        return NULL;
    }
    int name_size = WideCharToMultiByte (CP_UTF8, 0, entry->d_name, -1, NULL, 0, NULL, NULL); // with the final 0
    size_t size = offsetof (struct dirent, d_name) + name_size;
    if (size < sizeof (struct dirent)) {
        size = sizeof (struct dirent);
    }
    if (size > d->entry_size) {
        struct dirent *larger = realloc (d->entry, size);
        if (!larger) {
            errno = ENOMEM;
            return NULL;
        }
        d->entry = larger;
        d->entry_size = size;
    }
    memset (d->entry, 0, d->entry_size);
    WideCharToMultiByte (CP_UTF8, 0, entry->d_name, -1, d->entry->d_name, name_size, NULL, NULL);
    d->entry->d_namlen = (unsigned short)strlen (d->entry->d_name);
    return d->entry;
}

int
win_closedir (DIR *dir) {
    win_dir_t *d = (win_dir_t *)dir;
    int res = _wclosedir (d->dir);
    free (d->entry);
    free (d);
    return res;
}
