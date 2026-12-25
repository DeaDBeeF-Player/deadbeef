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

// Test of the functions of mingw32_layer.h which replace those of the C runtime. Built with mingw, with the layer
// included first as in the player, and run under Wine or Windows by run-wine.sh. Exit code: 0 pass, 1 failed check.

#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <utime.h>
#include <windows.h>
#include "../mkdir.c"
#include "../opendir.c"
#include "../rmdir.c"
#include "../stat.c"
#include "../unlink.c"
#include "../utils.c"
#include "../utime.c"

static int failures;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            printf ("FAIL line %d: %s\n", __LINE__, #cond); \
            failures++; \
        } \
    } while (0)

// A date which is neither the one of the creation nor the one of the last access
#define DATE 2000000000

static void
write_file (const char *path, int size) {
    wchar_t *wpath = win_wide_path (path);
    HANDLE file = CreateFileW (wpath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    CHECK (file != INVALID_HANDLE_VALUE);
    DWORD written;
    for (int i = 0; i < size; i++) {
        WriteFile (file, "x", 1, &written, NULL);
    }
    ULARGE_INTEGER date = { .QuadPart = (DATE + 11644473600ULL) * 10000000 };
    FILETIME time = { .dwLowDateTime = date.LowPart, .dwHighDateTime = date.HighPart };
    CHECK (SetFileTime (file, NULL, NULL, &time));
    CloseHandle (file);
    free (wpath);
}

static void
test_file (const char *folder, const char *name) {
    char path[1000];
    struct {
        struct stat st;
        char after[16];
    } s;

    snprintf (path, sizeof (path), "%s/%s", folder, name);
    write_file (path, 5);
    memset (&s, 0x55, sizeof (s));
    CHECK (stat (path, &s.st) == 0);
    CHECK (s.st.st_size == 5);
    CHECK (s.st.st_mtime == DATE);
    CHECK (S_ISREG (s.st.st_mode) && !S_ISDIR (s.st.st_mode));
    CHECK (s.after[0] == 0x55);
    CHECK (lstat (path, &s.st) == 0 && s.st.st_size == 5);

    // an empty file, as the ones which mark missing covers
    write_file (path, 0);
    CHECK (stat (path, &s.st) == 0 && s.st.st_size == 0);

    CHECK (utime (path, NULL) == 0);
    CHECK (stat (path, &s.st) == 0);
    CHECK (llabs ((long long)(s.st.st_mtime - time (NULL))) < 10);

    DIR *dir = opendir (folder);
    CHECK (dir != NULL);
    int found = 0;
    struct dirent *entry;
    while (dir && (entry = readdir (dir))) {
        found += !strcmp (entry->d_name, name);
    }
    CHECK (found == 1);
    CHECK (dir && closedir (dir) == 0);

    CHECK (unlink (path) == 0);
    errno = 0;
    CHECK (stat (path, &s.st) == -1 && errno == ENOENT);
    errno = 0;
    CHECK (unlink (path) == -1 && errno == ENOENT);
    errno = 0;
    CHECK (utime (path, NULL) == -1 && errno == ENOENT);
}

static void
test_folder (const char *folder) {
    char path[1000];
    struct stat st;
    CHECK (stat (folder, &st) == 0 && S_ISDIR (st.st_mode) && !S_ISREG (st.st_mode));
    snprintf (path, sizeof (path), "%s/", folder);
    CHECK (stat (path, &st) == 0 && S_ISDIR (st.st_mode));
    snprintf (path, sizeof (path), "%s/missing", folder);
    errno = 0;
    CHECK (opendir (path) == NULL && errno == ENOENT);

    // a name which is too long for struct dirent in UTF-8 doesn't end the list (Wine can cut it, then it isn't too long)
    snprintf (path, sizeof (path), "%s/", folder);
    for (int i = 0; i < 120; i++) {
        strcat (path, "\xe6\x97\xa5");
    }
    write_file (path, 1);
    snprintf (path + strlen (folder), sizeof (path) - strlen (folder), "/short");
    write_file (path, 1);
    DIR *dir = opendir (folder);
    int count = 0;
    struct dirent *entry;
    while (dir && (entry = readdir (dir))) {
        count += !strcmp (entry->d_name, "short");
    }
    CHECK (count == 1);
    CHECK (dir && closedir (dir) == 0);
    CHECK (unlink (path) == 0);
    path[strlen (folder) + 1] = 0;
    for (int i = 0; i < 120; i++) {
        strcat (path, "\xe6\x97\xa5");
    }
    CHECK (unlink (path) == 0);
}

int
main (void) {
    wchar_t wtemp[MAX_PATH];
    char base[MAX_PATH * 3];
    GetTempPathW (MAX_PATH, wtemp);
    WideCharToMultiByte (CP_UTF8, 0, wtemp, -1, base, sizeof (base), NULL, NULL);
    snprintf (base + strlen (base), sizeof (base) - strlen (base), "ddb-layer-%lu", (unsigned long)GetCurrentProcessId ());

    // "é" is in the ANSI code page of many systems, the others in none together with it
    static const char *const names[] = { "plain", "Jos\xc3\xa9", "\xd0\x9e\xd0\xbb\xd0\xb5\xd0\xba\xd1\x81\xd1\x96\xd0\xb9", "a \xe6\x97\xa5" };
    CHECK (mkdir (base, 0755) == 0);
    for (int i = 0; i < 4; i++) {
        char folder[1000];
        snprintf (folder, sizeof (folder), "%s/%s", base, names[i]);
        CHECK (mkdir (folder, 0755) == 0);
        test_folder (folder);
        for (int j = 0; j < 4; j++) {
            test_file (folder, names[j]);
        }
        CHECK (rmdir (folder) == 0);
    }
    CHECK (rmdir (base) == 0);

    printf (failures ? "%d checks failed\n" : "all checks passed\n", failures);
    return failures ? 1 : 0;
}
