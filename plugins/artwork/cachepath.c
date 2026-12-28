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

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "cachepath.h"
#include "../../shared/platformfile.h"

// Replace illegal file path characters with "-"
static char
_fix_illegal_char (char c) {
#ifdef _WIN32
    static const char chars[] = "<>:\"/\\|?*";
#else
    static const char chars[] = ":/";
#endif

    if (strchr (chars, c)) {
        return '-';
    }
    return c;
}

// FNV-1a
static uint64_t
_hash (const char *s) {
    uint64_t hash = 0xcbf29ce484222325ULL;
    for (; *s; s++) {
        hash = (hash ^ (uint8_t)*s) * 0x100000001b3ULL;
    }
    return hash;
}

static int
_fits (const char *path, int length, size_t size) {
    return length >= 0 && (size_t)length < size && platform_path_fits (path);
}

int
make_cover_cache_path (const char *folder, const char *name, const char *suffix, char *out, size_t size) {
    int length = snprintf (out, size, "%s/%s%s", folder, name, suffix);
    if (length >= 0 && (size_t)length < size) {
        for (char *p = out + strlen (folder) + 1; *p; p++) {
            *p = _fix_illegal_char (*p);
        }
    }
    if (_fits (out, length, size)) {
        return 0;
    }

    uint64_t hash = _hash (name);
    length = snprintf (out, size, "%s/%08x%08x%s", folder, (unsigned)(hash >> 32), (unsigned)(hash & 0xffffffff), suffix);
    if (_fits (out, length, size)) {
        return 0;
    }
    *out = 0;
    return -1;
}

static int
_is_dir (const char *path) {
    struct stat stat_struct;
    return !stat (path, &stat_struct) && S_ISDIR (stat_struct.st_mode);
}

char *
make_folder_path (const char *path) {
    const char *slash = platform_last_separator (path);
    if (slash == NULL) {
        return strdup (".");
    }
    size_t length = slash - path;
    while (length > 0 && platform_is_separator (path[length - 1])) {
        length--;
    }
    if (length == 0 || path[length - 1] == ':') {
        length++; // the root: "/" or "C:/"
    }
    char *folder = malloc (length + 1);
    memcpy (folder, path, length);
    folder[length] = 0;
    return folder;
}

int
ensure_dir (const char *path) {
    char *dir = make_folder_path (path);
    int res = _is_dir (dir);
    // (the folder of a root is the root itself)
    if (!res && strcmp (dir, path) && ensure_dir (dir)) {
        // When it can't be created, another thread may have done that since the check above
        res = !mkdir (dir, 0755) || _is_dir (dir);
    }
    free (dir);
    return res;
}
