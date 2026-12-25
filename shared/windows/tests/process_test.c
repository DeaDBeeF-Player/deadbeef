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

// Test of shared/windows/platformfile.c and platformprocess.c. Built with mingw and run under Wine or Windows by run-wine.sh.
// It starts itself as the program with a pipe. Exit code: 0 pass, 1 failed check.

#include <stdio.h>
#include "../platformfile.c"
#include "../platformprocess.c"

static int failures;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            printf ("FAIL line %d: %s\n", __LINE__, #cond); \
            failures++; \
        } \
    } while (0)

#define DATA_SIZE 300000

static void
fill_data (unsigned char *data) {
    // every value of a byte: line ends and Ctrl+Z would show a pipe in text mode
    for (int i = 0; i < DATA_SIZE; i++) {
        data[i] = (unsigned char)(i + i / 256);
    }
}

// child NAME EXITCODE: compares its input with the data, and its first argument with the expected name
static int
child (int argc, wchar_t **argv) {
    static unsigned char expected[DATA_SIZE];
    static unsigned char data[DATA_SIZE + 1];
    fill_data (expected);
    _setmode (0, _O_BINARY);
    size_t size = fread (data, 1, sizeof (data), stdin);
    if (size != DATA_SIZE || memcmp (data, expected, DATA_SIZE)) {
        return 100;
    }
    if (argc != 4 || wcscmp (argv[2], L"C:\\100% & \u00dc\u0457 \u65e5\\a b.wav")) {
        return 101;
    }
    if (GetConsoleWindow ()) {
        return 102;
    }
    return _wtoi (argv[3]);
}

static int
run_child (const char *exe, const char *path, const char *code) {
    static unsigned char data[DATA_SIZE];
    char escaped[1000];
    char cmdline[3000];
    fill_data (data);
    CHECK (platform_escape_path_arg (path, escaped, sizeof (escaped)) == 0);
    snprintf (cmdline, sizeof (cmdline), "\"%s\" child \"%s\" %s", exe, escaped, code);
    struct platform_process_s *process = platform_process_start (cmdline);
    CHECK (process != NULL);
    if (!process) {
        return -1;
    }
    CHECK (_write (platform_process_stdin (process), data, sizeof (data)) == sizeof (data));
    return platform_process_finish (process);
}

static void
check_escaped (const char *path, const char *expected) {
    char escaped[100];
    CHECK (platform_escape_path_arg (path, escaped, sizeof (escaped)) == 0);
    CHECK (!strcmp (escaped, expected));
    // the smallest buffer which is enough, and one less
    CHECK (platform_escape_path_arg (path, escaped, strlen (expected) + 1) == 0);
    CHECK (!strcmp (escaped, expected));
    CHECK (platform_escape_path_arg (path, escaped, strlen (expected)) == -1);
}

static void
test_escape (void) {
    check_escaped ("C:/Music/a b.mp3", "C:\\Music\\a b.mp3");
    check_escaped ("//server/share/%PATH%&.mp3", "\\\\server\\share\\%PATH%&.mp3");
    check_escaped ("C:\\folder\\", "C:\\folder\\\\");
    check_escaped ("http://host/a.mp3", "http://host/a.mp3");

    // characters which no file name has, and which could end the argument
    char escaped[100] = "x";
    CHECK (platform_escape_path_arg ("http://host/a\"&b", escaped, sizeof (escaped)) == -1 && !*escaped);
    CHECK (platform_escape_path_arg ("a\nb", escaped, sizeof (escaped)) == -1);
}

static void
check_subfolder (const char *path, const char *expected) {
    char out[100];
    platform_path_as_subfolder (path, out, sizeof (out));
    CHECK (!strcmp (out, expected));
}

static void
test_paths (void) {
    check_subfolder ("C:/Music", "/C/Music");
    check_subfolder ("//server/share/Music", "/server/share/Music");
    check_subfolder ("/Album", "/Album");
    check_subfolder ("", "");
    char path[] = "C:/Music\\a";
    CHECK (platform_last_separator (path) == path + 8);
    CHECK (platform_last_separator ("a") == NULL);
}

static void
test_local_paths (void) {
    CHECK (platform_is_local_path ("C:/a"));
    CHECK (platform_is_local_path ("c:\\a"));
    CHECK (platform_is_local_path ("//server/share"));
    CHECK (platform_is_local_path ("\\\\server\\share"));
    CHECK (!platform_is_local_path ("/a"));
    CHECK (!platform_is_local_path ("file:///C:/a"));
    CHECK (!platform_is_local_path ("http://host/a.mp3"));
    CHECK (!platform_is_local_path ("cdda:///D:#track1.cda"));
    CHECK (!platform_is_local_path ("zip://C:/a.zip:b.mp3"));
    CHECK (!platform_is_local_path ("a/b.mp3"));
    CHECK (!platform_is_local_path ("a"));
    CHECK (!platform_is_local_path (""));
}

static void
write_text (const char *path, const char *text) {
    int fd = platform_open (path, _O_WRONLY | _O_CREAT | _O_TRUNC | _O_BINARY, 0644);
    CHECK (fd != -1);
    CHECK (_write (fd, text, (unsigned)strlen (text)) == (int)strlen (text));
    _close (fd);
}

