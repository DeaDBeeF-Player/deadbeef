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

#include <stdlib.h>
#include <string.h>
#include "failedfiles.h"

#ifdef _WIN32
#    define PATH_SEPARATORS "/\\"
#else
#    define PATH_SEPARATORS "/"
#endif

const char *
ddb_file_name_of_path (const char *path) {
    const char *name = path;
    for (;;) {
        size_t length = strcspn (name, PATH_SEPARATORS);
        if (name[length] == 0) {
            return name;
        }
        name += length + 1;
    }
}

void
ddb_failed_files_add (ddb_failed_files_t *files, const char *uri) {
    files->count++;
    if (files->name_count == DDB_MAX_FAILED_FILE_NAMES) {
        return;
    }
    char *name = strdup (ddb_file_name_of_path (uri));
    if (name) {
        files->names[files->name_count++] = name;
    }
}

void
ddb_failed_files_add_conversion (ddb_failed_files_t *files, const char *uri, int result, int cancelled) {
    if (result != 0 && !cancelled) {
        ddb_failed_files_add (files, uri);
    }
}

void
ddb_failed_files_clear (ddb_failed_files_t *files) {
    for (unsigned i = 0; i < files->name_count; i++) {
        free (files->names[i]);
    }
    memset (files, 0, sizeof (ddb_failed_files_t));
}
