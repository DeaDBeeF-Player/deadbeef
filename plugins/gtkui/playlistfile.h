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


#ifndef playlistfile_h
#define playlistfile_h

#include <deadbeef/deadbeef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Playlists and their playlist files: what loading and saving do to a playlist. Separate from the dialogs, so that it can
// be tested without GTK.

// Replaces the contents of plt with those of loaded, a playlist which was filled from the file fname without recording for
// undo. success: whether anything was loaded. title: the new name of plt, or NULL to keep it.
// plt remembers fname; after a failure it has no file, since its old contents are gone.
void
gtkui_playlist_replace_with_loaded (
    DB_functions_t *api,
    ddb_playlist_t *plt,
    ddb_playlist_t *loaded,
    const char *fname,
    int success,
    const char *title);

// Where a loaded playlist goes: it replaces the contents of the current playlist, or with open_new_tab goes to a new
// playlist, which becomes the current one, unless the current one is empty. A new playlist is named title; the current one
// gets this name only with rename_current. After a failure (success is 0) no new playlist is added.
// loaded, fname and success are like in gtkui_playlist_replace_with_loaded.
void
gtkui_playlist_finish_loading (
    DB_functions_t *api,
    ddb_playlist_t *current,
    ddb_playlist_t *loaded,
    const char *fname,
    int success,
    const char *title,
    int rename_current,
    int open_new_tab);

// Saves plt to fname, which becomes its file. Returns 0, or -1 when it can't be written; the file of plt stays then.
int
gtkui_playlist_save_to_file (DB_functions_t *api, ddb_playlist_t *plt, const char *fname);

// The setting "When closing playlist"
enum {
    GTKUI_CLOSE_PLAYLIST_JUST_CLOSE = 0,
    GTKUI_CLOSE_PLAYLIST_WARN = 1, // the default
    GTKUI_CLOSE_PLAYLIST_WARN_AND_OFFER_SAVE = 2,
};

typedef enum {
    GTKUI_CLOSE_PLAYLIST_ANSWER_KEEP,
    GTKUI_CLOSE_PLAYLIST_ANSWER_CLOSE,
    GTKUI_CLOSE_PLAYLIST_ANSWER_SAVE,
} gtkui_close_playlist_answer_t;

// The dialogs of closing
typedef struct {
    void *ctx;
    gtkui_close_playlist_answer_t (*ask) (void *ctx, ddb_playlist_t *plt, int offer_save);
    // returns 0 when the playlist was saved
    int (*save) (void *ctx, ddb_playlist_t *plt);
} gtkui_close_playlist_dialogs_t;

// Removes the playlist, after the questions which the setting behaviour asks for; empty playlists are removed without any.
// Returns 0 when it was removed, -1 when it stays, or was removed in the meantime by something else.
int
gtkui_playlist_close (
    DB_functions_t *api,
    ddb_playlist_t *plt,
    int behaviour,
    const gtkui_close_playlist_dialogs_t *dialogs);

// The same for the playlist at this position
int
gtkui_playlist_close_at_index (
    DB_functions_t *api,
    int idx,
    int behaviour,
    const gtkui_close_playlist_dialogs_t *dialogs);

#ifdef __cplusplus
}
#endif

#endif /* playlistfile_h */
