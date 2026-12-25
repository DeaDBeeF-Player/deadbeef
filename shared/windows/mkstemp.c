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
#include <io.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <windows.h>
#include "utils.h"

int
win_mkstemp (char *template_name) {
    static const char digits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
    static volatile LONG counter;
    size_t length = strlen (template_name);
    if (length < 6 || strcmp (template_name + length - 6, "XXXXXX")) {
        errno = EINVAL;
        return -1;
    }

    for (int attempt = 0; attempt < 100; attempt++) {
        unsigned value = (unsigned)GetCurrentProcessId () * 7919 + (unsigned)GetTickCount () * 31
            + (unsigned)InterlockedIncrement (&counter);
        for (size_t i = length - 6; i < length; i++) {
            template_name[i] = digits[value % 36];
            value /= 36;
        }
        wchar_t *wpath = win_wide_path (template_name);
        if (!wpath) {
            errno = EINVAL;
            return -1;
        }
        int fd = _wopen (wpath, _O_RDWR | _O_CREAT | _O_EXCL | _O_BINARY, _S_IREAD | _S_IWRITE);
        free (wpath);
        if (fd != -1 || errno != EEXIST) {
            return fd;
        }
    }
    return -1;
}
