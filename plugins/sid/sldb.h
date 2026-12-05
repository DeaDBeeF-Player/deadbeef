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

// HVSC song length database (Songlengths.md5 / legacy Songlengths.txt) parser.
// Plain C99, no DeaDBeeF API dependencies, so that it can be unit tested.

#ifndef __SLDB_H
#define __SLDB_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

// Length value for subsongs with unknown or unparseable length, and for lookups which didn't find anything.
#define SLDB_LENGTH_UNKNOWN (-1)

typedef struct {
    uint8_t digest[16];
    uint32_t order; // index of the entry in the file, used to prefer the first of duplicate digests
    uint32_t lengths_offset; // index of the first subsong length in sldb_t.lengths
    uint32_t subsongs;
} sldb_entry_t;

typedef struct {
    sldb_entry_t *entries; // sorted by digest, then by order
    size_t count;
    size_t allocated;

    int32_t *lengths; // subsong lengths in milliseconds, or SLDB_LENGTH_UNKNOWN
    size_t lengths_count;
    size_t lengths_allocated;
} sldb_t;

// Parse a database from memory. The buffer doesn't need to be null-terminated.
// Returns NULL if the data doesn't start with the "[Database]" header, or on allocation failure.
sldb_t *
sldb_load_buffer (const char *buffer, size_t size);

// Read the whole stream and parse it, see sldb_load_buffer.
sldb_t *
sldb_load_file (FILE *fp);

// Open the file and parse it, see sldb_load_buffer.
sldb_t *
sldb_load_path (const char *path);

void
sldb_free (sldb_t *sldb);

// Returns the entry index for the digest, or -1 if not found (or sldb is NULL).
// If the database has the same digest more than once, the entry which comes first in the file is returned.
int
sldb_find (const sldb_t *sldb, const uint8_t *digest);

// Returns the number of subsongs of the entry, or 0 for an invalid index.
int
sldb_get_subsong_count (const sldb_t *sldb, int entry);

// Returns the length of the subsong (0-based) in milliseconds,
// or SLDB_LENGTH_UNKNOWN for an invalid index or a subsong with unknown length.
int32_t
sldb_get_length_ms (const sldb_t *sldb, int entry, int subsong);

// Convert a 32-character hex md5 string to a 16-byte binary digest. Returns 0 on success, -1 on invalid input.
int
sldb_hex_to_digest (const char *hex, uint8_t *digest);

// Parse a single timestamp token of the form M+:SS[.F{1,3}] with an optional "(attr)" suffix.
// The fraction is a decimal fraction of a second (1:02.5 is 62500 ms).
// Returns the length in milliseconds, or SLDB_LENGTH_UNKNOWN for "-:--" and malformed tokens.
int32_t
sldb_parse_timestamp (const char *token, size_t len);

#ifdef __cplusplus
}
#endif

#endif
