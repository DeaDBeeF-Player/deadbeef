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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "../../../shared/platformfile.h"
#include "presetfiles.h"

void
converter_remove_file_of_renamed_preset (const char *folder, const char *old_title, const char *new_title) {
    if (!old_title || !strcmp (old_title, new_title)) {
        return;
    }

    char old_path[PLATFORM_PATH_MAX];
    char new_path[PLATFORM_PATH_MAX];
    if (snprintf (old_path, sizeof (old_path), "%s/%s.txt", folder, old_title) >= sizeof (old_path)
        || snprintf (new_path, sizeof (new_path), "%s/%s.txt", folder, new_title) >= sizeof (new_path)) {
        return;
    }

    if (!platform_same_file (old_path, new_path)) {
        platform_unlink (old_path);
    }
    else if (!strcasecmp (old_title, new_title)) {
        // The file system takes both names for the same: the file was saved, but it still has the old name
        (void)rename (old_path, new_path);
    }
}

int
converter_save_preset_with_title (
    const char *folder,
    char **title,
    const char *new_title,
    int (*save) (void *preset),
    void *preset) {
    // The preset keeps the new title only if it was saved: the next attempt needs the old one again
    char *old_title = *title;
    *title = strdup (new_title);
    int err = save (preset);
    if (err) {
        free (*title);
        *title = old_title;
        return err;
    }

    converter_remove_file_of_renamed_preset (folder, old_title, *title);
    free (old_title);
    return 0;
}
