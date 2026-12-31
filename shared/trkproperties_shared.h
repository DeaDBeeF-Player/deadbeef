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

/// Reads the tags of all the tracks from their files, whether they are selected or not. Streams and subtracks are left out.
/// A track whose file can't be read keeps its tags.
/// Then the playlists of the tracks whose autosort is on for the entire playlist are sorted, so don't call it while iterating
/// over a playlist.
void
trkproperties_reload_tags (DB_playItem_t **tracks, int numtracks);

/// The plugin which plays the track, or NULL.
DB_decoder_t *
trkproperties_decoder_of_track (DB_playItem_t *track);

/// Adds the tags which the file has, and the track in the playlist hasn't, to an edited copy of the track. It must be done
/// before the copy is written, otherwise they would be removed from the file. Only a chapter or another subtrack can
/// lack them, because reloading the tags leaves it out. Other tracks, and those of a CUE sheet, aren't changed.
/// original: the track before the edit
void
trkproperties_add_tags_of_file (DB_playItem_t *edited, DB_playItem_t *original);

/// Writes the tags of the track to its file, then reads them from the file, so that the track has what is really there.
/// The tags aren't read for a stream and for a track of a CUE sheet, whose tags aren't those of the file. If they can't
/// be read, the track keeps the written values.
/// track: an edited copy of the track in the playlist, which gets the result by trkproperties_copy_written_track.
/// Returns 0, or -1 if the tags of a local file couldn't be written.
int
trkproperties_write_track (DB_playItem_t *track);

/// Replaces the tags of a track with those of its copy, and its internal fields with those which the copy has.
void
trkproperties_copy_written_track (DB_playItem_t *to, DB_playItem_t *from);

/// Marks the playlists which have at least one of the tracks as changed, so that they are saved by pl_save_all. Tracks which
/// aren't in a playlist, such as those of the media library, are ignored.
void
trkproperties_mark_playlists_modified (DB_playItem_t **tracks, int numtracks);

int
trkproperties_get_field_value (char *out, int size, const char *key, DB_playItem_t **tracks, int numtracks);

/// Finds the tracks whose audio file is divided into several tracks by a CUE sheet (a separate file or an embedded one).
/// The tags of the file aren't those of a single track, so they must not be written.
/// A track which has a file of its own in the CUE sheet doesn't count. A file of which only the first track is left in
/// the playlist isn't recognized.
/// All tracks have to be of the same playlist, or of the media library.
/// shared: gets 1 or 0 for each track.
/// Returns the number of tracks which were found.
int
trkproperties_find_shared_cue_tracks (DB_playItem_t **tracks, int numtracks, char *shared);

/// Writes a line to the log for each file of the tracks found by trkproperties_find_shared_cue_tracks.
void
trkproperties_log_shared_cue_files (DB_playItem_t **tracks, int numtracks, const char *shared);

/// Tells whether a new metadata field can have this name (without spaces around it): it isn't empty or made of spaces,
/// doesn't start like the names of the internal fields, and has no "=" or control characters.
int
trkproperties_field_name_allowed (const char *name);

#endif /* defined(____trkproperties_shared__) */
