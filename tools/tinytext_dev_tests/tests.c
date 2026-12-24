// Tests of tinytext without gettext: the choice of the language, contexts, plural rules, fallbacks, damaged files.
//
//     tests <folder with the catalogs made by run.sh>
//
// With TEST_TABLE the catalogs come from the compiled-in table small_table instead.

#include "tinytext.h"
#include "tinytext_private.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __APPLE__
#    include <CoreFoundation/CoreFoundation.h>
#endif

static int checked;
static int failed;
static const char *localedir;

static void
check (int line, const char *expected, const char *actual) {
    checked++;
    if (expected == actual || (expected && actual && !strcmp (expected, actual))) {
        return;
    }
    failed++;
    printf ("FAILED line %d: expected %s, got %s\n", line, expected ? expected : "NULL", actual ? actual : "NULL");
}

#define CHECK(expected, actual) check (__LINE__, expected, actual)

#ifdef TEST_TABLE
extern TINYTEXT_API const tinytext_table_t small_table[];
#endif

static const char *
language_for (const char *language) {
#ifdef TEST_TABLE
    int result = tinytext_init_table (small_table, language);
#else
    int result = tinytext_init (localedir, "lang", language);
#endif
    checked++;
    if (result != (tinytext_language () ? 0 : -1)) {
        failed++;
        printf ("FAILED: the result for %s is %d\n", language ? language : "NULL", result);
    }
    return tinytext_language ();
}

static const char *
language_for_environment (const char *language, const char *lc_all, const char *lc_messages, const char *lang) {
    const char *names[] = { "LANGUAGE", "LC_ALL", "LC_MESSAGES", "LANG" };
    const char *values[] = { language, lc_all, lc_messages, lang };
    for (int i = 0; i < 4; i++) {
        if (values[i]) {
            setenv (names[i], values[i], 1);
        }
        else {
            unsetenv (names[i]);
        }
    }
    return language_for (NULL);
}

#ifdef __APPLE__
// The languages of the user, separated by spaces
static const char *system_languages = "fr-FR";

// Takes the place of the function of the system in this program, so that the tests don't depend on the settings
CFArrayRef
CFLocaleCopyPreferredLanguages (void) {
    CFStringRef joined = CFStringCreateWithCString (NULL, system_languages, kCFStringEncodingUTF8);
    CFArrayRef list = CFStringCreateArrayBySeparatingStrings (NULL, joined, CFSTR (" "));
    CFRelease (joined);
    return list;
}

static void
test_system_languages (void) {
    system_languages = "de-DE en-DE";
    CHECK ("de", language_for_environment (NULL, NULL, NULL, NULL));
    CHECK ("de", language_for_environment ("", "", "", ""));
    CHECK ("de", language_for (""));
    // the environment wins
    CHECK ("nb", language_for_environment ("nb", NULL, NULL, NULL));
    CHECK ("pt", language_for_environment (NULL, NULL, NULL, "pt_PT.UTF-8"));
    CHECK (NULL, language_for_environment (NULL, NULL, NULL, "C"));

    system_languages = "fr-DE zh-Hans-DE de-DE";
    CHECK ("zh_CN", language_for_environment (NULL, NULL, NULL, NULL));
    // not past English
    system_languages = "en-DE de-DE";
    CHECK (NULL, language_for_environment (NULL, NULL, NULL, NULL));
    // only the first language with a catalog, but with its territory and without it
    system_languages = "de-DE pt-BR";
    CHECK ("de", language_for_environment (NULL, NULL, NULL, NULL));
    CHECK ("Only in pt", _ ("Only in pt"));
    system_languages = "pt-BR de-DE";
    CHECK ("pt_BR", language_for_environment (NULL, NULL, NULL, NULL));
    CHECK ("Only in pt: yes", _ ("Only in pt"));

    system_languages = "fr-FR";
}
#endif

