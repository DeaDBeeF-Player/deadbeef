#include "shellexecutil.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#ifdef __MINGW32__
#    include <windows.h>
#endif

//#define trace(...) { fprintf(stderr, __VA_ARGS__); }
#define trace(fmt,...)

extern DB_functions_t *deadbeef;

// The fields of a command, one after the other
typedef struct {
    const char *p; // the rest of the command
    const char *slash; // "%/" applies to all fields after it
    char *field; // the field with its "%"
    char *value;
    size_t size; // of the value
    int is_time; // %l and %e are never quoted
} shellexec_fields_t;

enum {
    SHELLEXEC_TOO_LONG = -1,
    SHELLEXEC_NO_VALUE, // nothing to add: the end, "%/", or a tag which the track doesn't have
    SHELLEXEC_VALUE,
    SHELLEXEC_CHARACTER, // not a field: the character at "p" stays
};

// Reads the field at "p", which is at the "%"
static int
shellexec_next_field (shellexec_fields_t *f, DB_playItem_t *it) {
    const char *p = ++f->p;
    if (!*p) {
        return SHELLEXEC_NO_VALUE;
    }
    const char *end = p + 1; // after the field
    if (*p == '/') {
        f->slash = "%/";
        f->p = end;
        return SHELLEXEC_NO_VALUE;
    }
    if (*p == '@') {
        const char *closing = strchr (p + 1, '@');
        if (!closing) {
            f->p = end;
            return SHELLEXEC_NO_VALUE;
        }
        end = closing + 1;
    }
    else if (!strchr ("atbBCnNyYgcrleTfFdDLXZV", *p)) {
        return SHELLEXEC_CHARACTER;
    }

    strcpy (f->field, f->slash);
    size_t length = strlen (f->field);
    f->field[length++] = '%';
    memcpy (f->field + length, p, end - p);
    f->field[length + (end - p)] = 0;
    f->p = end;
    f->is_time = *p == 'l' || *p == 'e';

    int n = deadbeef->pl_format_title (it, -1, f->value, (int)f->size, -1, f->field);
    if (n < 0 || (size_t)n + 1 >= f->size) {
        return SHELLEXEC_TOO_LONG;
    }
    if (!*f->value && !f->is_time) {
        // a tag which is there but empty gives quotes, one which is missing gives nothing
        char quotes[8] = "";
        deadbeef->pl_format_title_escaped (it, -1, quotes, sizeof (quotes), -1, f->field);
        return *quotes ? SHELLEXEC_VALUE : SHELLEXEC_NO_VALUE;
    }
    return SHELLEXEC_VALUE;
}

// The command of a track for cmd.exe.
//
// The fields aren't formatted by pl_format_title_escaped, whose quotes are for a shell of Unix. Each value is put in
// double quotes here, so that both cmd.exe and the program which it starts read it as it is:
// - "%" would name a variable also inside of quotes, so it is written as ^% outside of them
// - cmd.exe has no way to write a double quote which works for both, so it becomes an apostrophe (file names can't
//   have one)
// - a new line would end the command

typedef struct {
    char *s;
    size_t size;
    size_t len;
    int overflow;
    int quoted; // cmd.exe is in quotes at the end of the string
    // The length up to the last quote which closed quotes, 0 if there was none. While the string ends with that quote,
    // it can be taken back: two quotes side by side would give the program a quote character.
    size_t closed_len;
    size_t doubled; // backslashes which were added before that quote
    int closed_field; // whether that quote is of a field, not of the command of the user
} shellexec_win_writer_t;

static void
shellexec_win_put (shellexec_win_writer_t *w, char c) {
    if (w->len + 1 >= w->size) {
        w->overflow = 1;
        return;
    }
    w->s[w->len++] = c;
}

static size_t
shellexec_win_count_at_end (shellexec_win_writer_t *w, char c) {
    size_t n = 0;
    while (n < w->len && w->s[w->len - 1 - n] == c) {
        n++;
    }
    return n;
}

static void
shellexec_win_put_n (shellexec_win_writer_t *w, char c, size_t n) {
    for (size_t i = 0; i < n; i++) {
        shellexec_win_put (w, c);
    }
}

