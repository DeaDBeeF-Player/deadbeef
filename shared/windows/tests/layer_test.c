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

// Test of the functions of mingw32_layer.h which replace those of the C runtime, and of platformfile.c. Built with mingw,
// with the layer included first as in the player, and run under Wine or Windows by run-wine.sh. Exit code: 0 pass, 1 failed
// check.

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
#include "../dlopen.c"
#include "../fopen.c"
#include "../mkdir.c"
#include "../mkstemp.c"

// Names which can't exist on the disk of every system on which the tests run are listed by stand-ins of the functions of
// Windows: these, when they are set, or the ones on the disk.
static const wchar_t *const *listed_names;

static BOOL
next_listed_name (wchar_t *name) {
    if (!*listed_names) {
        return FALSE;
    }
    wcscpy (name, *listed_names++);
    return TRUE;
}

static HANDLE
test_find_first (const wchar_t *path, WIN32_FIND_DATAW *data) {
    if (listed_names) {
        return next_listed_name (data->cFileName) ? (HANDLE)&listed_names : INVALID_HANDLE_VALUE;
    }
    return FindFirstFileW (path, data);
}

static BOOL
test_find_next (HANDLE find, WIN32_FIND_DATAW *data) {
    return find == (HANDLE)&listed_names ? next_listed_name (data->cFileName) : FindNextFileW (find, data);
}

static BOOL
test_find_close (HANDLE find) {
    return find == (HANDLE)&listed_names || FindClose (find);
}

static struct _wdirent *
test_wreaddir (_WDIR *dir) {
    static struct _wdirent entry;
    if (listed_names) {
        return next_listed_name (entry.d_name) ? &entry : NULL;
    }
    return _wreaddir (dir);
}

#define FindFirstFileW test_find_first
#define FindNextFileW test_find_next
#define FindClose test_find_close
#define _wreaddir test_wreaddir
#include "../opendir.c"
#include "../scandir.c"
#undef FindFirstFileW
#undef FindNextFileW
#undef FindClose
#undef _wreaddir
#include "../platformfile.c"
#define _path_to_wide _path_to_wide_rename // both files have a static function with this name
#include "../rename.c"
#undef _path_to_wide
#include "../rmdir.c"
#include "../stat.c"
#include "../unlink.c"
#include "../utils.c"
#include "../utime.c"
#include "../../../plugins/artwork/cachepath.c"
#include "../../../plugins/gtkui/converter/presetfiles.c"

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

    // a name which is longer than d_name in UTF-8 doesn't end the list (Wine can cut it, then it isn't longer)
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

static int
reverse_order (const struct dirent **a, const struct dirent **b) {
    return strcmp ((*b)->d_name, (*a)->d_name);
}

static int
is_not_short (const struct dirent *entry) {
    return strcmp (entry->d_name, "short");
}

// The longest names which Windows can have, and one which can't be converted, with others around them
static void
test_long_names (const char *folder) {
    static wchar_t cyrillic[256];
    static wchar_t chinese[256];
    char cyrillic_utf8[256 * 3] = "";
    char chinese_utf8[256 * 3] = "";
    for (int i = 0; i < 255; i++) {
        cyrillic[i] = 0x436;
        chinese[i] = 0x65e5;
        strcat (cyrillic_utf8, "\xd0\xb6");
        strcat (chinese_utf8, "\xe6\x97\xa5");
    }
    const wchar_t *const names[] = { L".", L"..", L"short", cyrillic, L"b\xd83c" L"b", chinese, L"last", NULL };
    const char *const expected[] = { "short", cyrillic_utf8, "b\xef\xbf\xbd" "b", chinese_utf8, "last" };

    listed_names = names;
    struct dirent **namelist = NULL;
    int count = scandir (folder, &namelist, NULL, NULL);
    CHECK (count == 5);
    for (int i = 0; i < count; i++) {
        CHECK (i < 5 && !strcmp (namelist[i]->d_name, expected[i]));
        free (namelist[i]);
    }
    free (namelist);

    // the entries can be sorted and selected
    listed_names = names;
    namelist = NULL;
    count = scandir (folder, &namelist, is_not_short, reverse_order);
    CHECK (count == 4);
    static const int order[] = { 3, 1, 4, 2 };
    for (int i = 0; i < count; i++) {
        CHECK (i < 4 && !strcmp (namelist[i]->d_name, expected[order[i]]));
        free (namelist[i]);
    }
    free (namelist);

    listed_names = names + 2;
    DIR *dir = opendir (folder);
    struct dirent *entry;
    count = 0;
    while (dir && (entry = readdir (dir))) {
        CHECK (count < 5 && !strcmp (entry->d_name, expected[count]));
        count++;
    }
    CHECK (count == 5);
    CHECK (dir && closedir (dir) == 0);
    listed_names = NULL;

    // the same functions with a folder on the disk
    char path[1000];
    snprintf (path, sizeof (path), "%s/short", folder);
    write_file (path, 1);
    count = scandir (folder, &namelist, NULL, NULL);
    CHECK (count == 1 && !strcmp (namelist[0]->d_name, "short"));
    for (int i = 0; i < count; i++) {
        free (namelist[i]);
    }
    free (namelist);
    CHECK (unlink (path) == 0);
}

