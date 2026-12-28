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

// FILE_RENAME_INFO with the flags of Windows 10; the headers only declare them when the program is built for that version.
typedef struct {
    DWORD flags;
    HANDLE root;
    DWORD name_length; // in bytes
    WCHAR name[1];
} _rename_info_t;

#define RENAME_INFO_EX ((FILE_INFO_BY_HANDLE_CLASS)22) // FileRenameInfoEx
#define RENAME_REPLACE_IF_EXISTS 1
#define RENAME_POSIX_SEMANTICS 2

// Replaces a file which is open, such as the one which is playing, as on other systems: those who have it open keep the old
// one. MoveFileExW refuses that, even if all of them allow to delete the file (see fopen.c), which is needed here too. It
// needs Windows 10 and NTFS. A read-only file isn't replaced. Returns 0 when it couldn't be done.
static int
_replace_open_file (const wchar_t *oldfile, const wchar_t *newfile) {
    DWORD size = GetFullPathNameW (newfile, 0, NULL, NULL); // with the terminating zero
    _rename_info_t *info = size ? calloc (1, sizeof (_rename_info_t) + size * sizeof (WCHAR)) : NULL;
    if (!info) {
        return 0;
    }
    int res = 0;
    DWORD length = GetFullPathNameW (newfile, size, info->name, NULL);
    if (length > 0 && length < size) {
        info->flags = RENAME_REPLACE_IF_EXISTS | RENAME_POSIX_SEMANTICS;
        info->name_length = length * sizeof (WCHAR);
        HANDLE file = CreateFileW (oldfile, DELETE | SYNCHRONIZE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            NULL, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS, NULL);
        if (file != INVALID_HANDLE_VALUE) {
            res = SetFileInformationByHandle (file, RENAME_INFO_EX, info,
                (DWORD)(sizeof (_rename_info_t) + size * sizeof (WCHAR))) != 0;
            CloseHandle (file);
        }
    }
    free (info);
    return res;
}

// rename replacement which works with UTF-8 strings and when using as atomic write: replaces an existing destination, also
// one which is open for reading, creates the missing destination folder, retries briefly on sharing violations, sets errno,
// and keeps the Win32 error code (see rename_windows_last_error).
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
        if (_replace_open_file (oldfile_w, newfile_w)) {
            ret = 0;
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
