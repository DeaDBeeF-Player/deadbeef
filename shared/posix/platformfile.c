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

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../platformfile.h"

int
platform_open (const char *path, int flags, int mode) {
    return open (path, flags, (mode_t)mode);
}

int
platform_unlink (const char *path) {
    return unlink (path);
}

int
platform_path_exists (const char *path) {
    return access (path, F_OK) == 0;
}

int
platform_same_file (const char *path1, const char *path2) {
    char *real1 = realpath (path1, NULL);
    char *real2 = realpath (path2, NULL);
    int res = real1 && real2 && !strcmp (real1, real2);
    free (real1);
    free (real2);
    return res;
}

int
platform_make_dirs (char *path) {
    char *slash = path;
    struct stat stat_buf;
    do {
        slash = strstr (slash + 1, "/");
        if (slash) {
            *slash = 0;
        }
        if (0 != mkdir (path, 0755)) {
            if (errno != EEXIST || -1 == stat (path, &stat_buf)) {
                return -1;
            }
        }
        if (slash) {
            *slash = '/';
        }
    } while (slash);
    return 0;
}

int
platform_home_dir (char *out, size_t size) {
    const char *home = getenv ("HOME");
    if (!home || strlen (home) >= size) {
        *out = 0;
        return -1;
    }
    strcpy (out, home);
    return 0;
}

char *
platform_getenv_path (const char *name) {
    const char *value = getenv (name);
    return value ? strdup (value) : NULL;
}

int
platform_temp_dir (char *out, size_t size) {
    const char *tmp = getenv ("TMPDIR");
    if (!tmp) {
        tmp = "/tmp";
    }
    if (strlen (tmp) >= size) {
        *out = 0;
        return -1;
    }
    strcpy (out, tmp);
    return 0;
}

int
platform_is_local_path (const char *path) {
    return path[0] == '/';
}

int
platform_is_separator (char c) {
    return c == '/';
}

char *
platform_last_separator (const char *path) {
    return strrchr (path, '/');
}

void
platform_path_as_subfolder (const char *path, char *out, size_t size) {
    snprintf (out, size, "%s", path);
}

int
platform_is_file_name_allowed (const char *name) {
    return *name && strcmp (name, ".") && strcmp (name, "..") && !strchr (name, '/');
}

int
platform_path_fits (const char *path) {
    return 1;
}

int
platform_may_replace_file (const char *path) {
    return access (path, W_OK) == 0;
}

int
platform_temp_path_for (const char *path, const char *suffix, char *out, size_t size) {
    int length = snprintf (out, size, "%s%s", path, suffix);
    if (length < 0 || (size_t)length >= size) {
        *out = 0;
        return -1;
    }
    return 0;
}

// Not realpath: it fails when the file doesn't exist yet
int
platform_resolve_link (const char *path, char *out, size_t size) {
    char current[PLATFORM_PATH_MAX];
    int length = snprintf (current, sizeof (current), "%s", path);
    // as many links as Linux follows itself
    for (int i = 0; i <= 40 && length >= 0 && (size_t)length < sizeof (current); i++) {
        char target[PLATFORM_PATH_MAX];
        ssize_t target_length = readlink (current, target, sizeof (target));
        if (target_length < 0) {
            // not a link, or no such file
            if ((size_t)length >= size) {
                break;
            }
            strcpy (out, current);
            return 0;
        }
        if ((size_t)target_length >= sizeof (target)) {
            break;
        }
        target[target_length] = 0;

        // a relative target starts at the folder of the link
        char *slash = strrchr (current, '/');
        size_t folder_length = target[0] != '/' && slash ? (size_t)(slash + 1 - current) : 0;
        if (folder_length + (size_t)target_length >= sizeof (current)) {
            break;
        }
        strcpy (current + folder_length, target);
        length = (int)(folder_length + (size_t)target_length);
    }
    *out = 0;
    return -1;
}

void
platform_copy_permissions (const char *from, const char *to) {
    struct stat stat_buf;
    if (stat (from, &stat_buf) == 0) {
        (void)chmod (to, stat_buf.st_mode & 0777);
    }
}