// The one of dlfcn-win32, which isn't linked here: it gets the ASCII paths, and those which can't be loaded
static int dlopen_calls;

#undef dlopen
void *
dlopen (const char *path, int mode) {
    dlopen_calls++;
    return NULL;
}

// fopen looks for the one of the C runtime with this. Without it a failure is the one of the wide path.
void *
dlsym (void *handle, const char *name) {
    return NULL;
}
#define dlopen(X,Y) win_dlopen(X,Y)

static void
test_dlopen (const char *folder, int is_ascii) {
    char path[1000];
    wchar_t exe[MAX_PATH];
    snprintf (path, sizeof (path), "%s/plugin.dll", folder);
    wchar_t *wpath = win_wide_path (path);
    GetModuleFileNameW (NULL, exe, MAX_PATH);
    CHECK (CopyFileW (exe, wpath, TRUE));

    dlopen_calls = 0;
    void *handle = dlopen (path, 0);
    CHECK (is_ascii ? !handle && dlopen_calls == 1 : handle && dlopen_calls == 0);
    if (handle) {
        CHECK (handle == (void *)GetModuleHandleW (wpath));
        CHECK (FreeLibrary (handle));
    }
    free (wpath);
    CHECK (unlink (path) == 0);
    dlopen_calls = 0;
    CHECK (dlopen (path, 0) == NULL && dlopen_calls == 1);
}

static void
test_temp_file (const char *folder) {
    char path1[1000];
    char path2[1000];
    struct stat st;
    snprintf (path1, sizeof (path1), "%s/ddbXXXXXX", folder);
    strcpy (path2, path1);
    int fd1 = mkstemp (path1);
    int fd2 = mkstemp (path2);
    CHECK (fd1 != -1 && fd2 != -1 && strcmp (path1, path2));
    CHECK (_write (fd1, "a\n", 2) == 2);
    _close (fd1);
    _close (fd2);
    CHECK (stat (path1, &st) == 0 && st.st_size == 2);
    CHECK (unlink (path1) == 0 && unlink (path2) == 0);

    snprintf (path1, sizeof (path1), "%s/missing/ddbXXXXXX", folder);
    CHECK (mkstemp (path1) == -1);
    CHECK (mkstemp (path2) == -1 && errno == EINVAL);
}

// The short path is the same folder. Without short names on the disk it's the long one.
static void
test_short_path (const char *folder) {
    char path[PATH_MAX];
    struct stat st;
    CHECK (path_short (folder, path, sizeof (path)) > 0);
    CHECK (stat (path, &st) == 0 && S_ISDIR (st.st_mode));

    char missing[1000];
    char expected[1000];
    snprintf (missing, sizeof (missing), "%s/missing", folder);
    strcpy (expected, missing);
    for (char *p = expected; *p; p++) {
        *p = *p == '/' ? '\\' : *p;
    }
    CHECK (path_short (missing, missing, sizeof (missing)) > 0 && !strcmp (missing, expected));
}

static void
test_file_names (void) {
    static const char *const allowed[] = { "name", ".name", "a.b", "...", " ", "Jos\xc3\xa9", "\xe6\x97\xa5" };
    for (int i = 0; i < sizeof (allowed) / sizeof (allowed[0]); i++) {
        CHECK (platform_is_file_name_allowed (allowed[i]));
    }
    static const char *const refused[] = {
        "", ".", "..", "a/b", "a\\b", "C:", "a*", "a?", "a\"", "<a", "a>", "a|b", "a\tb", "a\nb", "/", "../a"
    };
    for (int i = 0; i < sizeof (refused) / sizeof (refused[0]); i++) {
        CHECK (!platform_is_file_name_allowed (refused[i]));
    }
}

