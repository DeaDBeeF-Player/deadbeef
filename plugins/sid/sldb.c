/*
    SID plugin for DeaDBeeF Player
    Copyright (C) 2009-2026 Oleksiy Yakovenko and other contributors

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 2 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// Database format (see DOCUMENTS/Songlengths.faq in HVSC):
//
// [Database]
// ; /path/to/file.sid
// 0123456789abcdef0123456789abcdef=0:12.802 0:06.401 1:02
//
// One line per file: md5 of the file, then one timestamp per subsong, separated by spaces.
// The legacy Songlengths.txt has the same syntax, but uses "-:--" for unknown lengths,
// and may have attribute suffixes like "0:06(G)".

#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "sldb.h"

#define SLDB_INITIAL_ENTRIES 1024
#define SLDB_INITIAL_LENGTHS 4096

static int
sldb_is_digit (char c) {
    return c >= '0' && c <= '9';
}

static int
sldb_is_space (char c) {
    return c == ' ' || c == '\t' || c == '\r';
}

static int
sldb_hex_nibble (char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    else if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    else if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

int
sldb_hex_to_digest (const char *hex, uint8_t *digest) {
    for (int i = 0; i < 16; i++) {
        int hi = sldb_hex_nibble (hex[i * 2]);
        if (hi < 0) {
            return -1;
        }
        int lo = sldb_hex_nibble (hex[i * 2 + 1]);
        if (lo < 0) {
            return -1;
        }
        digest[i] = (uint8_t)((hi << 4) | lo);
    }
    return 0;
}

int32_t
sldb_parse_timestamp (const char *token, size_t len) {
    const char *p = token;
    const char *end = token + len;

    // ignore the attribute suffix, e.g. "0:06(G)"
    const char *paren = memchr (token, '(', len);
    if (paren != NULL) {
        end = paren;
    }

    // minutes, no leading zero required
    int64_t minutes = 0;
    int digits = 0;
    while (p < end && sldb_is_digit (*p)) {
        minutes = minutes * 10 + (*p - '0');
        p++;
        digits++;
        if (digits > 9) {
            return SLDB_LENGTH_UNKNOWN;
        }
    }
    if (digits == 0 || p >= end || *p != ':') {
        return SLDB_LENGTH_UNKNOWN; // includes "-:--"
    }
    p++;

    // seconds
    int seconds = 0;
    digits = 0;
    while (p < end && sldb_is_digit (*p) && digits < 2) {
        seconds = seconds * 10 + (*p - '0');
        p++;
        digits++;
    }
    if (digits == 0) {
        return SLDB_LENGTH_UNKNOWN;
    }

    // optional decimal fraction of a second, 1 to 3 digits
    int milliseconds = 0;
    if (p < end && *p == '.') {
        p++;
        int scale = 100;
        digits = 0;
        while (p < end && sldb_is_digit (*p) && digits < 3) {
            milliseconds += (*p - '0') * scale;
            scale /= 10;
            p++;
            digits++;
        }
        if (digits == 0) {
            return SLDB_LENGTH_UNKNOWN;
        }
    }

    if (p != end) {
        return SLDB_LENGTH_UNKNOWN; // trailing garbage
    }

    int64_t ms = minutes * 60000 + seconds * 1000 + milliseconds;
    if (ms > INT32_MAX) {
        return SLDB_LENGTH_UNKNOWN;
    }
    return (int32_t)ms;
}

static int
sldb_append_length (sldb_t *sldb, int32_t length) {
    if (sldb->lengths_count >= sldb->lengths_allocated) {
        size_t allocated = sldb->lengths_allocated ? sldb->lengths_allocated * 2 : SLDB_INITIAL_LENGTHS;
        int32_t *lengths = realloc (sldb->lengths, allocated * sizeof (int32_t));
        if (lengths == NULL) {
            return -1;
        }
        sldb->lengths = lengths;
        sldb->lengths_allocated = allocated;
    }
    sldb->lengths[sldb->lengths_count++] = length;
    return 0;
}

static int
sldb_append_entry (sldb_t *sldb, const sldb_entry_t *entry) {
    if (sldb->count >= sldb->allocated) {
        size_t allocated = sldb->allocated ? sldb->allocated * 2 : SLDB_INITIAL_ENTRIES;
        sldb_entry_t *entries = realloc (sldb->entries, allocated * sizeof (sldb_entry_t));
        if (entries == NULL) {
            return -1;
        }
        sldb->entries = entries;
        sldb->allocated = allocated;
    }
    sldb->entries[sldb->count++] = *entry;
    return 0;
}

// Parse one line (without the line terminator). Returns -1 on allocation failure, 0 otherwise.
static int
sldb_parse_line (sldb_t *sldb, const char *p, const char *end, uint32_t *order) {
    if (p >= end || *p == ';') {
        return 0; // empty line or comment
    }

    // md5, followed by '='
    if (end - p < 33 || p[32] != '=') {
        return 0;
    }
    sldb_entry_t entry;
    memset (&entry, 0, sizeof (entry));
    if (sldb_hex_to_digest (p, entry.digest) != 0) {
        return 0;
    }
    p += 33;

    entry.lengths_offset = (uint32_t)sldb->lengths_count;

    // one length per space-separated token; malformed tokens become unknown lengths,
    // so that the following subsongs keep their indexes
    for (;;) {
        while (p < end && sldb_is_space (*p)) {
            p++;
        }
        if (p >= end) {
            break;
        }
        const char *token = p;
        while (p < end && !sldb_is_space (*p)) {
            p++;
        }
        if (sldb_append_length (sldb, sldb_parse_timestamp (token, (size_t)(p - token))) != 0) {
            return -1;
        }
        entry.subsongs++;
    }

    if (entry.subsongs == 0) {
        return 0;
    }

    entry.order = (*order)++;
    return sldb_append_entry (sldb, &entry);
}

static int
sldb_entry_compare (const void *a, const void *b) {
    const sldb_entry_t *ea = a;
    const sldb_entry_t *eb = b;
    int res = memcmp (ea->digest, eb->digest, 16);
    if (res != 0) {
        return res;
    }
    if (ea->order < eb->order) {
        return -1;
    }
    else if (ea->order > eb->order) {
        return 1;
    }
    return 0;
}

static int
sldb_digest_compare (const void *key, const void *elem) {
    const sldb_entry_t *entry = elem;
    return memcmp (key, entry->digest, 16);
}

sldb_t *
sldb_load_buffer (const char *buffer, size_t size) {
    const char *p = buffer;
    const char *end = buffer + size;

    // skip the UTF-8 BOM
    if (size >= 3 && !memcmp (p, "\xef\xbb\xbf", 3)) {
        p += 3;
    }

    const char *eol = memchr (p, '\n', (size_t)(end - p));
    if (eol == NULL) {
        eol = end;
    }
    if (eol - p < 10 || memcmp (p, "[Database]", 10)) {
        return NULL; // bad format
    }
    p = eol < end ? eol + 1 : end;

    sldb_t *sldb = calloc (1, sizeof (sldb_t));
    if (sldb == NULL) {
        return NULL;
    }

    uint32_t order = 0;
    while (p < end) {
        eol = memchr (p, '\n', (size_t)(end - p));
        if (eol == NULL) {
            eol = end;
        }
        if (sldb_parse_line (sldb, p, eol, &order) != 0) {
            sldb_free (sldb);
            return NULL;
        }
        p = eol < end ? eol + 1 : end;
    }

    if (sldb->count > 1) {
        qsort (sldb->entries, sldb->count, sizeof (sldb_entry_t), sldb_entry_compare);
    }

    return sldb;
}

sldb_t *
sldb_load_file (FILE *fp) {
    size_t allocated = 1024 * 1024;
    size_t size = 0;
    char *buffer = malloc (allocated);
    if (buffer == NULL) {
        return NULL;
    }
    for (;;) {
        if (size == allocated) {
            allocated *= 2;
            char *newbuffer = realloc (buffer, allocated);
            if (newbuffer == NULL) {
                free (buffer);
                return NULL;
            }
            buffer = newbuffer;
        }
        size_t rb = fread (buffer + size, 1, allocated - size, fp);
        if (rb == 0) {
            break;
        }
        size += rb;
    }
    if (ferror (fp)) {
        free (buffer);
        return NULL;
    }

    sldb_t *sldb = sldb_load_buffer (buffer, size);
    free (buffer);
    return sldb;
}

sldb_t *
sldb_load_path (const char *path) {
    FILE *fp = fopen (path, "rb");
    if (fp == NULL) {
        return NULL;
    }
    sldb_t *sldb = sldb_load_file (fp);
    fclose (fp);
    return sldb;
}

void
sldb_free (sldb_t *sldb) {
    if (sldb == NULL) {
        return;
    }
    free (sldb->entries);
    free (sldb->lengths);
    free (sldb);
}

int
sldb_find (const sldb_t *sldb, const uint8_t *digest) {
    if (sldb == NULL || sldb->count == 0) {
        return -1;
    }
    const sldb_entry_t *found = bsearch (digest, sldb->entries, sldb->count, sizeof (sldb_entry_t), sldb_digest_compare);
    if (found == NULL) {
        return -1;
    }
    // duplicates are sorted by their order in the file: return the first one
    while (found > sldb->entries && !memcmp (found[-1].digest, digest, 16)) {
        found--;
    }
    return (int)(found - sldb->entries);
}

int
sldb_get_subsong_count (const sldb_t *sldb, int entry) {
    if (sldb == NULL || entry < 0 || (size_t)entry >= sldb->count) {
        return 0;
    }
    return (int)sldb->entries[entry].subsongs;
}

int32_t
sldb_get_length_ms (const sldb_t *sldb, int entry, int subsong) {
    if (sldb == NULL || entry < 0 || (size_t)entry >= sldb->count) {
        return SLDB_LENGTH_UNKNOWN;
    }
    const sldb_entry_t *e = &sldb->entries[entry];
    if (subsong < 0 || (uint32_t)subsong >= e->subsongs) {
        return SLDB_LENGTH_UNKNOWN;
    }
    return sldb->lengths[e->lengths_offset + (uint32_t)subsong];
}
