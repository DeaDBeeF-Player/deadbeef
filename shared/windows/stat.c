/*
    shared/windows/stat.c
    Copyright (C) 2018 Jakub Wasylków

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
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <wchar.h>
#include "utils.h"

// Altered from the original: the size and the times are those of the struct which the callers have, with 64 bits each.
#define CHECK_FIELD(field) \
    _Static_assert (offsetof (struct stat, field) == offsetof (struct _stat64, field) \
        && sizeof (((struct stat *)0)->field) == sizeof (((struct _stat64 *)0)->field), "layout of struct stat: " #field)

_Static_assert (sizeof (struct stat) == sizeof (struct _stat64), "size of struct stat");
CHECK_FIELD (st_mode);
CHECK_FIELD (st_size);
CHECK_FIELD (st_atime);
CHECK_FIELD (st_mtime);
CHECK_FIELD (st_ctime);

int stat_windows (const char *path, struct stat *buffer) {
    wchar_t *path_w = win_wide_path (path);
    if (!path_w) {
        errno = EINVAL;
        return -1;
    }
    // takes the struct of the callers, without a cast
    int res = wstat (path_w, buffer);
    free (path_w);
    return res;
}