// Opens quotes for a field. Backslashes before them go inside, or they would escape the quote for the program.
static void
shellexec_win_open_quotes (shellexec_win_writer_t *w) {
    size_t backslashes = shellexec_win_count_at_end (w, '\\');
    w->len -= backslashes;
    if (w->closed_len && w->closed_len == w->len) {
        w->len -= 1 + w->doubled;
    }
    else {
        shellexec_win_put (w, '"');
    }
    shellexec_win_put_n (w, '\\', backslashes);
    w->quoted = 1;
    w->closed_len = 0;
}

static void
shellexec_win_close_quotes (shellexec_win_writer_t *w) {
    // backslashes before a quote have to be doubled
    size_t backslashes = shellexec_win_count_at_end (w, '\\');
    shellexec_win_put_n (w, '\\', backslashes);
    shellexec_win_put (w, '"');
    w->quoted = 0;
    w->closed_len = w->len;
    w->doubled = backslashes;
    w->closed_field = 1;
}

// A character of the command which the user typed; returns the number of characters which were taken
static int
shellexec_win_put_command (shellexec_win_writer_t *w, const char *p) {
    char c = *p == '\n' ? ';' : *p;
    if (c == '"') {
        if (!w->quoted && w->closed_field && w->closed_len && w->closed_len == w->len) {
            w->len -= 1 + w->doubled;
            w->closed_len = 0;
            w->quoted = 1;
            return 1;
        }
        int escaped = w->len && w->s[w->len - 1] == '\\';
        shellexec_win_put (w, c);
        w->quoted = !w->quoted;
        w->closed_len = 0;
        if (!w->quoted && !escaped) {
            w->closed_len = w->len;
            w->doubled = 0;
            w->closed_field = 0;
        }
        return 1;
    }
    shellexec_win_put (w, c);
    // ^ outside of quotes takes the meaning from the next character; "^%" is followed by a field or "%%"
    if (c == '^' && !w->quoted && p[1] && p[1] != '%') {
        shellexec_win_put (w, p[1] == '\n' ? ';' : p[1]);
        return 2;
    }
    return 1;
}

// The value of a field; "next" is the text of the command after the field
static void
shellexec_win_put_value (shellexec_win_writer_t *w, const char *value, const char *next) {
    int own_quotes = !w->quoted;
    if (own_quotes) {
        // a ^ before the field would escape the opening quote, and the value would be outside of quotes
        if (shellexec_win_count_at_end (w, '^') & 1) {
            w->len--;
        }
        if (!*value) {
            shellexec_win_open_quotes (w);
            shellexec_win_close_quotes (w);
            return;
        }
    }
    for (const char *p = value; *p; p++) {
        char c = *p;
        if (c == '"') {
            c = '\'';
        }
        else if (c == '\n') {
            c = ';';
        }
        else if ((unsigned char)c < 0x20 && c != '\t') {
            c = ' ';
        }

        if (c == '%') {
            if (w->quoted) {
                shellexec_win_close_quotes (w);
            }
            shellexec_win_put (w, '^');
            shellexec_win_put (w, '%');
            if (!own_quotes) {
                shellexec_win_put (w, '"');
                w->quoted = 1;
            }
        }
        else {
            if (own_quotes && !w->quoted) {
                shellexec_win_open_quotes (w);
            }
            shellexec_win_put (w, c);
        }
    }
    if (own_quotes) {
        if (w->quoted) {
            shellexec_win_close_quotes (w);
        }
    }
    else if (*next == '"') {
        shellexec_win_put_n (w, '\\', shellexec_win_count_at_end (w, '\\'));
    }
}

// cmd.exe doesn't know apostrophes, so a pair of them around an argument means double quotes, as it always did. Other
// apostrophes, as in "it's", stay.
static void
shellexec_win_convert_apostrophes (char *command) {
    int quoted = 0;
    for (size_t i = 0; command[i]; i++) {
        if (command[i] == '"') {
            quoted = !quoted;
        }
        else if (!quoted && command[i] == '^' && command[i + 1] == '"') {
            i++;
        }
        else if (!quoted && command[i] == '\'' && (i == 0 || strchr (" \t=(|<>&,;", command[i - 1]))) {
            for (size_t end = i + 1; command[end]; end++) {
                unsigned char next = command[end + 1];
                if (command[end] == '\'' && next < 0x80 && !isalnum (next)) {
                    command[i] = '"';
                    command[end] = '"';
                    i = end;
                    break;
                }
            }
        }
    }
}

