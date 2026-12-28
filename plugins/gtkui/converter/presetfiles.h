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

#ifndef presetfiles_h
#define presetfiles_h

#ifdef __cplusplus
extern "C" {
#endif

// Deletes the file which a preset had before it got another title. Call it after the preset was saved with the new title.
// folder: the one of the presets, old_title: NULL for a new preset.
void
converter_remove_file_of_renamed_preset (const char *folder, const char *old_title, const char *new_title);

// Saves a preset with a new title: calls save (preset), which returns 0 if it succeeded, and then removes the file with
// the old title. title: the allocated title of the edited preset, NULL inside for a new one. It is the new one while
// saving, and stays so after a success. After a failure the old title and the old file are kept, for the next attempt.
// Returns the result of save.
int
converter_save_preset_with_title (
    const char *folder,
    char **title,
    const char *new_title,
    int (*save) (void *preset),
    void *preset);

#ifdef __cplusplus
}
#endif

#endif /* presetfiles_h */
