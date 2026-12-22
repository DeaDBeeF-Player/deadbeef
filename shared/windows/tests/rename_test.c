/*
    Test of shared/windows/rename.c (rename_windows). Built with mingw and run under Wine or Windows by run-wine.sh.
    Exit code: 0 pass, 1 failed check.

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
#include <string.h>
#include <errno.h>
#include <windows.h>
#include "../rename.c"

#define SIZE 65536
#define WRITERS 4
#define ITERATIONS 150

static int failures;
static char dir[MAX_PATH];
static char target[MAX_PATH];
static volatile LONG stop_reader;
static volatile LONG rename_failures;
static volatile LONG bad_reads;
static volatile LONG good_reads;

#define CHECK(cond, ...) \
    do { \
        if (!(cond)) { \
            printf ("FAIL line %d: %s: ", __LINE__, #cond); \
            printf (__VA_ARGS__); \
            printf ("\n"); \
            failures++; \
        } \
    } while (0)

static int
write_file (const char *path, char fill, size_t size) {
    FILE *fp = fopen (path, "wb");
    if (!fp) {
        return -1;
    }
    char *buf = malloc (size);
    memset (buf, fill, size);
    size_t w = fwrite (buf, 1, size, fp);
    free (buf);
    return (fclose (fp) == 0 && w == size) ? 0 : -1;
}

static DWORD WINAPI
writer_thread (void *p) {
    int id = (int)(intptr_t)p;
    char tmp[MAX_PATH];
    snprintf (tmp, sizeof (tmp), "%s\\w%d.tmp", dir, id);
    for (int i = 0; i < ITERATIONS; i++) {
        char fill = (char)('a' + (id * 7 + i) % 26);
        if (write_file (tmp, fill, SIZE) != 0) {
            InterlockedIncrement (&rename_failures);
            continue;
        }
        // forward slashes in the destination, like the player's paths
        if (rename_windows (tmp, target) != 0) {
            printf ("rename failed: errno %d, Win32 error %u\n", errno, rename_windows_last_error ());
            InterlockedIncrement (&rename_failures);
        }
    }
    return 0;
}

// Opens the target with sharing which doesn't allow delete or replace, like an indexer or an antivirus scan would,
// and checks that the content is always complete.
static DWORD WINAPI
reader_thread (void *p) {
    while (!stop_reader) {
        HANDLE h = CreateFileA (target, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
        if (h == INVALID_HANDLE_VALUE) {
            Sleep (1);
            continue;
        }
        static char buf[SIZE + 1];
        DWORD n = 0;
        ReadFile (h, buf, sizeof (buf), &n, NULL);
        int ok = n == SIZE;
        for (DWORD i = 1; ok && i < n; i++) {
            if (buf[i] != buf[0]) {
                ok = 0;
            }
        }
        if (!ok) {
            printf ("incomplete read: %lu bytes, first byte %d\n", n, n ? buf[0] : -1);
        }
        InterlockedIncrement (ok ? &good_reads : &bad_reads);
        Sleep (3); // hold it open for a moment
        CloseHandle (h);
        Sleep (1);
    }
    return 0;
}

static DWORD WINAPI
closer_thread (void *p) {
    Sleep (300);
    CloseHandle ((HANDLE)p);
    return 0;
}

int
main (void) {
    char base[MAX_PATH];
    GetTempPathA (sizeof (base), base);
    snprintf (dir, sizeof (dir), "%srename_test_%lu", base, GetCurrentProcessId ());
    CreateDirectoryA (dir, NULL);
    snprintf (target, sizeof (target), "%s\\config", dir);
    for (char *c = target; *c; c++) {
        // use forward slashes in the destination
        if (*c == '\\' && c > target + 3) {
            *c = '/';
        }
    }

    char a[MAX_PATH], b[MAX_PATH];

    // 1. destination doesn't exist
    snprintf (a, sizeof (a), "%s\\a.tmp", dir);
    CHECK (write_file (a, 'x', 10) == 0, "write");
    CHECK (rename_windows (a, target) == 0, "rename to new: errno %d", errno);
    // 2. destination exists
    CHECK (write_file (a, 'y', 20) == 0, "write");
    CHECK (rename_windows (a, target) == 0, "rename over existing: errno %d, Win32 error %u", errno, rename_windows_last_error ());
    {
        FILE *fp = fopen (target, "rb");
        char buf[64];
        size_t n = fp ? fread (buf, 1, sizeof (buf), fp) : 0;
        if (fp) {
            fclose (fp);
        }
        CHECK (n == 20 && buf[0] == 'y', "content after replace: %d bytes", (int)n);
    }
    CHECK (GetFileAttributesA (a) == INVALID_FILE_ATTRIBUTES, "source must be gone");
    // 3. missing source: errno is set, not left stale
    errno = EBADF;
    snprintf (b, sizeof (b), "%s\\missing.tmp", dir);
    CHECK (rename_windows (b, target) == -1, "missing source");
    CHECK (errno == ENOENT, "errno for missing source is %d", errno);
    CHECK (rename_windows_last_error () == ERROR_FILE_NOT_FOUND, "Win32 error %u", rename_windows_last_error ());
    // 4. destination in a folder which doesn't exist yet
    snprintf (b, sizeof (b), "%s\\sub\\file", dir);
    CHECK (write_file (a, 'z', 5) == 0, "write");
    CHECK (rename_windows (a, b) == 0, "rename into new folder: errno %d", errno);
    // 5. destination held open without delete sharing, released after a while: the retry must succeed
    {
        CHECK (write_file (a, 'q', 7) == 0, "write");
        HANDLE h = CreateFileA (target, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
        CHECK (h != INVALID_HANDLE_VALUE, "open");
        DWORD t0 = GetTickCount ();
        HANDLE closer = CreateThread (NULL, 0, closer_thread, h, 0, NULL);
        CHECK (rename_windows (a, target) == 0, "rename of a held file: errno %d, Win32 error %u", errno, rename_windows_last_error ());
        printf ("held-file rename took %lu ms\n", GetTickCount () - t0);
        WaitForSingleObject (closer, 5000);
    }

    // 6. concurrent writers against a reader holding the file open
    CHECK (write_file (a, 'A', SIZE) == 0, "write");
    CHECK (rename_windows (a, target) == 0, "initial content: errno %d", errno);
    HANDLE threads[WRITERS + 1];
    threads[WRITERS] = CreateThread (NULL, 0, reader_thread, NULL, 0, NULL);
    for (int i = 0; i < WRITERS; i++) {
        threads[i] = CreateThread (NULL, 0, writer_thread, (void *)(intptr_t)i, 0, NULL);
    }
    WaitForMultipleObjects (WRITERS, threads, TRUE, 120000);
    stop_reader = 1;
    WaitForSingleObject (threads[WRITERS], 10000);
    printf ("renames failed: %ld, reads good: %ld bad: %ld\n", (long)rename_failures, (long)good_reads, (long)bad_reads);
    CHECK (rename_failures == 0, "%ld renames failed", (long)rename_failures);
    CHECK (bad_reads == 0, "%ld incomplete reads", (long)bad_reads);

    printf (failures ? "FAILED\n" : "PASSED\n");
    return failures ? 1 : 0;
}
