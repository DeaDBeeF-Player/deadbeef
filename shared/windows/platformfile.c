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

// The functions of the C runtime with the same purpose (open, unlink, getenv...) use the ANSI code page of the system.

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <wchar.h>
#include <windows.h>
#include "../platformfile.h"

_Static_assert (PATH_MAX >= (MAX_PATH - 1) * 3 + 1, "PATH_MAX has to be the one of mingw32_layer.h, for UTF-8");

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
platform_open (const char *path, int flags, int mode) {
    wchar_t *w = _path_to_wide (path);
    if (!w) {
        errno = EINVAL;
        return -1;
    }
    // A new file is never made read-only: unlike on other systems, it couldn't be renamed over or deleted then
    int fd = _wopen (w, flags | _O_BINARY, _S_IREAD | _S_IWRITE);
    free (w);
    return fd;
}

int
platform_unlink (const char *path) {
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
platform_make_dirs (char *path) {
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
platform_home_dir (char *out, size_t size) {
    const wchar_t *home = _wgetenv (L"USERPROFILE");
    if (!home) {
        if (size > 0) {
            *out = 0;
        }
        return -1;
    }
    return _path_from_wide (home, out, size);
}

char *
platform_getenv_path (const char *name) {
    wchar_t wname[100];
    if (MultiByteToWideChar (CP_UTF8, 0, name, -1, wname, sizeof (wname) / sizeof (wname[0])) <= 0) {
        return NULL;
    }
    const wchar_t *value = _wgetenv (wname);
    if (!value) {
        return NULL;
    }
    size_t size = wcslen (value) * 3 + 1;
    char *out = malloc (size);
    if (out && _path_from_wide (value, out, size) != 0) {
        free (out);
        return NULL;
    }
    return out;
}

int
platform_temp_dir (char *out, size_t size) {
    wchar_t folder[MAX_PATH + 2];
    const wchar_t *tmp = _wgetenv (L"TMPDIR");
    if (!tmp) {
        DWORD length = GetTempPathW (sizeof (folder) / sizeof (folder[0]), folder); // ends with a separator
        if (length == 0 || length >= sizeof (folder) / sizeof (folder[0])) {
            if (size > 0) {
                *out = 0;
            }
            return -1;
        }
        folder[length - 1] = 0;
        tmp = folder;
    }
    return _path_from_wide (tmp, out, size);
}

int
platform_is_local_path (const char *path) {
    int is_letter = (path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z');
    return (is_letter && path[1] == ':') || (platform_is_separator (path[0]) && path[1] == path[0]);
}

int
platform_is_separator (char c) {
    return c == '/' || c == '\\';
}

char *
platform_last_separator (const char *path) {
    char *slash = strrchr (path, '/');
    char *backslash = strrchr (path, '\\');
    return backslash && (!slash || backslash > slash) ? backslash : slash;
}

void
platform_path_as_subfolder (const char *path, char *out, size_t size) {
    // The drive ("C:/Music") or the server ("//server/share/Music") become folders
    while (platform_is_separator (*path)) {
        path++;
    }
    size_t n = 0;
    if (*path && size > 1) {
        out[n++] = '/';
    }
    for (; *path && n + 1 < size; path++) {
        if (*path != ':') {
            out[n++] = *path;
        }
    }
    out[n] = 0;
}

int
platform_is_file_name_allowed (const char *name) {
    for (const unsigned char *p = (const unsigned char *)name; *p; p++) {
        if (*p < 0x20 || strchr ("<>:\"/\\|?*", *p)) {
            return 0;
        }
    }
    return *name && strcmp (name, ".") && strcmp (name, "..");
}

int
platform_path_exists (const char *path) {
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
platform_path_fits (const char *path) {
    wchar_t *w = _path_to_wide (path);
    if (!w) {
        return 0;
    }
    int fits = wcslen (w) < MAX_PATH; // MAX_PATH includes the final 0
    int name_length = 0;
    for (const wchar_t *p = w; *p && fits; p++) {
        name_length = _is_separator (*p) ? 0 : name_length + 1;
        fits = name_length <= 255;
    }
    free (w);
    return fits;
}

int
platform_may_replace_file (const char *path) {
    return 1;
}

int
platform_temp_path_for (const char *path, const char *suffix, char *out, size_t size) {
    int length = snprintf (out, size, "%s%s", path, suffix);
    if (length >= 0 && (size_t)length < size && platform_path_fits (out)) {
        return 0;
    }

    // the threads and processes which save files in the same folder start with different numbers
    static volatile LONG counter;
    const char *separator = platform_last_separator (path);
    int folder_length = separator ? (int)(separator + 1 - path) : 0;
    unsigned number = GetCurrentProcessId () * 251 + (unsigned)InterlockedIncrement (&counter);
    for (int i = 0; i < 1000 && platform_path_fits (path); i++) {
        length = snprintf (out, size, "%.*sddb%05x.tmp", folder_length, path, (number + i) & 0xfffff);
        if (length < 0 || (size_t)length >= size || !platform_path_fits (out)) {
            break;
        }
        if (!platform_path_exists (out)) {
            return 0;
        }
    }
    *out = 0;
    return -1;
}

int
platform_resolve_link (const char *path, char *out, size_t size) {
    if (strlen (path) >= size) {
        *out = 0;
        return -1;
    }
    strcpy (out, path);
    return 0;
}

void
platform_copy_permissions (const char *from, const char *to) {
}

int
platform_same_file (const char *path1, const char *path2) {
    BY_HANDLE_FILE_INFORMATION info1;
    BY_HANDLE_FILE_INFORMATION info2;
    return _file_information (path1, &info1) == 0 && _file_information (path2, &info2) == 0
        && info1.dwVolumeSerialNumber == info2.dwVolumeSerialNumber && info1.nFileIndexHigh == info2.nFileIndexHigh
        && info1.nFileIndexLow == info2.nFileIndexLow;
}