// The catalogs: de, en_GB, nb, pt, pt_BR, sr, sr@latin, zh_CN, zh_TW
static void
test_language (void) {
    CHECK ("de", language_for ("de"));
    CHECK ("de", language_for ("de_AT.UTF-8"));
    CHECK ("de", language_for ("de_DE@euro"));
    CHECK ("de", language_for ("de-CH"));
    CHECK ("pt_BR", language_for ("pt_BR.UTF-8"));
    CHECK ("pt", language_for ("pt_PT"));
    CHECK ("sr@latin", language_for ("sr_RS.UTF-8@latin"));
    CHECK ("sr", language_for ("sr_RS"));
    CHECK ("sr@latin", language_for ("sr-Latn-RS"));
    CHECK ("sr", language_for ("sr-Cyrl-RS"));
    CHECK ("zh_CN", language_for ("zh-Hans-CN"));
    CHECK ("zh_TW", language_for ("zh-Hant-HK"));
    CHECK ("nb", language_for ("no_NO"));
    CHECK ("en_GB", language_for ("en_GB"));
    CHECK (NULL, language_for ("fr"));
    CHECK (NULL, language_for ("d"));
    CHECK (NULL, language_for ("C"));
    CHECK (NULL, language_for ("../lang/de"));
    CHECK (NULL, language_for (".."));
    CHECK (NULL, language_for ("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"));

    // lists
    CHECK ("de", language_for ("fr:de:nb"));
    CHECK ("de", language_for (":fr::de"));
    CHECK (NULL, language_for ("en_US:de"));
    CHECK ("en_GB", language_for ("en_GB:de"));

    // the environment
    CHECK (NULL, language_for_environment (NULL, NULL, NULL, NULL));
    CHECK ("de", language_for_environment (NULL, NULL, NULL, "de_DE.UTF-8"));
    CHECK ("nb", language_for_environment (NULL, NULL, "nb_NO.UTF-8", "de_DE.UTF-8"));
    CHECK ("pt", language_for_environment (NULL, "pt_PT", "nb_NO.UTF-8", "de_DE.UTF-8"));
    CHECK ("sr", language_for_environment ("fr:sr", "pt_PT", "nb_NO.UTF-8", "de_DE.UTF-8"));
    CHECK ("de", language_for_environment ("", "", "", "de_DE.UTF-8"));
    CHECK (NULL, language_for_environment ("de", "C", NULL, "de_DE.UTF-8"));
    CHECK (NULL, language_for_environment ("de", NULL, NULL, "C.UTF-8"));
}

static void
test_lookup (void) {
    // before the first tinytext_init
    CHECK (NULL, tinytext_language ());
    CHECK ("Open", _ ("Open"));
    CHECK ("track", P_ ("track", "tracks", 1));
    CHECK ("tracks", P_ ("track", "tracks", 2));

    CHECK ("de", language_for ("de"));
    CHECK ("Öffnen", _ ("Open"));
    CHECK ("Offen", C_ ("state", "Open"));
    CHECK ("Open", C_ ("other", "Open"));
    CHECK ("Open", C_ ("stat", "Open"));
    CHECK ("Open", C_ ("", "Open"));
    CHECK ("%d Titel", P_ ("%d track", "%d tracks", 1));
    CHECK ("%d Titel (mehrere)", P_ ("%d track", "%d tracks", 0));
    CHECK ("%d track", tinytext_get_plural ("state", "%d track", "%d tracks", 1));
    CHECK ("%d tracks", tinytext_get_plural ("state", "%d track", "%d tracks", 5));
    CHECK ("Not there", _ ("Not there"));
    CHECK ("Not translated", _ ("Not translated"));
    CHECK ("Fuzzy", _ ("Fuzzy"));
    CHECK ("", _ (""));
    CHECK (NULL, tinytext_get (NULL, NULL));
    CHECK ("Marked", N_ ("Marked"));

    // a text which a catalog lacks comes from the next one, but not past English
    CHECK ("pt_BR", language_for ("pt_BR"));
    CHECK ("pt_BR", _ ("Open"));
    CHECK ("Only in pt: yes", _ ("Only in pt"));
    CHECK ("de", language_for ("de:pt"));
    CHECK ("Only in pt: yes", _ ("Only in pt"));
    CHECK ("en_GB", language_for ("en_GB:pt"));
    CHECK ("Only in pt", _ ("Only in pt"));

    // texts stay valid, and a catalog is loaded only once
    language_for ("de");
    const char *before = _ ("Open");
    CHECK ("nb", language_for ("nb"));
    CHECK ("Åpne", _ ("Open"));
    CHECK ("Öffnen", before);
    language_for ("de");
    checked++;
    if (_ ("Open") != before) {
        failed++;
        printf ("FAILED: the catalog was loaded twice\n");
    }
    language_for ("fr");
    CHECK ("Open", _ ("Open"));

    // the other byte order
    checked++;
    if (tinytext_init (localedir, "big", "de")) {
        failed++;
        printf ("FAILED: big endian file not loaded\n");
    }
    CHECK ("Öffnen", _ ("Open"));
    CHECK ("Offen", C_ ("state", "Open"));
    CHECK ("%d Titel (mehrere)", P_ ("%d track", "%d tracks", 7));
}

static void
check_rule (int line, const char *header, unsigned long n, unsigned long expected) {
    tinytext_plural_rule_t rule;
    tinytext_plural_parse_header (header, &rule);
    unsigned long form = tinytext_plural_form (&rule, n);
    checked++;
    if (form != expected || form >= rule.count) {
        failed++;
        printf ("FAILED line %d: n=%lu gives form %lu, expected %lu\n", line, n, form, expected);
    }
}

#define CHECK_RULE(expression, n, expected) \
    check_rule (__LINE__, "A: b\nPlural-Forms: nplurals=4; plural=" expression ";\nC: d\n", n, expected)