// The limits of Windows: 259 UTF-16 units for the path, 255 for each name in it
static void
test_path_fits (void) {
    // the last one is a surrogate pair, and has 2 units
    static const struct {
        const char *character;
        int units;
    } chars[] = { { "a", 1 }, { "\xd0\xb6", 1 }, { "\xe6\x97\xa5", 1 }, { "\xf0\x9f\x8e\xb5", 2 } };
    static const struct {
        const char *folder; // with an even number of units left up to the limit, for the surrogate pairs
        int units;
        int fits;
    } paths[] = {
        { "C:/", 254, 1 }, { "C:/", 256, 0 }, { "C:/ab/", 252, 1 }, { "C:/abc/", 252, 1 }, { "C:/abcd/", 252, 0 },
        { "C:\\abc\\", 252, 1 }, { "C:\\abcd\\", 252, 0 }, { "", 254, 1 }, { "", 256, 0 },
    };
    char path[1100];
    for (int i = 0; i < sizeof (chars) / sizeof (chars[0]); i++) {
        for (int j = 0; j < sizeof (paths) / sizeof (paths[0]); j++) {
            strcpy (path, paths[j].folder);
            for (int k = 0; k < paths[j].units; k += chars[i].units) {
                strcat (path, chars[i].character);
            }
            CHECK (platform_path_fits (path) == paths[j].fits);
        }
        // 255 units
        strcat (strcpy (path, "C:/"), "a");
        for (int k = 0; k < 254; k += chars[i].units) {
            strcat (path, chars[i].character);
        }
        CHECK (platform_path_fits (path));
    }
}

static int
folder_has (const char *folder, const char *name) {
    int found = 0;
    DIR *dir = opendir (folder);
    struct dirent *entry;
    while (dir && (entry = readdir (dir))) {
        found += !strcmp (entry->d_name, name);
    }
    if (dir) {
        closedir (dir);
    }
    return found;
}

// The converter saves a preset with its new title, and removes the file with the old one
static void
test_renamed_preset (const char *folder) {
    char old_path[1000];
    char new_path[1000];
    snprintf (old_path, sizeof (old_path), "%s/Old.txt", folder);
    snprintf (new_path, sizeof (new_path), "%s/oLD.txt", folder);

    // upper and lower case: it's the same file, with the old name
    write_file (old_path, 1);
    write_file (new_path, 5);
    CHECK (folder_has (folder, "Old.txt") == 1 && folder_has (folder, "oLD.txt") == 0);
    converter_remove_file_of_renamed_preset (folder, "Old", "oLD");
    struct stat st;
    CHECK (stat (new_path, &st) == 0 && st.st_size == 5);
    // Wine reports success for a rename which only changes the case, but does nothing
    if (!GetProcAddress (GetModuleHandleW (L"ntdll.dll"), "wine_get_version")) {
        CHECK (folder_has (folder, "Old.txt") == 0 && folder_has (folder, "oLD.txt") == 1);
    }

    snprintf (old_path, sizeof (old_path), "%s/New.txt", folder);
    write_file (old_path, 3);
    converter_remove_file_of_renamed_preset (folder, "oLD", "New");
    CHECK (folder_has (folder, "oLD.txt") == 0 && folder_has (folder, "New.txt") == 1);
    CHECK (unlink (old_path) == 0);
}

typedef struct {
    const char *folder;
    char *title;
    int result;
} preset_t;

static int
save_preset (void *context) {
    preset_t *preset = context;
    if (!preset->result) {
        char path[1000];
        snprintf (path, sizeof (path), "%s/%s.txt", preset->folder, preset->title);
        write_file (path, 5);
    }
    return preset->result;
}

// The same with the saving: a preset must never be lost
static void
test_save_preset_with_title (const char *folder) {
    char path[1000];
    struct stat st;
    snprintf (path, sizeof (path), "%s/Old.txt", folder);
    write_file (path, 1);
    preset_t preset = { .folder = folder, .title = strdup ("Old"), .result = -1 };

    CHECK (converter_save_preset_with_title (folder, &preset.title, "New", save_preset, &preset) == -1);
    CHECK (!strcmp (preset.title, "Old"));
    CHECK (stat (path, &st) == 0 && st.st_size == 1);

    // upper and lower case: it's the same file
    preset.result = 0;
    CHECK (converter_save_preset_with_title (folder, &preset.title, "oLD", save_preset, &preset) == 0);
    CHECK (!strcmp (preset.title, "oLD"));
    CHECK (stat (path, &st) == 0 && st.st_size == 5);

    CHECK (converter_save_preset_with_title (folder, &preset.title, "New", save_preset, &preset) == 0);
    CHECK (!strcmp (preset.title, "New"));
    CHECK (stat (path, &st) != 0);
    snprintf (path, sizeof (path), "%s/New.txt", folder);
    CHECK (stat (path, &st) == 0 && st.st_size == 5);
    CHECK (unlink (path) == 0);
    free (preset.title);
}

