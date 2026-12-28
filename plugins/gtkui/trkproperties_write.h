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

#ifndef trkproperties_write_h
#define trkproperties_write_h

#include <deadbeef/deadbeef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TRKPROPERTIES_WRITTEN = 0, // also a track whose tags are only in the playlist, such as a stream
    TRKPROPERTIES_FAILED,
    TRKPROPERTIES_LEFT_OUT, // the writing was cancelled before
    TRKPROPERTIES_SHARED_CUE_FILE, // never written, because several tracks of a CUE sheet share the file
} trkproperties_write_result_t;

// Prepares the results for trkproperties_write_tags: finds the tracks which can't be written because they share their
// file through a CUE sheet, and writes the files to the log.
// orig_tracks: the tracks in the playlist, because the others of the CUE sheet are looked up there.
// results: gets TRKPROPERTIES_SHARED_CUE_FILE or TRKPROPERTIES_WRITTEN for each track.
void
trkproperties_leave_out_shared_cue_files (
    DB_playItem_t **orig_tracks,
    int numtracks,
    trkproperties_write_result_t *results);

// Writes the tags of the tracks to their files, and gives the tracks the tags which are in the files then (see
// trkproperties_write_track). Doesn't use the user interface: for a thread.
// results: gets one result for each track. Has to be prepared by trkproperties_leave_out_shared_cue_files.
// will_write: is called before each file, and returns 0 to cancel the writing.
void
trkproperties_write_tags (
    DB_playItem_t **tracks,
    int numtracks,
    trkproperties_write_result_t *results,
    int (*will_write) (DB_playItem_t *track, void *user_data),
    void *user_data);

// Gives the original tracks in the playlist the tags of the edited copies, if they were written, and marks their playlists as
// changed.
// The copies of tracks which share their file through a CUE sheet get the tags of the originals back.
// Returns the number of tracks which were not written, but can be written another time.
int
trkproperties_update_written_tracks (
    DB_playItem_t **orig_tracks,
    DB_playItem_t **tracks,
    int numtracks,
    const trkproperties_write_result_t *results);

// The names (without the folders) of the first files which couldn't be written, one per line, allocated.
// count: gets the number of all files which couldn't be written.
char *
trkproperties_failed_file_names (
    DB_playItem_t **tracks,
    int numtracks,
    const trkproperties_write_result_t *results,
    int max_names,
    int *count);

#ifdef __cplusplus
}
#endif

#endif /* trkproperties_write_h */
