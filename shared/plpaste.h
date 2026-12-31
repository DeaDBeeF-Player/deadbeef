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

#ifndef plpaste_h
#define plpaste_h

#include <stddef.h>
#include <deadbeef/deadbeef.h>

#ifdef __cplusplus
extern "C" {
#endif

/// Pastes copies of `items` into `plt` before the first selected item,
/// or at the end of `plt` if no items are selected.
/// Deselects all items and updates the playlist cursor.
/// Returns 1 if items were inserted, 0 if `items` is empty or insertion could not begin.
int
plt_paste_items (ddb_playlist_t *plt, ddb_playItem_t * const *items, size_t count);

/// Moves or copies the tracks of `from` with these indices (ascending) into `to`, before `before`, or at the end.
/// Tracks which come from another playlist are added tracks for autosort; reordering `to` doesn't sort it.
void
plt_drop_items (
    ddb_playlist_t *to,
    ddb_playItem_t *before,
    ddb_playlist_t *from,
    uint32_t *indices,
    int count,
    int copy);

#ifdef __cplusplus
}
#endif

#endif /* plpaste_h */
