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

#ifndef failedfiles_h
#define failedfiles_h

#ifdef __cplusplus
extern "C" {
#endif

// The number of files which are named in the message
#define DDB_MAX_FAILED_FILE_NAMES 5

// The files of one run which failed, for one message at its end. Counts all, and keeps only the names of the first ones.
// Starts filled with zeros. Not to be used by two threads at the same time.
typedef struct {
    unsigned count;
    unsigned name_count;
    char *names[DDB_MAX_FAILED_FILE_NAMES]; // without the folders, allocated
} ddb_failed_files_t;

// Returns the part after the last separator
const char *
ddb_file_name_of_path (const char *path);

void
ddb_failed_files_add (ddb_failed_files_t *files, const char *uri);

// For the result of convert2 of the converter plugin, which also returns an error for the file which was being converted
// when the user cancelled. This is no failure.
void
ddb_failed_files_add_conversion (ddb_failed_files_t *files, const char *uri, int result, int cancelled);

// Frees the names, not the structure
void
ddb_failed_files_clear (ddb_failed_files_t *files);

#ifdef __cplusplus
}
#endif

#endif /* failedfiles_h */
