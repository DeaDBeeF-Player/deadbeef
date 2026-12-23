// Tests of the macros in plugins/cocoaui/Utility/Localization.h, with the small catalogs which run.sh makes.
// With WRONG_FORMAT defined it must not compile: the compiler checks translated format strings.

#include "../../plugins/cocoaui/Utility/Localization.h"

static int failed;

#define CHECK(expression) \
    do { \
        if (!(expression)) { \
            failed++; \
            printf ("FAILED line %d: %s\n", __LINE__, #expression); \
        } \
    } while (0)

static void
check_language (int translated) {
    CHECK (!strcmp (_("Open"), translated ? "Öffnen" : "Open"));
    CHECK ([_(@"Open") isEqualToString:translated ? @"Öffnen" : @"Open"]);
    CHECK ([C_("state", @"Open") isEqualToString:translated ? @"Offen" : @"Open"]);
    CHECK (!strcmp (C_("state", "Open"), translated ? "Offen" : "Open"));
    CHECK ([_(@"Größe") isEqualToString:@"Größe"]);
    CHECK ([_(@"") isEqualToString:@""]);
    NSString *none = nil;
    CHECK (_(none) == nil);

    for (int count = 1; count <= 2; count++) {
        NSString *expected = translated ? (count == 1 ? @"1 Titel" : @"2 Titel (mehrere)") : (count == 1 ? @"1 track" : @"2 tracks");
        NSString *text = [NSString stringWithFormat:P_(@"%d track", @"%d tracks", count), count];
        CHECK ([text isEqualToString:expected]);
        char buffer[100];
        snprintf (buffer, sizeof (buffer), P_("%d track", "%d tracks", count), count);
        CHECK (!strcmp (buffer, expected.UTF8String));
    }

    static NSString *const marked = N_(@"Open");
    CHECK ([_(marked) isEqualToString:translated ? @"Öffnen" : @"Open"]);

#ifdef WRONG_FORMAT
    NSLog (_(@"%@ of a number"), 1);
#endif
}

int
main (int argc, char **argv) {
    @autoreleasepool {
        if (argc < 2) {
            return 2;
        }
        const char *localedir = argv[1];
        CHECK (*localedir);
        check_language (0);
#if ENABLE_NLS
        CHECK (!tinytext_init (localedir, "lang", "de"));
        check_language (1);
#endif
    }
    printf ("Objective-C macros, ENABLE_NLS %d: %d failed\n", ENABLE_NLS, failed);
    return failed != 0;
}