int
shellexec_win_format_command (const char *shcommand, char *output, size_t size, DB_playItem_t *it) {
    shellexec_win_writer_t w = { .s = output, .size = size };
    char *command = strdup (shcommand);
    char *value = malloc (size);
    char *field = malloc (strlen (shcommand) + 4);
    int res = -1;
    if (!command || !value || !field || !size) {
        goto out;
    }
    shellexec_win_convert_apostrophes (command);

    shellexec_fields_t f = { .p = command, .slash = "", .field = field, .value = value, .size = size };
    while (*f.p && !w.overflow) {
        int kind = *f.p == '%' ? shellexec_next_field (&f, it) : SHELLEXEC_CHARACTER;
        if (kind == SHELLEXEC_CHARACTER) {
            f.p += shellexec_win_put_command (&w, f.p);
        }
        else if (kind == SHELLEXEC_TOO_LONG) {
            w.overflow = 1;
        }
        else if (kind == SHELLEXEC_VALUE && f.is_time) {
            for (const char *v = value; *v; v++) {
                shellexec_win_put (&w, *v);
            }
        }
        else if (kind == SHELLEXEC_VALUE) {
            shellexec_win_put_value (&w, value, f.p);
        }
    }

    if (!w.overflow) {
        output[w.len] = 0;
        res = 0;
    }
    else {
        output[0] = 0;
        deadbeef->log ("shellexec: the command is too long, not executed\n");
    }
out:
    free (command);
    free (value);
    free (field);
    return res;
}

#ifndef __MINGW32__
// The command of a track for sh, when the user has typed quotes or backslashes.
//
// In quotes of the user the apostrophes around a value don't quote it, and sh would run a "$(...)" in a tag or in the
// name of a file. So the values are put into variables in front of the command: sh never reads the value of a variable as
// a part of the command. That also holds where the quotes of the command are followed wrongly here, for example in a
// "case" within "$(...)": the program may then get another value, but nothing of it runs.
//
// The programs get what they always got: in double quotes the value has apostrophes around it, which commands for another
// shell need, such as xterm -e "less %F".

typedef struct {
    char *s;
    size_t size;
    size_t len;
    int overflow;
} shellexec_buffer_t;

static void
shellexec_append (shellexec_buffer_t *b, const char *str, size_t len) {
    if (b->len + len >= b->size) {
        b->overflow = 1;
        return;
    }
    memcpy (b->s + b->len, str, len);
    b->len += len;
    b->s[b->len] = 0;
}

static void
shellexec_append_str (shellexec_buffer_t *b, const char *str) {
    shellexec_append (b, str, strlen (str));
}

// Appends the string in apostrophes, "times" times one in the other
static void
shellexec_append_quoted (shellexec_buffer_t *b, const char *str, int times) {
    if (times == 0) {
        shellexec_append_str (b, str);
        return;
    }
    size_t size = strlen (str) * 5 + 3;
    char *quoted = malloc (size);
    if (!quoted) {
        b->overflow = 1;
        return;
    }
    shellexec_buffer_t q = { .s = quoted, .size = size };
    shellexec_append_str (&q, "'");
    for (const char *p = str; *p; p++) {
        if (*p == '\'') {
            shellexec_append_str (&q, "'\"'\"'");
        }
        else {
            shellexec_append (&q, p, 1);
        }
    }
    shellexec_append_str (&q, "'");
    shellexec_append_quoted (b, quoted, times - 1);
    free (quoted);
}

// Appends, in apostrophes, what another shell needs between two apostrophes to get the string
static void
shellexec_append_escaped (shellexec_buffer_t *b, const char *str) {
    shellexec_append_str (b, "'");
    for (const char *p = str; *p; p++) {
        if (*p == '\'') {
            // '"'"' for the other shell
            shellexec_append_str (b, "'\"'\"'\"'\"'\"'\"'\"'\"'");
        }
        else {
            shellexec_append (b, p, 1);
        }
    }
    shellexec_append_str (b, "'");
}

#define SHELLEXEC_MAX_NESTING 32

// Where in the command of the user a field is
typedef struct {
    int apostrophes;
    int depth;
    char contexts[SHELLEXEC_MAX_NESTING]; // '"', '`', '(' and 0 for the command itself
} shellexec_quotes_t;