// Makes folders of up to 60 characters inside of `folder`, and a file in the last one, so that the path has `units` UTF-16
// units. The character has one unit. Returns the number of folders.
static int
make_deep_file (const char *folder, const char *character, int units, char *path, size_t size) {
    int count = 0;
    wchar_t *wfolder = win_wide_path (folder);
    int left = units - (int)wcslen (wfolder);
    free (wfolder);
    snprintf (path, size, "%s", folder);
    while (left > 0) {
        int n = left - 1 > 60 ? 60 : left - 1;
        if (left - 1 - n == 1) {
            n--; // at least one character has to be left for the next name
        }
        strcat (path, "/");
        for (int i = 0; i < n; i++) {
            strcat (path, character);
        }
        left -= n + 1;
        if (left > 0) {
            CHECK (mkdir (path, 0755) == 0);
            count++;
        }
    }
    write_file (path, 5);
    return count;
}

// Then `path` is the folder in which it was made
static void
remove_deep_file (char *path, int folders) {
    CHECK (unlink (path) == 0);
    for (int i = 0; i < folders; i++) {
        *strrchr (path, '/') = 0;
        CHECK (rmdir (path) == 0);
    }
    *strrchr (path, '/') = 0;
}

static void
test_realpath (const char *folder) {
    char path[1000];
    char resolved[PATH_MAX];
    // the path of the player is resolved first, that call gives the short path
    CHECK (realpath (folder, resolved) != NULL);

    // the last two need more than 260 bytes in UTF-8
    static const struct {
        int units;
        const char *character;
    } paths[] = { { 100, "a" }, { 120, "a" }, { 200, "a" }, { 259, "a" }, { 250, "\xd0\xb6" }, { 250, "\xe6\x97\xa5" } };
    for (int i = 0; i < sizeof (paths) / sizeof (paths[0]); i++) {
        int folders = make_deep_file (folder, paths[i].character, paths[i].units, path, sizeof (path));
        char expected[1000];
        strcpy (expected, path);
        for (char *p = expected; *p; p++) {
            *p = *p == '\\' ? '/' : *p;
        }
        CHECK (realpath (path, resolved) == resolved && !strcmp (resolved, expected));
        char *allocated = realpath (path, NULL);
        CHECK (allocated && !strcmp (allocated, expected));
        free (allocated);
        remove_deep_file (path, folders);
        CHECK (realpath (path, resolved) != NULL);
        strcat (path, "/missing");
        CHECK (realpath (path, resolved) == NULL);
    }

    // longer than any buffer
    static char endless[40000];
    memset (endless, 'a', sizeof (endless) - 1);
    CHECK (realpath (endless, resolved) == NULL);
}

static int
path_units (const char *path) {
    wchar_t *w = win_wide_path (path);
    int units = (int)wcslen (w);
    free (w);
    return units;
}

// The temporary file is next to the file, and is renamed to it, also when there is no space for the suffix
static void
test_temp_path (const char *folder) {
    static const char *const characters[] = { "a", "\xd0\xb6", "\xe6\x97\xa5" };
    char path[1000];
    char temp[PATH_MAX];
    char second[PATH_MAX];
    struct stat st;

    snprintf (path, sizeof (path), "%s/name", folder);
    CHECK (platform_temp_path_for (path, ".temp", temp, sizeof (temp)) == 0);
    CHECK (!strncmp (temp, path, strlen (path)) && !strcmp (temp + strlen (path), ".temp"));
    CHECK (platform_temp_path_for (path, ".temp", temp, strlen (path) + 5) == -1 && !*temp);

    // there's no link to follow
    CHECK (platform_resolve_link (path, temp, sizeof (temp)) == 0 && !strcmp (temp, path));
    CHECK (platform_resolve_link (path, temp, strlen (path) + 1) == 0 && !strcmp (temp, path));
    CHECK (platform_resolve_link (path, temp, strlen (path)) == -1 && !*temp);

    for (int i = 0; i < 3; i++) {
        for (int units = 253; units < 260; units++) {
            int folders = make_deep_file (folder, characters[i], units, path, sizeof (path));
            CHECK (path_units (path) == units);
            int has_suffix = units + 5 < 260;
            // names of up to 12 characters can be as long as the temporary one
            int fits = has_suffix || strlen (strrchr (path, '/') + 1) / strlen (characters[i]) >= 12;
            CHECK (platform_temp_path_for (path, ".temp", temp, sizeof (temp)) == (fits ? 0 : -1));
            if (fits) {
                CHECK (strcmp (temp, path) && path_units (temp) < 260);
                CHECK (!strncmp (temp, path, strrchr (path, '/') + 1 - path) && !strchr (temp + (strrchr (path, '/') + 1 - path), '/'));
                CHECK ((strcmp (temp + strlen (temp) - 5, ".temp") == 0) == has_suffix);
                write_file (temp, 7);
                CHECK (stat (path, &st) == 0 && st.st_size == 5);
                if (!has_suffix) {
                    // a file which exists isn't used
                    CHECK (platform_temp_path_for (path, ".temp", second, sizeof (second)) == 0 && strcmp (temp, second));
                }
                CHECK (rename (temp, path) == 0);
                CHECK (stat (path, &st) == 0 && st.st_size == 7);
            }
            else {
                CHECK (!*temp);
            }
            remove_deep_file (path, folders);
        }
    }

    // a path which is too long itself
    strcpy (path, "C:/");
    memset (path + 3, 'a', 200);
    path[203] = '/';
    memset (path + 204, 'a', 100);
    path[304] = 0;
    CHECK (platform_temp_path_for (path, ".temp", temp, sizeof (temp)) == -1 && !*temp);
}

