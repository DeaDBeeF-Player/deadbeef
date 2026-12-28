/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2025 Oleksiy Yakovenko and other contributors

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

// Track URIs of local files and deleting them. Header only, no dependencies.
//
// A track URI is a plain path ("/a/b", "C:\a\b", "C:/a/b", "\\server\share\a") or "file://" followed by the path. The text after
// "file://" is the path itself, NOT percent-encoded (DeaDBeeF writes it as is), so "#", "?" and "%41" in it are
// ordinary characters. NSURL URLWithString: would cut the path at "#"/"?" and decode "%41": don't use it for track URIs.

#ifndef fileuri_h
#define fileuri_h

#include <stddef.h>
#include <string.h>

// 1 for "\\server\share\file". The share alone isn't a file, and "\\.\" and "\\?\" are devices and raw paths.
static inline int
ddb_is_windows_network_path (const char *path) {
    if (strncmp (path, "\\\\", 2) || path[2] == '.' || path[2] == '?') {
        return 0;
    }
    path += 2;
    for (int i = 0; i < 2; i++) { // the server, the share
        size_t length = strcspn (path, "/\\");
        if (length == 0 || path[length] == 0) {
            return 0;
        }
        path += length + 1;
    }
    return path[0] != 0;
}

// The file system path inside the URI (a pointer into uri), or NULL when the URI is not a local file.
static inline const char *
ddb_file_uri_path (const char *uri) {
    if (uri == NULL || uri[0] == 0) {
        return NULL;
    }
    const char *path = uri;
    if (!strncmp (uri, "file://", 7)) {
        path = uri + 7;
        // "file:///C:/dir/file": drop the slash before the drive letter
        if (path[0] == '/' && ((path[1] >= 'A' && path[1] <= 'Z') || (path[1] >= 'a' && path[1] <= 'z')) && path[2] == ':') {
            path++;
        }
    }
    if (path[0] == '/' || ddb_is_windows_network_path (path)) {
        return path;
    }
    if (((path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z')) && path[1] == ':'
        && (path[2] == '/' || path[2] == '\\')) {
        return path;
    }
    return NULL;
}

// What delete_file does with a path.
typedef struct {
    void *ctx;
    int (*move_to_trash) (void *ctx, const char *path); // 1: the file is in the trash now
    int (*unlink_file) (void *ctx, const char *path); // 0: the file is deleted, as unlink returns it
    int (*file_exists) (void *ctx, const char *path); // after unlink_file failed. 1 also when it isn't known
} ddb_file_ops_t;

// 1 when the file is gone and the track may leave the playlists, 0 when it must stay (not a local file URI, the
// move to the trash failed, unlink failed and the file exists or can't be reached).
static inline int
ddb_delete_file_uri (const char *uri, int use_trash, const ddb_file_ops_t *ops) {
    const char *path = ddb_file_uri_path (uri);
    if (path == NULL) {
        return 0;
    }
    if (use_trash) {
        return ops->move_to_trash (ops->ctx, path) ? 1 : 0;
    }
    return ops->unlink_file (ops->ctx, path) == 0 || !ops->file_exists (ops->ctx, path);
}

#endif /* fileuri_h */
