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

// Runs a command line program with a pipe to its standard input. In contrast to popen of the C runtime: the pipe is
// binary, the command line is UTF-8 and doesn't go through cmd.exe, no console window appears, and a program which
// can't be started is an error.

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <wchar.h>
#include <windows.h>
#include "../platformprocess.h"

struct platform_process_s {
    HANDLE process;
    int stdin_fd;
};

int
platform_escape_path_arg (const char *path, char *out, size_t size) {
    int is_url = strstr (path, "://") != NULL;
    size_t n = 0;
    size_t backslashes = 0; // the number of them right before the current character

    for (const char *p = path;; p++) {
        char c = *p == '/' && !is_url ? '\\' : *p;
        if (c == '"' || (c > 0 && c < ' ')) {
            // No file has such a name, but a playlist or a tag can contain it. There is no way to escape a quote which
            // both cmd.exe and other programs understand: cmd.exe would execute the text after it.
            break;
        }
        if (c == '\\') {
            backslashes++;
        }
        else {
            // The end of the path is followed by a quote, which needs doubled backslashes before it
            size_t add = c == 0 ? backslashes : 0;
            if (n + add >= size) {
                break;
            }
            memset (out + n, '\\', add);
            n += add;
            backslashes = 0;
        }
        if (n + 1 > size) {
            break;
        }
        out[n++] = c;
        if (!c) {
            return 0;
        }
    }
    if (size > 0) {
        *out = 0;
    }
    return -1;
}

const char *
platform_native_path (const char *path, char *buffer, size_t size) {
    // The name of a file has no quotes, and no separator at its end: only the separators change
    return platform_escape_path_arg (path, buffer, size) == 0 ? buffer : NULL;
}

int
platform_open_temp (const char *prefix, const char *suffix, char *path, size_t size) {
    static volatile LONG counter;
    wchar_t wfolder[MAX_PATH + 2];
    char folder[(MAX_PATH + 2) * 3];

    DWORD length = GetTempPathW (sizeof (wfolder) / sizeof (wfolder[0]), wfolder); // ends with a separator
    if (length == 0 || length >= sizeof (wfolder) / sizeof (wfolder[0])
        || WideCharToMultiByte (CP_UTF8, 0, wfolder, -1, folder, sizeof (folder), NULL, NULL) <= 0) {
        errno = ENOENT;
        return -1;
    }
    for (char *p = folder; *p; p++) {
        if (*p == '\\') {
            *p = '/';
        }
    }

    for (int attempt = 0; attempt < 100; attempt++) {
        int n = snprintf (path, size, "%s%s%lu-%lu%s", folder, prefix, (unsigned long)GetCurrentProcessId (),
            (unsigned long)InterlockedIncrement (&counter), suffix);
        if (n < 0 || (size_t)n >= size) {
            errno = ENAMETOOLONG;
            return -1;
        }
        int fd = platform_open (path, _O_WRONLY | _O_CREAT | _O_EXCL | _O_NOINHERIT, _S_IREAD | _S_IWRITE);
        if (fd != -1 || errno != EEXIST) {
            return fd;
        }
    }
    return -1;
}

static BOOL
_create_process (wchar_t *cmdline, HANDLE input, HANDLE output, PROCESS_INFORMATION *info) {
    // Only these handles are inherited, not every inheritable one of the player: the program could keep files of other
    // threads open.
    HANDLE inherited[] = { input, output };
    SIZE_T size = 0;
    InitializeProcThreadAttributeList (NULL, 1, 0, &size);
    LPPROC_THREAD_ATTRIBUTE_LIST attributes = malloc (size);
    if (!attributes) {
        return FALSE;
    }
    if (!InitializeProcThreadAttributeList (attributes, 1, 0, &size)) {
        free (attributes);
        return FALSE;
    }

    BOOL ok = UpdateProcThreadAttribute (attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherited,
        sizeof (inherited), NULL, NULL);
    if (ok) {
        STARTUPINFOEXW startup;
        memset (&startup, 0, sizeof (startup));
        startup.StartupInfo.cb = sizeof (startup);
        startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
        startup.StartupInfo.hStdInput = input;
        startup.StartupInfo.hStdOutput = output;
        startup.StartupInfo.hStdError = output;
        startup.lpAttributeList = attributes;
        ok = CreateProcessW (NULL, cmdline, NULL, NULL, TRUE, CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT, NULL,
            NULL, &startup.StartupInfo, info);
    }
    DeleteProcThreadAttributeList (attributes);
    free (attributes);
    return ok;
}

struct platform_process_s *
platform_process_start (const char *cmdline) {
    struct platform_process_s *process = calloc (1, sizeof (struct platform_process_s));
    int length = MultiByteToWideChar (CP_UTF8, 0, cmdline, -1, NULL, 0);
    wchar_t *wcmdline = length > 0 ? malloc (length * sizeof (wchar_t)) : NULL;
    if (!process || !wcmdline) {
        free (process);
        free (wcmdline);
        return NULL;
    }
    MultiByteToWideChar (CP_UTF8, 0, cmdline, -1, wcmdline, length);

    SECURITY_ATTRIBUTES inheritable = { sizeof (inheritable), NULL, TRUE };
    HANDLE read_end = NULL;
    HANDLE write_end = NULL;
    HANDLE output = CreateFileW (L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &inheritable,
        OPEN_EXISTING, 0, NULL);
    PROCESS_INFORMATION info;

    process->stdin_fd = -1;
    // The program sees the end of its input only when nobody else has the writing end: it isn't inheritable
    if (output != INVALID_HANDLE_VALUE && CreatePipe (&read_end, &write_end, NULL, 65536)
        && SetHandleInformation (read_end, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT)) {
        process->stdin_fd = _open_osfhandle ((intptr_t)write_end, _O_WRONLY | _O_BINARY | _O_NOINHERIT);
        if (process->stdin_fd != -1) {
            write_end = NULL; // belongs to the file descriptor now
            if (_create_process (wcmdline, read_end, output, &info)) {
                CloseHandle (info.hThread);
                process->process = info.hProcess;
            }
        }
    }

    if (output != INVALID_HANDLE_VALUE) {
        CloseHandle (output);
    }
    if (read_end) {
        CloseHandle (read_end);
    }
    if (write_end) {
        CloseHandle (write_end);
    }
    free (wcmdline);

    if (!process->process) {
        if (process->stdin_fd != -1) {
            _close (process->stdin_fd);
        }
        free (process);
        return NULL;
    }
    return process;
}

int
platform_process_stdin (struct platform_process_s *process) {
    return process->stdin_fd;
}

int
platform_process_finish (struct platform_process_s *process) {
    DWORD code = 0;
    _close (process->stdin_fd);
    if (WaitForSingleObject (process->process, INFINITE) != WAIT_OBJECT_0
        || !GetExitCodeProcess (process->process, &code)) {
        code = (DWORD)-1;
    }
    CloseHandle (process->process);
    free (process);
    return (int)code;
}