// A read-only file isn't replaced, and the temporary file, which is made with the mode of the file, can be removed
static void
test_replace_read_only (const char *folder) {
    char path[1000];
    char temp[PATH_MAX];
    struct stat st;

    snprintf (path, sizeof (path), "%s/\xd0\x9e\xd0\xbb\xd1\x8f", folder);
    write_file (path, 5);
    wchar_t *wpath = win_wide_path (path);
    CHECK (SetFileAttributesW (wpath, FILE_ATTRIBUTE_READONLY));
    CHECK (stat (path, &st) == 0 && !(st.st_mode & S_IWUSR));
    CHECK (platform_temp_path_for (path, ".temp", temp, sizeof (temp)) == 0);

    int fd = platform_open (temp, O_CREAT | O_WRONLY, st.st_mode);
    CHECK (fd != -1);
    CHECK (write (fd, "1234567", 7) == 7);
    CHECK (close (fd) == 0);
    errno = 0;
    CHECK (rename (temp, path) == -1 && errno == EACCES);
    CHECK (platform_unlink (temp) == 0);
    CHECK (!platform_path_exists (temp));
    CHECK (stat (path, &st) == 0 && st.st_size == 5 && !(st.st_mode & S_IWUSR));

    CHECK (SetFileAttributesW (wpath, FILE_ATTRIBUTE_NORMAL));
    free (wpath);
    CHECK (platform_unlink (path) == 0);
}

// Opens the file once more, next to the handles which are open, and closes it. Returns 0 or the error code.
static DWORD
open_again (const char *path, DWORD access) {
    wchar_t *wpath = win_wide_path (path);
    HANDLE file = CreateFileW (wpath, access, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
        OPEN_EXISTING, 0, NULL);
    DWORD err = file == INVALID_HANDLE_VALUE ? GetLastError () : 0;
    if (file != INVALID_HANDLE_VALUE) {
        CloseHandle (file);
    }
    free (wpath);
    return err;
}

static void
write_text (const char *path, const char *text) {
    FILE *fp = fopen (path, "wb");
    CHECK (fp && fwrite (text, 1, strlen (text), fp) == strlen (text));
    CHECK (fp && fclose (fp) == 0);
}

static int
file_has_text (const char *path, const char *mode, const char *text) {
    char buf[100];
    FILE *fp = fopen (path, mode);
    size_t n = fp ? fread (buf, 1, sizeof (buf), fp) : 0;
    if (fp) {
        fclose (fp);
    }
    return fp && n == strlen (text) && !memcmp (buf, text, n);
}

static int
is_inheritable (FILE *fp) {
    DWORD flags = 0;
    CHECK (GetHandleInformation ((HANDLE)_get_osfhandle (_fileno (fp)), &flags));
    return (flags & HANDLE_FLAG_INHERIT) != 0;
}

