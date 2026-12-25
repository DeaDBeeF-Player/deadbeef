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

#ifndef commonfolder_h
#define commonfolder_h

#include <stddef.h>
#include <deadbeef/deadbeef.h>

/// The folder which has all tracks, directly or in its subfolders, without a separator at its end.
/// An empty string if there is none.
/// Goes through all tracks: not to be called for each update of a user interface.
/// The caller must free the result.
char *
tracks_get_common_folder (ddb_playItem_t * const *tracks, size_t count);

#endif /* commonfolder_h */
