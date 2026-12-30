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

// Test of plugins/shellexec on Windows: it runs custom commands which create files, through the actions of the plugin,
// and checks that the files are there under their names. The core is replaced by the few functions which the plugin
// calls. Run on Windows. Built with mingw and the flags of the player (-D_FILE_OFFSET_BITS=64 -D_GNU_SOURCE
// -D_POSIX_C_SOURCE -include ../mingw32_layer.h) from this file, shellexec.c, shellexecutil.c and ../utils.c, linked
// with jansson, shlwapi and shell32.
// Everything is created in a new folder in %TEMP% and removed at the end. Exit code: 0 pass, 1 failed check.

#include <locale.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>
#include <deadbeef/deadbeef.h>
#include "../../../plugins/shellexec/shellexec.h"

DB_plugin_t *
shellexec_load (DB_functions_t *api);

#define LONG_SIZE 50000

static int failures;
static int log_lines;
static char folder[1000]; // UTF-8, with backslashes
static const char *track_path;

// pl_format_title_escaped, only %F: the path in quotes, cut when it doesn't fit, as the one of the core does
static int
fake_format_title_escaped (DB_playItem_t *it, int idx, char *s, int size, int id, const char *fmt) {
    static char full[LONG_SIZE * 2];
    const char *field = strstr (fmt, "%F");
    if (field) {
        snprintf (full, sizeof (full), "%.*s'%s'%s", (int)(field - fmt), fmt, track_path, field + 2);
    }
    else {
        snprintf (full, sizeof (full), "%s", fmt);
    }
    snprintf (s, size, "%s", full);
    return (int)strlen (s);
}

// pl_format_title, only for the field %F
static int
fake_format_title (DB_playItem_t *it, int idx, char *s, int size, int id, const char *fmt) {
    snprintf (s, size, "%s", strcmp (fmt, "%F") ? "" : track_path);
    return (int)strlen (s);
}

static void
fake_log (const char *fmt, ...) {
    va_list args;
    va_start (args, fmt);
    printf ("    log: ");
    vprintf (fmt, args);
    va_end (args);
    log_lines++;
}

static DB_playItem_t *
fake_get_playing_track (void) {
    static DB_playItem_t track;
    return &track;
}

static void
fake_item_unref (DB_playItem_t *it) {
}

static DB_functions_t api = {
    .pl_format_title = fake_format_title,
    .pl_format_title_escaped = fake_format_title_escaped,
    .log = fake_log,
    .streamer_get_playing_track_safe = fake_get_playing_track,
    .pl_item_unref = fake_item_unref,
};

static wchar_t *
wide (const char *s) {
    static wchar_t w[2000];
    MultiByteToWideChar (CP_UTF8, 0, s, -1, w, 2000);
    return w;
}

// the commands of the track actions run in the background
static int
file_appears (const char *path, int milliseconds) {
    for (int t = 0; t <= milliseconds; t += 100) {
        if (GetFileAttributesW (wide (path)) != INVALID_FILE_ATTRIBUTES) {
            return 1;
        }
        Sleep (100);
    }
    return 0;
}

static void
check (const char *what, int ok) {
    printf ("%s: %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) {
        failures++;
    }
}

static void
run_action (DB_plugin_t *plugin, const char *command, int ctx) {
    static Shx_action_t *action;
    if (!action) {
        action = ((Shx_plugin_t *)plugin)->action_add ();
        action->parent.title = "test";
    }
    action->shcommand = command;
    action->parent.callback2 ((DB_plugin_action_t *)action, ctx);
}

// The command of a track: "copy /y nul %F" creates the file of the track
static void
test_track (DB_plugin_t *plugin, const char *what, const char *name) {
    static char path[2000];
    snprintf (path, sizeof (path), "%s\\%s", folder, name);
    track_path = path;
    run_action (plugin, "copy /y nul %F", DDB_ACTION_CTX_NOWPLAYING);
    check (what, file_appears (path, 5000));
}

// A command without a track, from the main menu
static void
test_main_menu (DB_plugin_t *plugin, const char *what, const char *name) {
    static char path[2000];
    static char command[2100];
    snprintf (path, sizeof (path), "%s\\%s", folder, name);
    snprintf (command, sizeof (command), "copy /y nul \"%s\"", path);
    run_action (plugin, command, DDB_ACTION_CTX_MAIN);
    check (what, file_appears (path, 5000));
}

