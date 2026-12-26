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

#ifndef trkproperties_edit_h
#define trkproperties_edit_h

#include <deadbeef/deadbeef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Whether the text at the end of an edit is stored in the tag of all tracks, or their values are kept.
// is_mult: the values of the tracks differ. The edit starts with an empty text then.
// shown_value: the value before the edit, NULL if there is none.
int
trkproperties_is_edit_stored (int is_mult, const char *shown_value, const char *new_text);

// The value of a field of one track as text to edit: several values are joined with "; ". Allocated.
char *
trkproperties_track_value (DB_playItem_t *track, const char *key);

// The name of a new field from what was typed: without the spaces around it, allocated. NULL if a field can't have it.
char *
trkproperties_new_field_name (const char *typed_name);

// The value of a field as text to show and edit, allocated. A value which all tracks have is complete, so that an edit can
// store it again; a list of differing values can be shortened. is_mult: gets whether the values of the tracks differ.
char *
trkproperties_field_value (const char *key, DB_playItem_t **tracks, int numtracks, int *is_mult);

#ifdef __cplusplus
}
#endif

#endif /* trkproperties_edit_h */
