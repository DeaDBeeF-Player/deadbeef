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

    const char *slash = ""; // "%/" applies to all fields after it
    const char *p = command;
    while (*p && !w.overflow) {
        if (*p != '%') {
            p += shellexec_win_put_command (&w, p);
            continue;
        }
        p++;
        if (!*p) {
            break;
        }
        const char *end = p + 1; // after the field
        if (*p == '/') {
            slash = "%/";
            p = end;
            continue;
        }
        else if (*p == '@') {
            const char *closing = strchr (p + 1, '@');
            if (!closing) {
                p = end;
                continue;
            }
            end = closing + 1;
        }
        else if (!strchr ("atbBCnNyYgcrleTfFdDLXZV", *p)) {
            // not a field: the character stays
            p += shellexec_win_put_command (&w, p);
            continue;
        }

        strcpy (field, slash);
        size_t length = strlen (field);
        field[length++] = '%';
        memcpy (field + length, p, end - p);
        field[length + (end - p)] = 0;

        int n = deadbeef->pl_format_title (it, -1, value, (int)size, -1, field);
        if (n < 0 || (size_t)n + 1 >= size) {
            w.overflow = 1;
            break;
        }
        if (*p == 'l' || *p == 'e') {
            // a time, which was never quoted
            for (const char *v = value; *v; v++) {
                shellexec_win_put (&w, *v);
            }
        }
        else {
            // a tag which is there but empty gives quotes, one which is missing gives nothing
            char quotes[8] = "";
            if (!*value) {
                deadbeef->pl_format_title_escaped (it, -1, quotes, sizeof (quotes), -1, field);
            }
            if (*value || *quotes) {
                shellexec_win_put_value (&w, value, end);
            }
        }
        p = end;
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