// "copy ... & rem aaaa...": the comment makes the command long. A command which is cut would still create the file.
static void
test_long (DB_plugin_t *plugin, const char *what, const char *name, int ctx, int length, int runs) {
    static char path[2000];
    static char command[LONG_SIZE + 3000];
    snprintf (path, sizeof (path), "%s\\%s", folder, name);
    track_path = path;
    if (ctx == DDB_ACTION_CTX_MAIN) {
        snprintf (command, sizeof (command), "copy /y nul \"%s\" & rem ", path);
    }
    else {
        strcpy (command, "copy /y nul %F & rem ");
    }
    size_t l = strlen (command);
    memset (command + l, 'a', length);
    command[l + length] = 0;

    int lines = log_lines;
    run_action (plugin, command, ctx);
    if (runs) {
        check (what, file_appears (path, 5000));
    }
    else {
        check (what, !file_appears (path, 3000) && log_lines > lines);
    }
}

static void
list_and_remove_folder (void) {
    wchar_t pattern[1100];
    swprintf (pattern, 1100, L"%ls\\*", wide (folder));
    WIN32_FIND_DATAW data;
    HANDLE h = FindFirstFileW (pattern, &data);
    printf ("\nFiles which the commands created:\n");
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                continue;
            }
            char name[1000];
            WideCharToMultiByte (CP_UTF8, 0, data.cFileName, -1, name, sizeof (name), NULL, NULL);
            printf ("    %s\n", name);
            wchar_t path[1400];
            swprintf (path, 1400, L"%ls\\%ls", wide (folder), data.cFileName);
            DeleteFileW (path);
        } while (FindNextFileW (h, &data));
        FindClose (h);
    }
    RemoveDirectoryW (wide (folder));
}

int
main (void) {
    setlocale (LC_ALL, ""); // as the player does
    setvbuf (stdout, NULL, _IONBF, 0);
    SetConsoleOutputCP (CP_UTF8);

    wchar_t temp[MAX_PATH];
    wchar_t wfolder[MAX_PATH + 40];
    GetTempPathW (MAX_PATH, temp);
    swprintf (wfolder, MAX_PATH + 40, L"%lsddb_shellexec_test_%lu", temp, GetCurrentProcessId ());
    if (!CreateDirectoryW (wfolder, NULL)) {
        printf ("can't create the test folder\n");
        return 1;
    }
    WideCharToMultiByte (CP_UTF8, 0, wfolder, -1, folder, sizeof (folder), NULL, NULL);
    printf ("ANSI code page of this system: %u\n\n", GetACP ());

    DB_plugin_t *plugin = shellexec_load (&api);

    test_track (plugin, "track command, Latin name", "plain name.marker");
    test_track (plugin, "track command, Japanese name", "\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e \xe3\x83\x86\xe3\x82\xb9\xe3\x83\x88.marker");
    test_track (plugin, "track command, Cyrillic name", "\xd0\x9f\xd1\x80\xd0\xb8\xd0\xb2\xd0\xb5\xd1\x82 \xd0\xbc\xd0\xb8\xd1\x80.marker");

    // 80 characters of 3 bytes each
    char long_name[300] = "";
    for (int i = 0; i < 80; i++) {
        strcat (long_name, "\xe9\x95\xb7");
    }
    strcat (long_name, ".marker");
    test_track (plugin, "track command, long Japanese name", long_name);

    test_main_menu (plugin, "main menu command, Japanese name", "\xe3\x83\xa1\xe3\x83\x8b\xe3\x83\xa5\xe3\x83\xbc.marker");
    test_main_menu (plugin, "main menu command, Cyrillic name", "\xd0\xbc\xd0\xb5\xd0\xbd\xd1\x8e.marker");

    test_long (plugin, "track command of 5000 characters runs", "long-ok.marker", DDB_ACTION_CTX_NOWPLAYING, 5000, 1);
    test_long (plugin, "main menu command of 5000 characters runs", "long-ok-menu.marker", DDB_ACTION_CTX_MAIN, 5000, 1);
    test_long (plugin, "track command of 9000 characters is refused with a log line", "too-long.marker",
        DDB_ACTION_CTX_NOWPLAYING, 9000, 0);
    test_long (plugin, "track command of 50000 characters is refused with a log line", "too-long-2.marker",
        DDB_ACTION_CTX_NOWPLAYING, LONG_SIZE, 0);
    test_long (plugin, "main menu command of 9000 characters is refused with a log line", "too-long-menu.marker",
        DDB_ACTION_CTX_MAIN, 9000, 0);

    list_and_remove_folder ();

    printf ("\n%s, %d failed\n", failures ? "FAILED" : "PASSED", failures);
    return failures ? 1 : 0;
}