// A file which is open for reading, such as the one which is playing, can be deleted. This only asks for the permission to
// do it. A file which is being written can't be.
static void
test_fopen_sharing (const char *folder, const char *name) {
    static const char *const modes[] = { "r", "rb", "rt", "r+b", "r+", "ab", "a", "wb", "wt", "w+b", "w+t" };
    char path[1000];
    char moved[1000];
    char buf[10];
    snprintf (path, sizeof (path), "%s/%s", folder, name);
    snprintf (moved, sizeof (moved), "%s/moved", folder);

    for (int i = 0; i < sizeof (modes) / sizeof (modes[0]); i++) {
        write_text (path, "1\r\n2\r\n");
        int is_reading = i < 3;
        FILE *fp = fopen (path, modes[i]);
        CHECK (fp != NULL);
        if (!fp) {
            continue;
        }
        CHECK (open_again (path, DELETE) == (is_reading ? 0 : ERROR_SHARING_VIOLATION));
        CHECK (open_again (path, GENERIC_READ) == 0);
        CHECK (open_again (path, GENERIC_WRITE) == 0);
        CHECK (is_inheritable (fp));
        CHECK (fclose (fp) == 0);
        CHECK (open_again (path, DELETE) == 0);
    }

    // moving an open file is what the Recycle Bin does
    write_text (path, "1\r\n2\r\n");
    FILE *fp = fopen (path, "rb");
    CHECK (fp && fread (buf, 1, 2, fp) == 2);
    CHECK (rename (path, moved) == 0);
    CHECK (fp && fread (buf, 1, sizeof (buf), fp) == 4 && !memcmp (buf, "\n2\r\n", 4));
    CHECK (fp && fseek (fp, 0, SEEK_SET) == 0 && fread (buf, 1, sizeof (buf), fp) == 6);

    // the file is replaced while it's open, as when the tags of the playing file are written. Windows can do that since version
    // 10 on NTFS. Wine may refuse it; then both files stay as they were.
    int is_wine = GetProcAddress (GetModuleHandleW (L"ntdll.dll"), "wine_get_version") != NULL;
    write_text (path, "new");
    int res = rename (path, moved);
    CHECK (res == 0 || (is_wine && errno == EACCES));
    printf ("replacing an open file: %s\n", res == 0 ? "possible" : "refused");
    CHECK (fp && fseek (fp, 0, SEEK_SET) == 0 && fread (buf, 1, sizeof (buf), fp) == 6 && !memcmp (buf, "1\r\n2\r\n", 6));
    CHECK (fp && fclose (fp) == 0);
    CHECK (file_has_text (moved, "rb", res == 0 ? "new" : "1\r\n2\r\n"));
    CHECK (res == 0 || unlink (path) == 0);

    // but not while it's being written
    write_text (path, "newer");
    fp = fopen (moved, "r+b");
    CHECK (rename (path, moved) == -1 && errno == EACCES);
    CHECK (fp && fclose (fp) == 0);
    CHECK (file_has_text (moved, "rb", res == 0 ? "new" : "1\r\n2\r\n"));
    CHECK (file_has_text (path, "rb", "newer"));
    CHECK (unlink (path) == 0);
    CHECK (unlink (moved) == 0);
}

