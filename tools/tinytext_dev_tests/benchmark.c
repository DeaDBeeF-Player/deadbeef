// Measures the speed of tinytext and gettext with the same catalogs. Run it with benchmark.sh.
//
//     benchmark <localedir> <file.mo>      the msgids for the lookups are those of the file

#define TINYTEXT_NO_MACROS
#include "tinytext.h"
#include <libintl.h>
#include <locale.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define ROUNDS 31
#define PROCESSES 101
#define THREADS 4
#define MAX_TEXTS 10000

enum { GETTEXT, TINYTEXT, LIBRARIES };

typedef struct {
    const char *title;
    const char *language;
    void (*run) (int library);
} benchmark_t;

static const char *localedir;
static char *msgids[MAX_TEXTS];
static char *missing[MAX_TEXTS];
static int count;
static volatile uintptr_t sink;

static double
now (void) {
    struct timespec time;
    clock_gettime (CLOCK_MONOTONIC, &time);
    return time.tv_sec * 1e9 + time.tv_nsec;
}

static int
compare_doubles (const void *a, const void *b) {
    double x = *(const double *)a;
    double y = *(const double *)b;
    return (x > y) - (x < y);
}

static double
median (double *values, int size) {
    qsort (values, size, sizeof (double), compare_doubles);
    return values[size / 2];
}

static void
read_msgids (const char *path) {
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
    if (size == sizeof (data) || header[0] != 0x950412de || header[2] > MAX_TEXTS) {
        printf ("%s: can't be used\n", path);
        exit (2);
    }
    for (uint32_t i = 0; i < header[2]; i++) {
        uint32_t entry[2];
        memcpy (entry, data + header[3] + i * 8, sizeof (entry));
        const char *msgid = data + entry[1];
        if (*msgid) {
            char text[10000];
            snprintf (text, sizeof (text), "%s?", msgid);
            msgids[count] = strdup (msgid);
            missing[count] = strdup (text);
            count++;
        }
    }
    // always the same order, which is not that of the file
    uint32_t random = 1;
    for (int i = count - 1; i > 0; i--) {
        random = random * 1103515245 + 12345;
        int other = (random >> 8) % (i + 1);
        char *swap = msgids[i];
        msgids[i] = msgids[other];
        msgids[other] = swap;
        swap = missing[i];
        missing[i] = missing[other];
        missing[other] = swap;
    }
}

static void
lookup (int library, char **texts) {
    if (library == GETTEXT) {
        for (int i = 0; i < count; i++) {
            sink += (uintptr_t)gettext (texts[i]);
        }
    }
    else {
        for (int i = 0; i < count; i++) {
            sink += (uintptr_t)tinytext_get (NULL, texts[i]);
        }
    }
}

static void
run_translated (int library) {
    lookup (library, msgids);
}

static void
run_missing (int library) {
    lookup (library, missing);
}

static void
run_plural (int library) {
    for (int i = 0; i < count; i++) {
        sink += library == GETTEXT ? (uintptr_t)ngettext ("item", "items", i)
                                   : (uintptr_t)tinytext_get_plural (NULL, "item", "items", i);
    }
}

static void *
thread (void *library) {
    uintptr_t sum = 0;
    for (int round = 0; round < 20; round++) {
        for (int i = 0; i < count; i++) {
            sum += *(int *)library == GETTEXT ? (uintptr_t)gettext (msgids[i]) : (uintptr_t)tinytext_get (NULL, msgids[i]);
        }
    }
    return (void *)sum;
}

static void
init (int library, const char *language) {
    if (library == GETTEXT) {
        bindtextdomain ("test", localedir);
        bind_textdomain_codeset ("test", "UTF-8");
        textdomain ("test");
    }
    else {
        tinytext_init (localedir, "test", language);
    }
}

static void
select_language (const char *language) {
    unsetenv ("LC_ALL");
    setenv ("LANGUAGE", language, 1);
    // gettext translates only in a locale other than "C" and "C.UTF-8"
    if (!setlocale (LC_ALL, "en_US.UTF-8") && !setlocale (LC_ALL, "de_DE.UTF-8")) {
        printf ("gettext needs the locale en_US.UTF-8 or de_DE.UTF-8\n");
        exit (2);
    }
}