static void
test_files (void) {
    char temp[1000];
    char temp2[1000];
    char base[1000];
    char path[2000];
    char path2[2000];

    int fd = platform_open_temp ("ddbtest", ".wav", temp, sizeof (temp));
    int fd2 = platform_open_temp ("ddbtest", ".wav", temp2, sizeof (temp2));
    CHECK (fd != -1 && fd2 != -1 && strcmp (temp, temp2));
    CHECK (!strcmp (temp + strlen (temp) - 4, ".wav"));
    _close (fd);
    _close (fd2);
    CHECK (platform_path_exists (temp));
    CHECK (platform_same_file (temp, temp));
    CHECK (!platform_same_file (temp, temp2));
    CHECK (platform_unlink (temp) == 0);
    CHECK (platform_unlink (temp2) == 0);
    CHECK (!platform_path_exists (temp));

    // Folders with spaces and non-ASCII characters, with both separators, and twice
    snprintf (base, sizeof (base), "%s-\xc3\x9c \xd1\x97", temp);
    snprintf (path, sizeof (path), "%s/a b\\\xe6\x97\xa5//c", base);
    CHECK (platform_make_dirs (path) == 0);
    CHECK (platform_make_dirs (path) == 0);
    CHECK (platform_path_exists (path));
    CHECK (platform_make_dirs ("C:") == 0);
    CHECK (platform_make_dirs ("C:/") == 0);
    CHECK (platform_make_dirs ("") == 0);
    // the temporary folder through the share of its drive
    if (temp[1] == ':') {
        snprintf (path2, sizeof (path2), "//localhost/%c$%s/unc", temp[0], base + 2);
        printf ("UNC path: %s\n", platform_make_dirs (path2) == 0 && platform_path_exists (path2) ? "yes" : "no such share");
        snprintf (path2, sizeof (path2), "//?/%s/verbatim", base);
        CHECK (platform_make_dirs (path2) == 0);
        RemoveDirectoryW (_path_to_wide (path2));
        snprintf (path2, sizeof (path2), "%s/unc", base);
        RemoveDirectoryW (_path_to_wide (path2));
    }

    snprintf (path2, sizeof (path2), "%s/file", path);
    write_text (path2, "one");
    CHECK (platform_make_dirs (path2) == -1); // there's a file with this name
    strcat (path2, "/sub");
    CHECK (platform_make_dirs (path2) == -1);

    snprintf (path2, sizeof (path2), "%s/FILE", path);
    strcat (path, "\\file");
    CHECK (platform_same_file (path, path2));

    fd = platform_open (path, _O_RDONLY | _O_BINARY, 0);
    char text[20] = "";
    CHECK (_read (fd, text, sizeof (text)) == 3 && !strcmp (text, "one"));
    _close (fd);
    CHECK (platform_unlink (path) == 0);

    snprintf (path, sizeof (path), "%s/a b/\xe6\x97\xa5/c", base);
    for (int i = 0; i < 4; i++) {
        CHECK (RemoveDirectoryW (_path_to_wide (path)));
        *strrchr (path, '/') = 0;
    }

    CHECK (platform_home_dir (path, sizeof (path)) == 0);
    CHECK (platform_path_exists (path) && !strchr (path, '\\'));
    CHECK (platform_home_dir (path, 2) == -1);
}

static void
test_environment (void) {
    // the last one is in no ANSI code page
    static const struct {
        const wchar_t *value;
        const char *expected;
    } paths[] = {
        { L"C:\\Users\\John", "C:/Users/John" },
        { L"C:\\Users\\Jos\u00e9", "C:/Users/Jos\xc3\xa9" },
        { L"C:\\Users\\\u041e\u043b\u0435\u043a\u0441\u0456\u0439", "C:/Users/\xd0\x9e\xd0\xbb\xd0\xb5\xd0\xba\xd1\x81\xd1\x96\xd0\xb9" },
        { L"C:\\\u65e5\\\U0001F3B5 \u00e9\u0457", "C:/\xe6\x97\xa5/\xf0\x9f\x8e\xb5 \xc3\xa9\xd1\x97" },
    };
    char dir[1000];
    for (int i = 0; i < 4; i++) {
        _wputenv_s (L"DDB_TEST_PATH", paths[i].value);
        char *path = platform_getenv_path ("DDB_TEST_PATH");
        CHECK (path && !strcmp (path, paths[i].expected));
        free (path);

        _wputenv_s (L"TMPDIR", paths[i].value);
        CHECK (platform_temp_dir (dir, sizeof (dir)) == 0 && !strcmp (dir, paths[i].expected));
    }
    _wputenv_s (L"DDB_TEST_PATH", L"");
    CHECK (platform_getenv_path ("DDB_TEST_PATH") == NULL);

    _wputenv_s (L"TMPDIR", L"");
    CHECK (platform_temp_dir (dir, sizeof (dir)) == 0 && platform_path_exists (dir));
    CHECK (dir[0] && !strchr (dir, '\\') && dir[strlen (dir) - 1] != '/');
    CHECK (platform_temp_dir (dir, 2) == -1 && !*dir);
}

int
main (void) {
    int argc;
    wchar_t **argv = CommandLineToArgvW (GetCommandLineW (), &argc);
    if (argc > 1 && !wcscmp (argv[1], L"child")) {
        return child (argc, argv);
    }

    wchar_t wexe[MAX_PATH];
    char exe[MAX_PATH * 3];
    GetModuleFileNameW (NULL, wexe, MAX_PATH);
    _path_from_wide (wexe, exe, sizeof (exe));

    test_escape ();
    test_paths ();
    test_local_paths ();
    test_files ();
    test_environment ();

    const char *path = "C:/100% & \xc3\x9c\xd1\x97 \xe6\x97\xa5/a b.wav";
    CHECK (run_child (exe, path, "0") == 0);
    CHECK (run_child (exe, path, "3") == 3);
    CHECK (platform_process_start ("ddb-no-such-program - \"C:\\out.mp3\"") == NULL);

    printf (failures ? "%d checks failed\n" : "all checks passed\n", failures);
    return failures ? 1 : 0;
}
