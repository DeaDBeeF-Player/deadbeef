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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../platformprocess.h"

#ifndef __linux__
#define O_LARGEFILE 0
#endif

// platform_process_t is the FILE of popen

platform_process_t *
platform_process_start (const char *cmdline) {
    return (platform_process_t *)popen (cmdline, "w");
}

int
platform_process_stdin (platform_process_t *process) {
    return fileno ((FILE *)process);
}

int
platform_process_finish (platform_process_t *process) {
    int status = pclose ((FILE *)process);
    // a program which has crashed or was killed has no exit code
    return WIFEXITED (status) ? WEXITSTATUS (status) : -1;
}

int
platform_escape_path_arg (const char *path, char *out, size_t size) {
    // The characters which the shell interprets between double quotes
    const char special[] = "$\"`\\";
    size_t n = 0;
    for (const char *p = path; *p; p++) {
        size_t escape = strchr (special, *p) != NULL;
        if (n + escape + 1 >= size) {
            if (size > 0) {
                *out = 0;
            }
            return -1;
        }
        if (escape) {
            out[n++] = '\\';
        }
        out[n++] = *p;
    }
    out[n] = 0;
    return 0;
}

int
platform_open_temp (const char *prefix, const char *suffix, char *path, size_t size) {
    const char *tmp = getenv ("TMPDIR");
    if (!tmp) {
        tmp = "/tmp";
    }
    if (strlen (tmp) + strlen (prefix) + strlen (suffix) + sizeof ("/XXXXXX") > size) {
        errno = ENAMETOOLONG;
        return -1;
    }
#if PORTABLE || !HAVE_MKSTEMPS
    // This codepath should only be used when building with older LIBC
    // which doesn't support mkstemps,
    // such as glibc < 2.19.
    snprintf (path, size, "%s/%sXXXXXX", tmp, prefix);
    (void)mktemp (path);
    strncat (path, suffix, size - strlen (path) - 1);
    return open (path, O_LARGEFILE | O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
#else
    // Here, we would like to use mkstemp for better compatibility,
    // but we want to have the file extension,
    // to avoid confusing external command line encoders.
    snprintf (path, size, "%s/%sXXXXXX%s", tmp, prefix, suffix);
    return mkstemps (path, (int)strlen (suffix));
#endif
}
