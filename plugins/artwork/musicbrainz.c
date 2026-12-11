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

#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif
#include <jansson.h>
#include <stdlib.h>
#include <string.h>
#include "artwork_internal.h"
#include "escape.h"
#include "musicbrainz.h"

extern DB_functions_t *deadbeef;
extern ddb_artwork_plugin_t plugin;

#define trace(...) { deadbeef->log_detailed (&plugin.plugin.plugin, 0, __VA_ARGS__); }

#define MB_BUFFER_LENGTH 0x100000

#define MB_ID_URL "http://musicbrainz.org/ws/2/release-group/?fmt=json&query=artist:%%22%s%%22%%20AND%%20release:%%22%s%%22"

#define MB_ART_URL "http://coverartarchive.org/%s/%s/"

#define MB_MAX_RETRIES 3
#define MB_RETRY_DELAY_SECONDS 3

// Same as artwork_http_request, but retries while the server responds that it's busy
static size_t
_http_request_with_retry (const char *url, char *buffer, const size_t buffer_size) {
    for (int retry = 0; ; retry++) {
        const size_t size = artwork_http_request(url, buffer, buffer_size);
        if (!size || retry == MB_MAX_RETRIES || !strstr(buffer, "try again later")) {
            return size;
        }
        trace("fetch_from_musicbrainz: server is busy, retry %d of %d in %d sec\n", retry+1, MB_MAX_RETRIES, MB_RETRY_DELAY_SECONDS);
        if (artwork_wait_unless_aborted(MB_RETRY_DELAY_SECONDS) < 0) {
            return 0;
        }
    }
}

// Requests the URL, and parses the response as JSON
static json_t *
_fetch_json (const char *url) {
    // the JSON can only be parsed in full, and the responses can be long
    char *buffer = malloc(MB_BUFFER_LENGTH);
    if (!buffer) {
        return NULL;
    }
    const size_t size = _http_request_with_retry(url, buffer, MB_BUFFER_LENGTH);
    if (!size) {
        trace("fetch_from_musicbrainz: failed to read %s\n", url);
        free(buffer);
        return NULL;
    }

    json_error_t error;
    json_t *root = json_loadb(buffer, size, 0, &error);
    free(buffer);
    if (!root) {
        trace("fetch_from_musicbrainz: invalid JSON in response (%zu bytes): %s\n", size, error.text);
    }
    return root;
}

// The number of the artists credited for the release group, which are mentioned in the artist tag
static int
_count_matching_artists (json_t *release_group, const char *artist_tag) {
    int count = 0;
    json_t *credits = json_object_get(release_group, "artist-credit");
    for (size_t i = 0; i < json_array_size(credits); i++) {
        const char *name = json_string_value(json_object_get(json_array_get(credits, i), "name"));
        if (name && *name && strcasestr(artist_tag, name)) {
            count++;
        }
    }
    return count;
}

// Returns the ID of the release group with the most matching artists, or NULL if there are none.
// The results are sorted by relevance, so the first one wins a tie.
static const char *
_best_release_group_id (json_t *root, const char *artist_tag) {
    const char *best_id = NULL;
    int best_count = -1;
    json_t *release_groups = json_object_get(root, "release-groups");
    for (size_t i = 0; i < json_array_size(release_groups); i++) {
        json_t *release_group = json_array_get(release_groups, i);
        const char *id = json_string_value(json_object_get(release_group, "id"));
        const int count = _count_matching_artists(release_group, artist_tag);
        if (id && count > best_count) {
            best_id = id;
            best_count = count;
        }
    }
    return best_id;
}

int
fetch_from_musicbrainz (const char *artist, const char *album, const char *artist_tag, const char *dest) {
    if (!artist || !album || !artist_tag) {
        return -1;
    }

    char *artist_url = uri_escape(artist, 0);
    char *album_url = uri_escape(album, 0);
    if (!artist_url || !album_url) {
        free(artist_url);
        free(album_url);
        return -1;
    }

    size_t id_url_size = sizeof(MB_ID_URL) + strlen(artist_url) + strlen(album_url) + 1;
    char *id_url = malloc(id_url_size);
    if (id_url) {
        snprintf(id_url, id_url_size, MB_ID_URL, artist_url, album_url);
    }
    free(artist_url);
    free(album_url);
    if (!id_url) {
        return -1;
    }

    trace("fetch_from_musicbrainz: search for release group MBID %s\n", id_url);
    json_t *root = _fetch_json(id_url);
    free(id_url);
    if (!root) {
        return -1;
    }

    const char *mbid = _best_release_group_id(root, artist_tag);
    if (!mbid) {
        trace("fetch_from_musicbrainz: release-group ID not found in response\n");
        json_decref(root);
        return -1;
    }

    const int res = fetch_from_coverartarchive("release-group", mbid, dest);
    json_decref(root);
    return res;
}

int
fetch_from_coverartarchive (const char *entity, const char *mbid, const char *dest) {
    char art_url[200];
    snprintf(art_url, sizeof(art_url), MB_ART_URL, entity, mbid);

    trace("fetch_from_musicbrainz: get art list for the MBID %s\n", art_url);
    json_t *root = _fetch_json(art_url);
    if (!root) {
        return -1;
    }

    // prefer the front cover, otherwise take the first image
    const char *image_url = NULL;
    json_t *images = json_object_get(root, "images");
    for (size_t i = 0; i < json_array_size(images); i++) {
        json_t *image = json_array_get(images, i);
        const char *url = json_string_value(json_object_get(json_object_get(image, "thumbnails"), "large"));
        const int is_front = json_is_true(json_object_get(image, "front"));
        if (url && (!image_url || is_front)) {
            image_url = url;
            if (is_front) {
                break;
            }
        }
    }

    int res = -1;
    if (image_url) {
        trace("fetch_from_musicbrainz: download image %s\n", image_url);
        res = copy_file(image_url, dest);
    }
    else {
        trace("fetch_from_musicbrainz: large thumb not found in response\n");
    }

    json_decref(root);
    return res;
}
