/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2021 Oleksiy Yakovenko and other contributors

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

#ifndef __ARTWORK_INTERNAL_H
#define __ARTWORK_INTERNAL_H

#include <limits.h>
#include <deadbeef/deadbeef.h>
#include "artwork.h"

#define min(x,y) ((x)<(y)?(x):(y))
#define max(x,y) ((x)>(y)?(x):(y))

#define FETCH_CONCURRENT_LIMIT 5

struct ddb_cover_info_priv_s {
    // query info
    time_t timestamp; // Last time when the info was used last time
    char filepath[PATH_MAX];
    char album[1000];
    char artist[1000];
    char title[1000];
    // MusicBrainz IDs from the tags, empty if the track doesn't have them
    char mb_release_id[37];
    char mb_release_group_id[37];
    int is_compilation;
    int cover_index; // requested cover index, only valid with @c DDB_ARTWORK_FLAG_USE_COVER_INDEX
    // the @c DDB_ARTWORK_FLAG_ONLY_EMBEDDED, @c DDB_ARTWORK_FLAG_USE_COVER_INDEX,
    // and @c DDB_ARTWORK_FLAG_SKIP_CACHE flags, if requested
    uint32_t query_flags;

    char track_cache_path[PATH_MAX];
    char album_cache_path[PATH_MAX];

    char *blob; // A blob with the image data, or NULL
    uint64_t blob_size; // Size of the blob
    uint64_t blob_image_offset; // offset where the image data starts in the blob
    uint64_t blob_image_size; // size of the image at offset

    int refc; // Reference count, to allow sending the same cover to multiple callbacks

    // prev/next in the list of all alive cover_info_t objects
    struct ddb_cover_info_s *prev;
    struct ddb_cover_info_s *next;
};

// Returns the cover type for the picture type used by ID3v2 APIC, FLAC PICTURE, and Vorbis METADATA_BLOCK_PICTURE.
static inline ddb_artwork_cover_type_t
artwork_cover_type_for_picture_type (int picture_type) {
    if (picture_type < 0 || picture_type > 20) {
        return DDB_ARTWORK_COVER_TYPE_OTHER;
    }
    // The cover types are in the same order as the picture types, starting with DDB_ARTWORK_COVER_TYPE_OTHER
    return (ddb_artwork_cover_type_t)(DDB_ARTWORK_COVER_TYPE_OTHER + picture_type);
}

size_t artwork_http_request(const char *url, char *buffer, const size_t max_bytes);

void artwork_abort_all_http_requests (void);

// Returns 0 after waiting, or -1 with errno set to ECONNABORTED, if the requests were aborted during the wait
int artwork_wait_unless_aborted (int seconds);

int ensure_dir(const char *path);
int copy_file (const char *in, const char *out);
int write_file(const char *out, const char *data, const size_t data_length);

#endif /*__ARTWORK_INTERNAL_H*/
