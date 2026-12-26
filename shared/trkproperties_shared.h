/*
 DeaDBeeF -- the music player
 Copyright (C) 2009-2016 Oleksiy Yakovenko and other contributors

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


#ifndef ____trkproperties_shared__
#define ____trkproperties_shared__

#include <deadbeef/deadbeef.h>

extern const char *trkproperties_types[];
extern const char *trkproperties_hc_props[];

int
trkproperties_build_key_list (const char ***pkeys, int props, DB_playItem_t **tracks, int numtracks);

void
trkproperties_free_track_list (DB_playItem_t ***tracks, int *numtracks);

void
trkproperties_build_track_list_for_ctx (ddb_playlist_t *plt, int ctx, DB_playItem_t ***_tracks, int *_numtracks);

void
trkproperties_reload_tags (DB_playItem_t **tracks, int numtracks);

int
trkproperties_get_field_value (char *out, int size, const char *key, DB_playItem_t **tracks, int numtracks);

/// Tells whether tags written to these tracks also become the tags of other tracks, because a CUE sheet (a separate file
/// or an embedded one) divides their audio file into several tracks.
/// A track which has a file of its own in the CUE sheet doesn't count. A file of which only the first track is left in
/// the playlist isn't recognized.
/// All tracks have to be of the same playlist, or of the media library.
int
trkproperties_cue_tracks_share_file (DB_playItem_t **tracks, int numtracks);

/// Tells whether a new metadata field can have this name (without spaces around it): it isn't empty or made of spaces,
/// doesn't start like the names of the internal fields, and has no "=" or control characters.
int
trkproperties_field_name_allowed (const char *name);

#endif /* defined(____trkproperties_shared__) */