static void
shellexec_enter_or_leave (shellexec_quotes_t *q, char context, int leave) {
    if (leave) {
        if (q->depth > 0 && q->contexts[q->depth] == context) {
            q->depth--;
        }
    }
    else if (q->depth + 1 < SHELLEXEC_MAX_NESTING) {
        q->contexts[++q->depth] = context;
    }
}

// Copies a character of the command which the user typed; returns the number of characters which were taken
static int
shellexec_put_command (shellexec_buffer_t *b, shellexec_quotes_t *q, const char *p) {
    const char context = q->contexts[q->depth];
    if (q->apostrophes) {
        // sh has no way to write an apostrophe between apostrophes, but here \' always was one
        if (p[0] == '\\' && p[1] == '\'') {
            shellexec_append_str (b, "'\"'\"'");
            return 2;
        }
        q->apostrophes = *p != '\'';
    }
    else if (*p == '\\' && p[1]) {
        if (p[1] != '%') {
            shellexec_append (b, p, 2);
            return 2;
        }
        if (p[2] == '%') {
            shellexec_append_str (b, "\\%");
            return 3;
        }
        // before a field it would take the meaning from what is put there
        if (context == '"') {
            shellexec_append_str (b, "\\\\");
        }
        return 1;
    }
    else if (*p == '"' || *p == '`') {
        shellexec_enter_or_leave (q, *p, context == *p);
    }
    else if (*p == '\'' && context != '"') {
        q->apostrophes = 1;
    }
    else if (*p == '(' && (context != '"' || (b->len && b->s[b->len - 1] == '$'))) {
        shellexec_enter_or_leave (q, '(', 0);
    }
    else if (*p == ')' && context == '(') {
        shellexec_enter_or_leave (q, '(', 1);
    }
    shellexec_append_str (b, *p == '\n' ? ";" : (char[]){ *p, 0 });
    return 1;
}

static int
shellexec_format_quoted_command (const char *shcommand, char *output, size_t size, DB_playItem_t *it) {
    char *command = malloc (size);
    char *value = malloc (size);
    char *field = malloc (strlen (shcommand) + 4);
    int res = -1;
    if (!command || !value || !field) {
        goto out;
    }

    shellexec_buffer_t variables = { .s = output, .size = size };
    shellexec_buffer_t b = { .s = command, .size = size };
    shellexec_quotes_t q = { 0 };
    shellexec_fields_t f = { .p = shcommand, .slash = "", .field = field, .value = value, .size = size };
    int count = 0;
    while (*f.p && !b.overflow && !variables.overflow) {
        int kind = *f.p == '%' ? shellexec_next_field (&f, it) : SHELLEXEC_CHARACTER;
        if (kind == SHELLEXEC_CHARACTER) {
            f.p += shellexec_put_command (&b, &q, f.p);
        }
        else if (kind == SHELLEXEC_TOO_LONG) {
            b.overflow = 1;
        }
        else if (kind == SHELLEXEC_VALUE && f.is_time) {
            shellexec_append_str (&b, value);
        }
        else if (kind == SHELLEXEC_VALUE) {
            const int in_quotes = !q.apostrophes && q.contexts[q.depth] == '"';
            char name[32];
            snprintf (name, sizeof (name), "_ddb%d", ++count);
            shellexec_append_str (&variables, name);
            shellexec_append_str (&variables, "=");
            if (in_quotes && *f.p == '\'' && b.len && b.s[b.len - 1] == '\'') {
                // "less '%F'": the apostrophes of the value are there already, two pairs would cancel each other
                shellexec_append_escaped (&variables, value);
            }
            else {
                shellexec_append_quoted (&variables, value, in_quotes ? 2 : 1);
            }
            shellexec_append_str (&variables, ";");

            const char *quotes = in_quotes ? "" : "\"";
            const char *apostrophe = q.apostrophes ? "'" : "";
            char text[64];
            snprintf (text, sizeof (text), "%s%s${%s}%s%s", apostrophe, quotes, name, quotes, apostrophe);
            shellexec_append_str (&b, text);
        }
    }
    if (!b.overflow) {
        shellexec_append (&variables, command, b.len);
        // Run in background
        shellexec_append_str (&variables, "&");
    }
    if (b.overflow || variables.overflow) {
        output[0] = 0;
        deadbeef->log ("shellexec: the command is too long, not executed\n");
    }
    else {
        res = 0;
    }
out:
    free (command);
    free (value);
    free (field);
    return res;
}
#endif

