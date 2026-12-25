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

// File functions which take UTF-8 paths, with "/" or "\" as separators. The functions of the C runtime with the same
// purpose (open, unlink, mktemp, getenv...) use the ANSI code page of the system.

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <wchar.h>
#include <windows.h>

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

// Converts a wide path to UTF-8 with "/" as the separator, as the player keeps its paths. Returns 0 on success.
static int
_path_from_wide (const wchar_t *w, char *out, size_t size) {
    if (WideCharToMultiByte (CP_UTF8, 0, w, -1, out, (int)size, NULL, NULL) <= 0) {
        if (size > 0) {
            *out = 0;
        }
        return -1;
    }
    for (char *p = out; *p; p++) {
        if (*p == '\\') {
            *p = '/';
        }
    }
    return 0;
}

static int
_is_separator (wchar_t c) {
    return c == L'\\' || c == L'/';
}

static int
_is_directory (const wchar_t *path) {
    DWORD attributes = GetFileAttributesW (path);
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
}

int
win_open (const char *path, int flags, int mode) {
    wchar_t *w = _path_to_wide (path);
    if (!w) {
        errno = EINVAL;
        return -1;
    }
    int fd = _wopen (w, flags, mode & (_S_IREAD | _S_IWRITE));
    free (w);
    return fd;
}

int
win_unlink (const char *path) {
    wchar_t *w = _path_to_wide (path);
    if (!w) {
        errno = EINVAL;
        return -1;
    }
    int res = _wunlink (w);
    free (w);
    return res;
}

int
win_open_temp (const char *prefix, const char *suffix, char *path, size_t size) {
    static volatile LONG counter;
    wchar_t wfolder[MAX_PATH + 2];
    char folder[(MAX_PATH + 2) * 3];

    DWORD length = GetTempPathW (sizeof (wfolder) / sizeof (wfolder[0]), wfolder); // ends with a separator
    if (length == 0 || length >= sizeof (wfolder) / sizeof (wfolder[0])
        || _path_from_wide (wfolder, folder, sizeof (folder)) != 0) {
        errno = ENOENT;
        return -1;
    }

    for (int attempt = 0; attempt < 100; attempt++) {
        int n = snprintf (path, size, "%s%s%lu-%lu%s", folder, prefix, (unsigned long)GetCurrentProcessId (),
            (unsigned long)InterlockedIncrement (&counter), suffix);
        if (n < 0 || (size_t)n >= size) {
            errno = ENAMETOOLONG;
            return -1;
        }
        int fd = win_open (path, _O_WRONLY | _O_CREAT | _O_EXCL | _O_BINARY | _O_NOINHERIT, _S_IREAD | _S_IWRITE);
        if (fd != -1 || errno != EEXIST) {
            return fd;
        }
    }
    return -1;
}

int
win_make_dirs (const char *path) {
    wchar_t *w = _path_to_wide (path);
    if (!w) {
        errno = EINVAL;
        return -1;
    }

    // The root can't be created: "C:\", "\\server\share\", or a single "\"
    wchar_t *p = w;
    if (p[0] == L'\\' && p[1] == L'\\') {
        p += 2;
        for (int part = 0; part < 2; part++) {
            while (*p && !_is_separator (*p)) {
                p++;
            }
            while (_is_separator (*p)) {
                p++;
            }
        }
    }
    else {
        if (p[0] && p[1] == L':') {
            p += 2;
        }
        while (_is_separator (*p)) {
            p++;
        }
    }

    int res = 0;
    while (*p) {
        while (*p && !_is_separator (*p)) {
            p++;
        }
        wchar_t separator = *p;
        *p = 0;
        // The error of a folder which exists depends on the parent folder and its permissions
        if (!CreateDirectoryW (w, NULL)) {
            DWORD err = GetLastError ();
            if (!_is_directory (w)) {
                errno = err == ERROR_ACCESS_DENIED ? EACCES : err == ERROR_ALREADY_EXISTS ? EEXIST : ENOENT;
                res = -1;
                break;
            }
        }
        *p = separator;
        while (_is_separator (*p)) {
            p++;
        }
    }
    free (w);
    return res;
}

int
win_home_dir (char *out, size_t size) {
    const wchar_t *home = _wgetenv (L"USERPROFILE");
    if (!home) {
        if (size > 0) {
            *out = 0;
        }
        return -1;
    }
    return _path_from_wide (home, out, size);
}

int
win_path_exists (const char *path) {
    wchar_t *w = _path_to_wide (path);
    int res = w && GetFileAttributesW (w) != INVALID_FILE_ATTRIBUTES;
    free (w);
    return res;
}

static int
_file_information (const char *path, BY_HANDLE_FILE_INFORMATION *info) {
    wchar_t *w = _path_to_wide (path);
    if (!w) {
        return -1;
    }
    HANDLE file = CreateFileW (w, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS, NULL);
    free (w);
    if (file == INVALID_HANDLE_VALUE) {
        return -1;
    }
    BOOL ok = GetFileInformationByHandle (file, info);
    CloseHandle (file);
    return ok ? 0 : -1;
}

int
win_same_file (const char *path1, const char *path2) {
    BY_HANDLE_FILE_INFORMATION info1;
    BY_HANDLE_FILE_INFORMATION info2;
    return _file_information (path1, &info1) == 0 && _file_information (path2, &info2) == 0
        && info1.dwVolumeSerialNumber == info2.dwVolumeSerialNumber && info1.nFileIndexHigh == info2.nFileIndexHigh
        && info1.nFileIndexLow == info2.nFileIndexLow;
}

static int
_copy_or_move (const char *from, const char *to, int move) {
    wchar_t *wfrom = _path_to_wide (from);
    wchar_t *wto = _path_to_wide (to);
    BOOL ok = FALSE;
    if (wfrom && wto) {
        ok = move ? MoveFileExW (wfrom, wto, MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED | MOVEFILE_WRITE_THROUGH)
                  : CopyFileW (wfrom, wto, FALSE);
    }
    free (wfrom);
    free (wto);
    return ok ? 0 : -1;
}

int
win_copy_file (const char *from, const char *to) {
    return _copy_or_move (from, to, 0);
}

int
win_move_file (const char *from, const char *to) {
    return _copy_or_move (from, to, 1);
}