// Every measurement is made in a new process, since gettext keeps what it has loaded and found
static void
in_process (void (*measure) (int library, const char *language, double *results), int library, const char *language, double *results) {
    int channel[2];
    if (pipe (channel)) {
        exit (2);
    }
    fflush (stdout);
    pid_t pid = fork ();
    if (pid == 0) {
        double values[2] = { 0, 0 };
        select_language (language);
        measure (library, language, values);
        _exit (write (channel[1], values, sizeof (values)) != sizeof (values));
    }
    close (channel[1]);
    int status;
    if (pid < 0 || read (channel[0], results, 2 * sizeof (double)) != 2 * sizeof (double) || waitpid (pid, &status, 0) < 0 || status) {
        printf ("a measurement failed\n");
        exit (1);
    }
    close (channel[0]);
}

static void
measure_start (int library, const char *language, double *results) {
    double start = now ();
    init (library, language);
    const char *text = library == GETTEXT ? gettext (msgids[0]) : tinytext_get (NULL, msgids[0]);
    double loaded = now ();
    if (text == msgids[0]) {
        printf ("not translated\n");
        exit (1);
    }
    lookup (library, msgids);
    results[0] = loaded - start;
    results[1] = now () - loaded;
}

static const benchmark_t *current;

static void
measure_lookups (int library, const char *language, double *results) {
    init (library, language);
    if ((library == GETTEXT ? gettext (msgids[0]) : tinytext_get (NULL, msgids[0])) == msgids[0] && strcmp (language, "en")) {
        printf ("not translated\n");
        exit (1);
    }
    double rounds[ROUNDS];
    current->run (library);
    for (int round = 0; round < ROUNDS; round++) {
        double start = now ();
        for (int i = 0; i < 10; i++) {
            current->run (library);
        }
        rounds[round] = (now () - start) / 10 / count;
    }
    results[0] = median (rounds, ROUNDS);
}

static void
measure_threads (int library, const char *language, double *results) {
    init (library, language);
    lookup (library, msgids);
    double rounds[ROUNDS];
    for (int round = 0; round < ROUNDS; round++) {
        pthread_t threads[THREADS];
        double start = now ();
        for (int i = 0; i < THREADS; i++) {
            pthread_create (&threads[i], NULL, thread, &library);
        }
        for (int i = 0; i < THREADS; i++) {
            pthread_join (threads[i], NULL);
        }
        rounds[round] = (now () - start) / 20 / count;
    }
    results[0] = median (rounds, ROUNDS);
}

static void
print_result (const char *title, const char *unit, double *results) {
    printf ("%-52s %9.1f %9.1f %-3s %6.2fx\n", title, results[GETTEXT], results[TINYTEXT], unit, results[GETTEXT] / results[TINYTEXT]);
}

int
main (int argc, char **argv) {
    if (argc != 3) {
        return 2;
    }
    localedir = argv[1];
    read_msgids (argv[2]);
    printf ("%d texts\n%-52s %9s %9s\n", count, "", "gettext", "tinytext");

    double load[LIBRARIES];
    double first[LIBRARIES];
    double load_values[LIBRARIES][PROCESSES];
    double first_values[LIBRARIES][PROCESSES];
    for (int i = 0; i < PROCESSES; i++) {
        for (int library = 0; library < LIBRARIES; library++) {
            double results[2];
            in_process (measure_start, library, "de", results);
            load_values[library][i] = results[0] / 1000;
            first_values[library][i] = results[1] / 1000;
        }
    }
    for (int library = 0; library < LIBRARIES; library++) {
        load[library] = median (load_values[library], PROCESSES);
        first[library] = median (first_values[library], PROCESSES);
    }
    print_result ("load the catalog, and one lookup", "us", load);
    print_result ("then every text for the first time, in all", "us", first);

    static const benchmark_t benchmarks[] = {
        { "lookup, translated", "de", run_translated },
        { "lookup, not in the catalog", "de", run_missing },
        { "lookup, not in the 2 catalogs of pt_BR", "pt_BR", run_missing },
        { "lookup, plural form", "uk", run_plural },
        { "lookup in a language without a catalog (English)", "en", run_translated },
    };
    for (size_t i = 0; i < sizeof (benchmarks) / sizeof (benchmarks[0]); i++) {
        double lookups[LIBRARIES];
        current = &benchmarks[i];
        for (int library = 0; library < LIBRARIES; library++) {
            double results[2];
            in_process (measure_lookups, library, current->language, results);
            lookups[library] = results[0];
        }
        print_result (current->title, "ns", lookups);
    }
    double threads[LIBRARIES];
    for (int library = 0; library < LIBRARIES; library++) {
        double results[2];
        in_process (measure_threads, library, "de", results);
        threads[library] = results[0];
    }
    print_result ("lookup, translated, in 4 threads at once", "ns", threads);
    return 0;
}
