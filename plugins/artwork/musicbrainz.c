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

extern DB_functions_t *deadbeef;
extern ddb_artwork_plugin_t plugin;

#define trace(...) { deadbeef->log_detailed (&plugin.plugin.plugin, 0, __VA_ARGS__); }

#define MB_ID_LENGTH 36
#define MB_BUFFER_LENGTH 4096

#define MB_ID_URL "http://musicbrainz.org/ws/2/release-group/?query=artist:%%22%s%%22%%20AND%%20release:%%22%s%%22"
#define MB_ID_STRING "<release-group id=\""

#define MB_ART_URL "http://coverartarchive.org/release-group/%s/"
#define MB_ART_LIST_BUFFER_LENGTH 0x40000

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

int fetch_from_musicbrainz (const char *artist, const char *album, const char *dest) {
    if (!artist || !album) {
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
    char buffer[MB_BUFFER_LENGTH+1];
    const size_t id_size = _http_request_with_retry(id_url, buffer, sizeof(buffer));
    free(id_url);
    if (!id_size) {
        trace("fetch_from_musicbrainz: failed to read (%zu)\n", id_size);
        return -1;
    }

    char *mbid = strstr(buffer, MB_ID_STRING);
    if (!mbid || mbid+sizeof(MB_ID_STRING)+MB_ID_LENGTH > buffer+id_size) {
        trace("fetch_from_musicbrainz: release-group ID not found in response (%zu bytes)\n", id_size);
        return -1;
    }

    mbid += sizeof(MB_ID_STRING)-1;
    *(mbid + MB_ID_LENGTH) = '\0';
    char art_url[sizeof(MB_ART_URL) + MB_ID_LENGTH];
    snprintf(art_url, sizeof(art_url), MB_ART_URL, mbid);

    trace("fetch_from_musicbrainz: get art list for the MBID %s\n", art_url);
    // the JSON can only be parsed in full, and the list of images can be long
    char *art_list = malloc(MB_ART_LIST_BUFFER_LENGTH);
    if (!art_list) {
        return -1;
    }
    const size_t art_size = _http_request_with_retry(art_url, art_list, MB_ART_LIST_BUFFER_LENGTH);
    if (!art_size) {
        trace("fetch_from_musicbrainz: failed to read (%zu)\n", art_size);
        free(art_list);
        return -1;
    }

    json_error_t error;
    json_t *root = json_loadb(art_list, art_size, 0, &error);
    free(art_list);
    if (!root) {
        trace("fetch_from_musicbrainz: invalid JSON in response (%zu bytes): %s\n", art_size, error.text);
        return -1;
    }

    const char *image_url = NULL;
    json_t *images = json_object_get(root, "images");
    for (size_t i = 0; i < json_array_size(images) && !image_url; i++) {
        json_t *thumbnails = json_object_get(json_array_get(images, i), "thumbnails");
        image_url = json_string_value(json_object_get(thumbnails, "large"));
    }

    int res = -1;
    if (image_url) {
        trace("fetch_from_musicbrainz: download image %s\n", image_url);
        res = copy_file(image_url, dest);
    }
    else {
        trace("fetch_from_musicbrainz: large thumb not found in response (%zu bytes)\n", art_size);
    }

    json_decref(root);
    return res;
}