#ifdef __MINGW32__
// cmd.exe takes 8191 characters, which include its own path and "/c"
#    define SHELLEXEC_WIN_MAX_COMMAND 8100

// The command in UTF-16, NULL when it can't be executed
static wchar_t *
shellexec_win_wide_command (const char *command) {
    int length = win_charset_conv (command, (int)strlen (command) + 1, NULL, 0, "UTF-8", "WCHAR_T");
    if (length <= 0) {
        return NULL;
    }
    if (length - 1 > SHELLEXEC_WIN_MAX_COMMAND) {
        deadbeef->log ("shellexec: the command is too long, not executed\n");
        return NULL;
    }
    wchar_t *wcommand = malloc (length * sizeof (wchar_t));
    if (wcommand) {
        win_charset_conv (command, (int)strlen (command) + 1, wcommand, length, "UTF-8", "WCHAR_T");
    }
    return wcommand;
}
#endif

int
shellexec_system (const char *command) {
#ifdef __MINGW32__
    // system() reads the command in the ANSI code page, which can't represent the names of all files
    wchar_t *wcommand = shellexec_win_wide_command (command);
    if (!wcommand) {
        return -1;
    }
    int res = _wsystem (wcommand);
    free (wcommand);
    return res;
#else
    return system (command);
#endif
}

int
shellexec_system_background (const char *command) {
#ifdef __MINGW32__
    // cmd.exe is started directly: with "start" it would be read by another cmd.exe first, which sees the quotes of the
    // command differently
    wchar_t *wcommand = shellexec_win_wide_command (command);
    if (!wcommand) {
        return -1;
    }
    wchar_t cmd[MAX_PATH + 20];
    DWORD n = GetEnvironmentVariableW (L"COMSPEC", cmd, MAX_PATH);
    if (!n || n >= MAX_PATH) {
        GetSystemDirectoryW (cmd, MAX_PATH);
        wcscat (cmd, L"\\cmd.exe");
    }
    size_t length = wcslen (cmd) + wcslen (wcommand) + 30;
    wchar_t *line = malloc (length * sizeof (wchar_t));
    int res = -1;
    if (line) {
        // /v:off: "!" doesn't name variables; /s: the command is what is between the outer quotes
        swprintf (line, length, L"\"%ls\" /v:off /s /c \"%ls\"", cmd, wcommand);
        STARTUPINFOW si = { .cb = sizeof (si) };
        PROCESS_INFORMATION pi;
        if (CreateProcessW (cmd, line, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) {
            CloseHandle (pi.hThread);
            CloseHandle (pi.hProcess);
            res = 0;
        }
        else {
            deadbeef->log ("shellexec: failed to run cmd.exe\n");
        }
    }
    free (line);
    free (wcommand);
    return res;
#else
    return system (command);
#endif
}

int
shellexec_eval_command (const char *shcommand, char *output, size_t size, DB_playItem_t *it) {
#ifdef __MINGW32__
    // runs in the background by the way it is started
    return shellexec_win_format_command (shcommand, output, size, it);
#else
    if (strpbrk (shcommand, "\"'`\\")) {
        return shellexec_format_quoted_command (shcommand, output, size, it);
    }
    int res = deadbeef->pl_format_title_escaped (it, -1, output, (int)(size - 2), -1, shcommand);
    if (res < 0) {
        trace ("shellexec: failed to format string for execution (too long?)\n");
        return -1;
    }
    // Run in background
    strncat (output, "&", size);

    // replace \' with '"'"'
    size_t l = strlen (output);
    size_t remaining = size - l - 1;
    for (int i = 0; output[i]; i++) {
        if (output[i] == '\\' && output[i+1] == '\'') {
            if (remaining < 3) {
                trace ("shellexec command is too long.\n");
                return -1;
            }
            memmove (&output[i+5], &output[i+2], l - i + 1 - 2);
            memcpy (&output[i], "'\"'\"'", 5);
            l += 3;
            remaining -= 3;
            i += 4;
        }
        else if (remaining < 3) {
            fprintf (stderr, "shellexec: command is too long.\n");
            return -1;
        }
    }
    return 0;
#endif
}
