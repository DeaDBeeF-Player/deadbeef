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

#import "ReplayGainTrackFilter.h"

extern DB_functions_t *deadbeef;

static BOOL
_passes_filter (ddb_playItem_t *track, DdbReplayGainTrackFilter filter) {
    ddb_replaygain_settings_t s = {0,};
    s._size = sizeof (ddb_replaygain_settings_t);
    deadbeef->replaygain_init_settings (&s, track);

    switch (filter) {
    case DdbReplayGainTrackFilterAll:
        return YES;
    case DdbReplayGainTrackFilterWithGain:
        return s.has_album_gain || s.has_track_gain;
    case DdbReplayGainTrackFilterWithoutTrackGain:
        return !s.has_track_gain;
    }
    return NO;
}

ddb_playItem_t **
DdbCopyTracksForReplayGain (ddb_playItem_t **tracks, int count, DdbReplayGainTrackFilter filter, int *resultCount) {
    *resultCount = 0;
    if (count <= 0) {
        return NULL;
    }

    ddb_playItem_t **result = calloc (count, sizeof (ddb_playItem_t *));
    int n = 0;
    for (int i = 0; i < count; i++) {
        if (!_passes_filter (tracks[i], filter)) {
            continue;
        }
        deadbeef->pl_item_ref (tracks[i]);
        result[n++] = tracks[i];
    }

    if (n == 0) {
        free (result);
        return NULL;
    }
    *resultCount = n;
    return result;
}
