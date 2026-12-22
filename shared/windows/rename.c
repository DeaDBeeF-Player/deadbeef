/*
    shared/windows/rename.c
    Copyright (C) 2018-2023 Jakub Wasylków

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
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>

// The Win32 error code of the last failed rename_windows call in this thread.
static __thread unsigned _last_error;

unsigned
rename_windows_last_error (void) {
    return _last_error;
}

static int
_errno_from_win32 (DWORD err) {
    switch (err) {
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
        return ENOENT;
    case ERROR_ACCESS_DENIED:
    case ERROR_SHARING_VIOLATION:
    case ERROR_LOCK_VIOLATION:
    case ERROR_UNABLE_TO_REMOVE_REPLACED:
        return EACCES;
    case ERROR_ALREADY_EXISTS:
    case ERROR_FILE_EXISTS:
        return EEXIST;
    case ERROR_NOT_SAME_DEVICE:
        return EXDEV;
    case ERROR_INVALID_NAME:
    case ERROR_BAD_PATHNAME:
    case ERROR_FILENAME_EXCED_RANGE:
        return EINVAL;
    case ERROR_NOT_ENOUGH_MEMORY:
    case ERROR_OUTOFMEMORY:
        return ENOMEM;
    case ERROR_DISK_FULL:
        return ENOSPC;
    default:
        return EIO;
    }
}

// Converts an UTF-8 path to a newly allocated wide path with backslashes. Returns NULL on failure.
static wchar_t *
_path_to_wide (const char *path) {
    int n = MultiByteToWideChar (CP_UTF8, 0, path, -1, NULL, 0);
    if (n <= 0) {
        return NULL;
    }
    wchar_t *w = malloc (n * sizeof (wchar_t));
    if (!w) {
        return NULL;
    }
    if (MultiByteToWideChar (CP_UTF8, 0, path, -1, w, n) <= 0) {
        free (w);
        return NULL;
    }
    for (wchar_t *p = w; *p; p++) {
        if (*p == L'/') {
            *p = L'\\';
        }
    }
    return w;
}

// A failure which another process (an antivirus, the search indexer, a backup tool, another thread of ours) may cause
// by holding the file open for a moment.
static int
_is_transient (DWORD err) {
    return err == ERROR_ACCESS_DENIED || err == ERROR_SHARING_VIOLATION || err == ERROR_LOCK_VIOLATION
    || err == ERROR_UNABLE_TO_REMOVE_REPLACED;
}

// rename replacement which works with UTF-8 strings and when using as atomic write: replaces an existing destination,
// creates the missing destination folder, retries briefly on sharing violations, sets errno, and keeps the Win32
// error code (see rename_windows_last_error).
int
rename_windows (const char *oldfile_c, const char *newfile_c) {
    _last_error = 0;
    // early stage validation
    if (!oldfile_c || !newfile_c || !oldfile_c[0] || !newfile_c[0]) {
        errno = EINVAL;
        return -1;
    }
    wchar_t *oldfile_w = _path_to_wide (oldfile_c);
    wchar_t *newfile_w = _path_to_wide (newfile_c);
    if (!oldfile_w || !newfile_w) {
        free (oldfile_w);
        free (newfile_w);
        errno = EINVAL;
        return -1;
    }

    int ret = -1;
    int made_dir = 0;
    DWORD err = 0;
    // up to about 2.5 seconds in total
    for (int attempt = 0; attempt < 30; attempt++) {
        if (MoveFileExW (oldfile_w, newfile_w, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            ret = 0;
            break;
        }
        err = GetLastError ();
        if (err == ERROR_PATH_NOT_FOUND && !made_dir) {
            // the destination folder doesn't exist: create the last component, and try again
            made_dir = 1;
            wchar_t *last = wcsrchr (newfile_w, L'\\');
            if (last) {
                *last = 0;
                CreateDirectoryW (newfile_w, NULL);
                *last = L'\\';
                continue;
            }
        }
        if (!_is_transient (err)) {
            break;
        }
        Sleep (10 + attempt * 5);
    }

    free (oldfile_w);
    free (newfile_w);
    if (ret != 0) {
        _last_error = (unsigned)err;
        errno = _errno_from_win32 (err);
    }
    return ret;
}
