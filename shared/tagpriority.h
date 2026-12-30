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


#ifndef tagpriority_h
#define tagpriority_h

#include <deadbeef/deadbeef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Reads the ID3v2, APEv2 and ID3v1 tags of a file into the track, which must not have tag fields yet.
// For each field the first tag which has it wins, the other ones only add the fields which are missing. The order is
// ID3v2, APEv2, ID3v1; with apev2_first it is APEv2, ID3v2, ID3v1. A player which writes only one of the first two tags
// must read that one first, else its edits are lost.
// All values of a field within one tag are kept. ReplayGain values are taken from any tag.
void
ddb_tags_read_by_priority (DB_functions_t *api, DB_playItem_t *it, DB_FILE *fp, int apev2_first);

// Adds the fields and the ReplayGain values of "tag", which "it" doesn't have, as the tags after the first one do above
void
ddb_tags_add_missing (DB_functions_t *api, DB_playItem_t *it, DB_playItem_t *tag);

#ifdef __cplusplus
}
#endif

#endif /* tagpriority_h */
