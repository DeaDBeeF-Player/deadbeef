// Compares the lookups of tinytext with those of gettext.
//
//     compare_gettext texts <localedir> <language> <file.mo>...   every msgid of the files
//     compare_gettext plurals <localedir> <language>              plural forms of "item" for many numbers
//
// The msgids are read from the files here, without the reader of tinytext. With TEST_TABLE tinytext takes the translations
// from the compiled-in tables texts_table and plurals_table, and gettext from the files.

#define TINYTEXT_NO_MACROS
#include "tinytext.h"
#include <libintl.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef TEST_TABLE
extern TINYTEXT_API const tinytext_table_t texts_table[];
extern TINYTEXT_API const tinytext_table_t plurals_table[];
#endif

static int checked;
static int failed;

static void
check (const char *what, const char *expected, const char *actual) {
    checked++;
    if (strcmp (expected, actual)) {
        failed++;
        printf ("FAILED %s\n  gettext:  %s\n  tinytext: %s\n", what, expected, actual);
    }
}

static void
compare_file (const char *path) {
    FILE *file = fopen (path, "rb");
    if (!file) {
        perror (path);
        exit (2);
    }
    static char data[4 * 1024 * 1024];
    size_t size = fread (data, 1, sizeof (data), file);
    fclose (file);
    uint32_t header[5];
    memcpy (header, data, sizeof (header));
    if (size == sizeof (data) || header[0] != 0x950412de) {
        printf ("%s: not a .mo file of this byte order\n", path);
        exit (2);
    }
    for (uint32_t i = 0; i < header[2]; i++) {
        uint32_t entry[2];
        memcpy (entry, data + header[3] + i * 8, sizeof (entry));
        const char *msgid = data + entry[1];
        if (*msgid) {
            check (msgid, dgettext ("test", msgid), tinytext_get (NULL, msgid));
        }
    }
}

static void
compare_plurals (void) {
    static const unsigned long large[] = { 1001, 1011, 1021, 999999, 1000000, 1000001, 2000000, 1234567, 4294967295ul };
    for (unsigned long i = 0; i <= 1000 + sizeof (large) / sizeof (large[0]); i++) {
        unsigned long n = i <= 1000 ? i : large[i - 1001];
        char what[50];
        snprintf (what, sizeof (what), "plural form for %lu", n);
        check (what, dngettext ("test", "item", "items", n), tinytext_get_plural (NULL, "item", "items", n));
    }
}

int
main (int argc, char **argv) {
    if (argc < 4) {
        return 2;
    }
    const char *localedir = argv[2];
    const char *language = argv[3];

    unsetenv ("LC_ALL");
    setenv ("LANGUAGE", language, 1);
    // gettext translates only in a locale other than "C" and "C.UTF-8"; which one it is doesn't matter
    if (!setlocale (LC_ALL, "en_US.UTF-8") && !setlocale (LC_ALL, "de_DE.UTF-8")) {
        printf ("gettext needs the locale en_US.UTF-8 or de_DE.UTF-8\n");
        return 2;
    }
    bindtextdomain ("test", localedir);
    bind_textdomain_codeset ("test", "UTF-8");

#ifdef TEST_TABLE
    int result = tinytext_init_table (strcmp (argv[1], "plurals") ? texts_table : plurals_table, language);
#else
    int result = tinytext_init (localedir, "test", language);
#endif
    if (result || strcmp (tinytext_language (), language)) {
        printf ("FAILED %s: not loaded\n", language);
        return 1;
    }
    // gettext must really have the catalog, or nothing would be compared
    if (!*dgettext ("test", "")) {
        printf ("FAILED %s: gettext did not load the catalog\n", language);
        return 1;
    }

    if (!strcmp (argv[1], "plurals")) {
        compare_plurals ();
    }
    else {
        for (int i = 4; i < argc; i++) {
            compare_file (argv[i]);
        }
    }
    if (failed || !checked) {
        printf ("%s %s: %d of %d differ\n", argv[1], language, failed, checked);
    }
    return failed || !checked;
}