static void
test_plural_rules (void) {
    CHECK_RULE ("n", 3, 3);
    CHECK_RULE ("1+2*n%2", 1, 1);
    CHECK_RULE ("(1+2)*n%2", 1, 1);
    CHECK_RULE ("7-2-3", 0, 2);
    CHECK_RULE ("!n", 0, 1);
    CHECK_RULE ("!!n + 1", 5, 2);
    CHECK_RULE ("n==1 || n>=5 && n<7", 1, 1);
    CHECK_RULE ("n!=1", 1, 0);
    CHECK_RULE ("n<=1", 1, 1);
    CHECK_RULE ("n==0?0:n==1?1:n==2?2:3", 2, 2);
    CHECK_RULE ("n==0?0:n==1?1:n==2?2:3", 9, 3);
    CHECK_RULE ("n", 4, 0);            // not less than nplurals
    CHECK_RULE ("n ? 6/n : 2", 0, 2);  // the division by zero is not evaluated
    CHECK_RULE ("n && 6/n", 0, 0);
    CHECK_RULE ("6/n", 0, 0);          // is evaluated
    CHECK_RULE ("6/n", 3, 2);

    // damaged rules: the one of English
    CHECK_RULE ("", 1, 0);
    CHECK_RULE ("", 2, 1);
    CHECK_RULE ("(n", 2, 1);
    CHECK_RULE ("n)", 2, 1);
    CHECK_RULE ("n = 3", 2, 1);
    CHECK_RULE ("x", 2, 1);
    CHECK_RULE ("n ? 3", 2, 1);
    check_rule (__LINE__, "", 2, 1);
    check_rule (__LINE__, "Plural-Forms: nplurals=0; plural=0;", 2, 1);
    check_rule (__LINE__, "Plural-Forms: nplurals=99999999999999999999; plural=0;", 2, 1);
    check_rule (__LINE__, "Plural-Forms: nplurals=3\nplural=2;", 0, 1);
    check_rule (__LINE__, "Plural-Forms: nplurals=3; plural=2", 0, 2);

    // too deep for the parser, but not for the stack
    static char deep[200000] = "Plural-Forms: nplurals=3; plural=";
    size_t length = strlen (deep);
    memset (deep + length, '(', sizeof (deep) - length - 1);
    check_rule (__LINE__, deep, 2, 1);
    memset (deep + length, '!', sizeof (deep) - length - 1);
    check_rule (__LINE__, deep, 2, 1);
}

static char *
read_all (const char *path, size_t *size) {
    static char data[1024 * 1024];
    FILE *file = fopen (path, "rb");
    if (!file) {
        perror (path);
        exit (2);
    }
    *size = fread (data, 1, sizeof (data), file);
    fclose (file);
    return data;
}

static void
try_damaged (const char *path, const char *data, size_t size, int *loaded) {
    FILE *file = fopen (path, "wb");
    if (!file || fwrite (data, 1, size, file) != size || fclose (file)) {
        perror (path);
        exit (2);
    }
    // only the address sanitizer can fail here; what the lookups find does not matter
    tinytext_mo_t mo;
    if (tinytext_mo_load (&mo, path)) {
        return;
    }
    (*loaded)++;
    static const char *const msgids[] = { "", "Open", "%d track", "Not there", "zzz" };
    volatile size_t sum = 0;
    for (size_t i = 0; i < sizeof (msgids) / sizeof (msgids[0]); i++) {
        for (int context = 0; context < 2; context++) {
            size_t length;
            const char *text = tinytext_mo_find (&mo, context ? "state" : NULL, msgids[i], &length);
            if (text) {
                sum += strlen (text) + (unsigned char)text[length];
            }
        }
    }
    sum += tinytext_plural_form (&mo.plural, 5);
    free ((void *)mo.data);
}

static void
test_damaged_files (void) {
    char source[1000];
    char path[1000];
    snprintf (source, sizeof (source), "%s/de/LC_MESSAGES/lang.mo", localedir);
    snprintf (path, sizeof (path), "%s/damaged.mo", localedir);
    size_t size;
    char *data = read_all (source, &size);
    int loaded = 0;
    int tried = 0;

    for (size_t length = 0; length < size; length++) {
        try_damaged (path, data, length, &loaded);
        tried++;
    }
    checked++;
    if (loaded) {
        failed++;
        printf ("FAILED: %d files which were cut off were loaded\n", loaded);
    }

    srand (1);
    for (int i = 0; i < 6000; i++) {
        char *copy = malloc (size);
        memcpy (copy, data, size);
        // mostly the header and the tables, where damage is dangerous
        size_t range = i % 3 ? 200 : size;
        if (range > size) {
            range = size;
        }
        for (int k = rand () % 4; k >= 0; k--) {
            copy[(size_t)rand () % range] = (char)(rand () % 2 ? rand () : 0xff);
        }
        try_damaged (path, copy, size, &loaded);
        free (copy);
        tried++;
    }
    remove (path);
    printf ("damaged files: %d tried, %d of them could be loaded\n", tried, loaded);
}

int
main (int argc, char **argv) {
    if (argc != 2) {
        return 2;
    }
    localedir = argv[1];
    test_lookup ();
#ifdef __APPLE__
    test_system_languages ();
#endif
    test_language ();
    test_plural_rules ();
    test_damaged_files ();
    printf ("tests: %d checks, %d failed\n", checked, failed);
    return failed != 0;
}
