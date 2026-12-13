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

    2. Altered source versions must be plainly marked as such, and must not
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

#ifndef relocate_h
#define relocate_h

#include <stddef.h>
#include <deadbeef/deadbeef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DDB_RELOCATE_SCOPE_ACTIVE_PLAYLIST = 0,
    DDB_RELOCATE_SCOPE_ALL_PLAYLISTS = 1,
} ddb_relocate_scope_t;

typedef struct {
    size_t modified_tracks;
    size_t modified_playlists;
} ddb_relocate_result_t;

/// Rewrites @c uri by replacing a leading @c source_path prefix with @c dest_path.
/// Trailing slashes are normalized, directory boundaries are enforced, and URI schemes
/// (such as @c file:// or @c zip://) are preserved when @c source_path has no scheme.
/// @return newly allocated string (caller frees with @c free), or NULL if @c uri does not match
///         or the resulting URI would be identical to @c uri.
char *
ddb_relocate_uri (const char *uri, const char *source_path, const char *dest_path);

/// Relocates matching items' :URI metadata in either the active playlist or all playlists.
/// Marks modified playlists dirty, saves them, notifies DB_EV_PLAYLISTCHANGED,
/// and registers a custom undo operation if @c undo is non-NULL and at least one track changed.
ddb_relocate_result_t
ddb_relocate_playlists (
    DB_functions_t *deadbeef,
    ddb_undo_interface_t *undo,
    const char *source_path,
    const char *dest_path,
    ddb_relocate_scope_t scope);

#ifdef __cplusplus
}
#endif

#endif /* relocate_h */
