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
#include "commonfolder.h"
#include "platformfile.h"

extern DB_functions_t *deadbeef;

// "/Music/Album/track" becomes "/Music/Album", then "/Music", then an empty string
static void
_cut_last_path_component (char *path) {
    char *sep = platform_last_separator (path);
    *(sep ? sep : path) = 0;
}

// The folder has no separator at its end. "/Music/Album2/track" isn't in "/Music/Album".
static int
_is_path_in_folder (const char *path, const char *folder) {
    size_t length = strlen (folder);
    return !strncmp (path, folder, length) && platform_is_separator (path[length]);
}

char *
tracks_get_common_folder (ddb_playItem_t * const *tracks, size_t count) {
    if (count == 0) {
        return strdup ("");
    }

    deadbeef->pl_lock ();
    // start with the folder of the 1st track
    char *folder = strdup (deadbeef->pl_find_meta (tracks[0], ":URI"));
    _cut_last_path_component (folder);
    // go up to the folder which has all tracks
    for (size_t n = 1; n < count && folder[0]; n++) {
        const char *path = deadbeef->pl_find_meta (tracks[n], ":URI");
        while (folder[0] && !_is_path_in_folder (path, folder)) {
            _cut_last_path_component (folder);
        }
    }
    deadbeef->pl_unlock ();
    return folder;
}
