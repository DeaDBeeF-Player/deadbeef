/*
    shared/windows/fopen.c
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
#include <fcntl.h>
#include <io.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <dlfcn.h>
#include <windows.h>
#include "utils.h"

// Altered from the original: the fallback fopen is that of the C runtime which the program is built for, since the
// caller reads and closes the FILE * with that one.
#ifdef _UCRT
#define SYSTEM_CRT_DLL "ucrtbase.dll"
#else
#define SYSTEM_CRT_DLL "msvcrt.dll"
#endif

char dlopened = 0;
void *dlhandle =0;
// pointer to default fopen, dynamically loaded
FILE *(*fopen_sys)(const char*, const char *);

// Altered from the original: a file which is opened only for reading can be deleted or moved while it's open, as on other
// systems. This is for the file which is playing. The one of the C runtime doesn't allow that. Returns NULL when the mode is
// another one ("r", "rb" and "rt" are known here), or when the file can't be opened.
//
// Files for writing aren't opened like this: nobody should delete a file while it's being written, since the data would be
// lost without an error.
static FILE *
_open_for_reading (const wchar_t *filename, const wchar_t *mode) {
    int flags = _O_RDONLY;
    if (!wcscmp (mode, L"rb")) {
        flags |= _O_BINARY;
    }
    else if (!wcscmp (mode, L"rt")) {
        flags |= _O_TEXT;
    }
    else if (!wcscmp (mode, L"r")) {
        flags |= _fmode == _O_BINARY ? _O_BINARY : _O_TEXT;
    }
    else {
        return NULL;
    }

    // apart from FILE_SHARE_DELETE this is what the C runtime does; child processes inherit its files too
    SECURITY_ATTRIBUTES inheritable = { sizeof (inheritable), NULL, TRUE };
    HANDLE file = CreateFileW (filename, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        &inheritable, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return NULL;
    }
    int fd = _open_osfhandle ((intptr_t)file, flags);
    if (fd == -1) {
        CloseHandle (file);
        return NULL;
    }
    FILE *res = _wfdopen (fd, mode);
    if (!res) {
        _close (fd);
    }
    return res;
}

FILE * fopen (const char *filename, const char *mode) {
    char filename_c[strlen(filename)+1];
    strcpy(filename_c, filename);
    // convert any '/' characters to '\\'
    {
        char * slash;
        while ((slash = strrchr(filename_c, '/')))
            *slash = '\\';
    }
    // convert filename to wchar_t
    wchar_t filename_w[strlen(filename_c)*2+2];
    wchar_t mode_w[strlen(mode)*2+2];
    int ret = win_charset_conv (filename_c, strlen(filename_c)+1, (char *) filename_w, strlen(filename_c)*2+2, "UTF-8", "WCHAR_T");
    int ret2 = win_charset_conv (mode, strlen(mode)+1, (char *) mode_w, strlen(mode)*2+2, "UTF-8", "WCHAR_T");
    if (!dlopened) {
        dlhandle = dlopen (SYSTEM_CRT_DLL, RTLD_LAZY);
        dlopened = 1;
        fopen_sys = (FILE *(*)(const char*, const char*))(dlsym (dlhandle, "fopen"));
    }
    if (ret == -1 || ret2 == -1) {
        if (fopen_sys)
            return (fopen_sys) (filename_c, mode);
        return NULL;
    }
    else {
        FILE *file = _open_for_reading (filename_w, mode_w);
        if (!file) {
            // also after a failure: it sets errno
            file = _wfopen (filename_w, mode_w);
        }
        if (!file) {
            if (fopen_sys)
                return (fopen_sys) (filename_c, mode);
            return NULL;
        }
        else
            return file;
    }
}