// The rest works as in the C runtime
static void
test_fopen_modes (const char *folder) {
    char path[1000];
    char buf[10];
    snprintf (path, sizeof (path), "%s/text", folder);

    write_text (path, "1\r\n2\r\n");
    CHECK (file_has_text (path, "rb", "1\r\n2\r\n"));
    CHECK (file_has_text (path, "rt", "1\n2\n"));
    CHECK (file_has_text (path, "r", _fmode == _O_BINARY ? "1\r\n2\r\n" : "1\n2\n"));

    // a file for reading can't be written, and one for appending is written at its end
    FILE *fp = fopen (path, "rb");
    CHECK (fp && (fputc ('x', fp) == EOF || fflush (fp) == EOF));
    CHECK (fp && ferror (fp));
    if (fp) {
        fclose (fp);
    }
    fp = fopen (path, "ab");
    CHECK (fp && fputc ('3', fp) == '3' && fclose (fp) == 0);
    fp = fopen (path, "r+b");
    CHECK (fp && fputc ('0', fp) == '0' && fclose (fp) == 0);
    CHECK (file_has_text (path, "rb", "0\r\n2\r\n3"));
    fp = fopen (path, "wt");
    CHECK (fp && fputc ('\n', fp) == '\n' && fclose (fp) == 0);
    CHECK (file_has_text (path, "rb", "\r\n"));

    // "x" only makes new files
    errno = 0;
    CHECK (fopen (path, "wbx") == NULL && errno == EEXIST);
    CHECK (unlink (path) == 0);
    fp = fopen (path, "wbx");
    CHECK (fp && fclose (fp) == 0);

    // an empty file, the end of a file
    fp = fopen (path, "rb");
    CHECK (fp && fread (buf, 1, 1, fp) == 0 && feof (fp) && !ferror (fp));
    if (fp) {
        fclose (fp);
    }
    CHECK (unlink (path) == 0);

    static const char *const modes[] = { "r", "rb", "rt", "r+b" };
    for (int i = 0; i < 4; i++) {
        errno = 0;
        CHECK (fopen (path, modes[i]) == NULL && errno == ENOENT);
        errno = 0;
        CHECK (fopen (folder, modes[i]) == NULL && errno == EACCES);
        char missing[1000];
        snprintf (missing, sizeof (missing), "%s/missing/text", folder);
        errno = 0;
        CHECK (fopen (missing, modes[i]) == NULL && errno == ENOENT);

        // somebody else doesn't let others read the file
        wchar_t *wpath = win_wide_path (path);
        HANDLE file = CreateFileW (wpath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        CHECK (file != INVALID_HANDLE_VALUE);
        errno = 0;
        CHECK (fopen (path, modes[i]) == NULL && errno == EACCES);
        CloseHandle (file);
        free (wpath);
        CHECK (unlink (path) == 0);
    }
}

// Many files, and the longest paths: nothing stays open, and nothing is cut
static void
test_fopen_long_path (const char *folder) {
    static const char *const characters[] = { "a", "\xd0\xb6", "\xe6\x97\xa5" };
    char path[1000];
    for (int i = 0; i < 3; i++) {
        int folders = make_deep_file (folder, characters[i], 259, path, sizeof (path));
        CHECK (file_has_text (path, "rb", "xxxxx"));
        for (int j = 0; j < 600; j++) { // more than the 512 which can be open at once
            FILE *fp = fopen (path, "rb");
            if (!fp) {
                CHECK (!"too many open files");
                break;
            }
            fclose (fp);
        }
        remove_deep_file (path, folders);
    }
}

// The masks for the names of cover files
static void
test_fnmatch (void) {
    CHECK (fnmatch ("*cover*.jpg", "The Cover.JPG", FNM_CASEFOLD) == 0);
    CHECK (fnmatch ("*cover*.jpg", "The Cover.png", FNM_CASEFOLD) != 0);
    // "Обложка", with small and with capital letters
    static const char lower[] = "*\xd0\xbe\xd0\xb1\xd0\xbb\xd0\xbe\xd0\xb6\xd0\xba\xd0\xb0.jpg";
    CHECK (fnmatch (lower, "1 \xd0\x9e\xd0\x91\xd0\x9b\xd0\x9e\xd0\x96\xd0\x9a\xd0\x90.JPG", FNM_CASEFOLD) == 0);
    CHECK (fnmatch (lower, "1 \xd0\x9e\xd0\x91\xd0\x9b\xd0\x9e\xd0\x96\xd0\x9a\xd0\x98.JPG", FNM_CASEFOLD) != 0);
    // each "?" is one character
    CHECK (fnmatch ("??.jpg", "\xe6\x97\xa5\xd0\xb6.jpg", FNM_CASEFOLD) == 0);
    CHECK (fnmatch ("??.jpg", "\xe6\x97\xa5.jpg", FNM_CASEFOLD) != 0);
}

// The names in the cover cache are made from tags, which can have any length
static void
test_cover_cache_path (void) {
    static const char folder[] = "C:/cache/covers2"; // 16 units
    char path[PATH_MAX];
    char other[PATH_MAX];
    char name[1000];

    CHECK (make_cover_cache_path (folder, "a:b/c?", ".jpg", path, sizeof (path)) == 0);
    CHECK (!strcmp (path, "C:/cache/covers2/a-b-c-.jpg"));

    // the longest name which fits, and longer ones
    for (int length = 238; length < 330; length++) {
        *name = 0;
        for (int i = 0; i < length; i++) {
            strcat (name, "\xe6\x97\xa5");
        }
        CHECK (make_cover_cache_path (folder, name, ".jpg", path, sizeof (path)) == 0 && platform_path_fits (path));
        int is_whole = !strncmp (path + 17, name, strlen (name)) && !strcmp (path + 17 + strlen (name), ".jpg");
        CHECK (is_whole == (length == 238));
        CHECK (strlen (path) > 4 && !strcmp (path + strlen (path) - 4, ".jpg"));
        // always the same path for the same name, and another one for another name
        CHECK (make_cover_cache_path (folder, name, ".jpg", other, sizeof (other)) == 0 && !strcmp (path, other));
        name[0]++;
        CHECK (make_cover_cache_path (folder, name, ".jpg", other, sizeof (other)) == 0 && strcmp (path, other));
    }

    memset (name, 'a', 300);
    name[300] = 0;
    CHECK (make_cover_cache_path (name, "name", ".jpg", path, sizeof (path)) == -1 && !*path);

    static const char *const folders[][2] = {
        { "C:/Music/Album/a.mp3", "C:/Music/Album" },
        { "C:\\Music\\Album\\a.mp3", "C:\\Music\\Album" },
        { "C:/a.mp3", "C:/" },
        { "C:\\a.mp3", "C:\\" },
        { "a.mp3", "." },
    };
    for (size_t i = 0; i < sizeof (folders) / sizeof (folders[0]); i++) {
        char *result = make_folder_path (folders[i][0]);
        CHECK (!strcmp (result, folders[i][1]));
        free (result);
    }
}

// The program starts itself with these arguments, and compares what it gets
#define LONG_CHARS 200
static const char *const argument_chars[] = { "a", "\xd0\xb6", "\xe6\x97\xa5" };

static int
check_arguments (int argc, char **argv) {
    windows_arg_fix (&argc, argv);
    int result = argc != 6 || strcmp (argv[1], "arguments") || strcmp (argv[5], "\xf0\x9f\x8e\xb5 \xc3\xa9");
    for (int i = 0; !result && i < 3; i++) {
        const char *arg = argv[2 + i];
        size_t n = strlen (argument_chars[i]);
        result = strlen (arg) != LONG_CHARS * n;
        for (int j = 0; !result && j < LONG_CHARS; j++) {
            result = strncmp (arg + j * n, argument_chars[i], n);
        }
    }
    return result ? 1 : 0;
}

static void
test_arguments (void) {
    wchar_t exe[MAX_PATH];
    wchar_t command[2000];
    GetModuleFileNameW (NULL, exe, MAX_PATH);
    swprintf (command, 2000, L"\"%ls\" arguments", exe);
    static const wchar_t chars[] = { L'a', 0x436, 0x65e5 };
    for (int i = 0; i < 3; i++) {
        wchar_t *p = command + wcslen (command);
        *p++ = L' ';
        for (int j = 0; j < LONG_CHARS; j++) {
            *p++ = chars[i];
        }
        *p = 0;
    }
    wcscat (command, L" \"\xd83c\xdfb5 \xe9\"");
    STARTUPINFOW si = { .cb = sizeof (si) };
    PROCESS_INFORMATION pi;
    DWORD code = 100;
    if (CreateProcessW (NULL, command, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        WaitForSingleObject (pi.hProcess, 60000);
        GetExitCodeProcess (pi.hProcess, &code);
        CloseHandle (pi.hThread);
        CloseHandle (pi.hProcess);
    }
    CHECK (code == 0);
}

int
main (int argc, char **argv) {
    if (argc > 1 && !strcmp (argv[1], "arguments")) {
        return check_arguments (argc, argv);
    }

    test_file_names ();
    test_path_fits ();
    test_fnmatch ();
    test_cover_cache_path ();
    test_arguments ();

    wchar_t wtemp[MAX_PATH];
    char base[MAX_PATH * 3];
    GetTempPathW (MAX_PATH, wtemp);
    WideCharToMultiByte (CP_UTF8, 0, wtemp, -1, base, sizeof (base), NULL, NULL);
    snprintf (base + strlen (base), sizeof (base) - strlen (base), "ddb-layer-%lu", (unsigned long)GetCurrentProcessId ());

    // "é" is in the ANSI code page of many systems, the others in none together with it
    static const char *const names[] = { "plain", "Jos\xc3\xa9", "\xd0\x9e\xd0\xbb\xd0\xb5\xd0\xba\xd1\x81\xd1\x96\xd0\xb9", "a \xe6\x97\xa5" };
    CHECK (mkdir (base, 0755) == 0);
    test_realpath (base);
    test_long_names (base);
    test_temp_path (base);
    test_replace_read_only (base);
    test_fopen_long_path (base);
    for (int i = 0; i < 4; i++) {
        char folder[1000];
        snprintf (folder, sizeof (folder), "%s/%s", base, names[i]);
        CHECK (mkdir (folder, 0755) == 0);
        test_folder (folder);
        test_dlopen (folder, i == 0);
        test_temp_file (folder);
        test_short_path (folder);
        test_renamed_preset (folder);
        test_save_preset_with_title (folder);
        test_fopen_modes (folder);
        test_fopen_sharing (folder, names[i]);
        for (int j = 0; j < 4; j++) {
            test_file (folder, names[j]);
        }
        CHECK (rmdir (folder) == 0);
    }
    CHECK (rmdir (base) == 0);

    printf (failures ? "%d checks failed\n" : "all checks passed\n", failures);
    return failures ? 1 : 0;
}
