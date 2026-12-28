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

// File functions which differ between the platforms: posix/platformfile.c and windows/platformfile.c.
// All paths are UTF-8. On Windows both "/" and "\" are separators.

#ifndef platformfile_h
#define platformfile_h

#include <limits.h>
#include <stddef.h>

// The size of a buffer for the longest path. (The PATH_MAX of Windows comes from mingw32_layer.h.)
#define PLATFORM_PATH_MAX PATH_MAX

// open and unlink. Files are always opened in binary mode.
int
platform_open (const char *path, int flags, int mode);

int
platform_unlink (const char *path);

int
platform_path_exists (const char *path);

// Whether both paths exist, and are of the same file.
int
platform_same_file (const char *path1, const char *path2);

// Creates the folder and the missing ones above it. Returns 0 when it exists in the end. After a failure the path can be
// cut to the folder which couldn't be created.
int
platform_make_dirs (char *path);

// The home folder of the user. Returns 0 on success, otherwise the result is an empty string.
int
platform_home_dir (char *out, size_t size);

// The value of an environment variable which holds a path. The caller frees it. NULL when it isn't set.
char *
platform_getenv_path (const char *name);

// The folder for temporary files. Returns 0 on success, otherwise the result is an empty string.
int
platform_temp_dir (char *out, size_t size);

// Whether the location of a track is the full path of a file: not a relative path, not a URL ("file://" neither), and not
// a file inside an archive ("zip://"). On Windows it starts with a drive ("C:/"), or with a server ("//server/share").
int
platform_is_local_path (const char *path);

int
platform_is_separator (char c);

// The last separator of the path, or NULL.
char *
platform_last_separator (const char *path);

// Makes a part of a path which can be appended to another folder: "C:/Music" becomes "/C/Music".
void
platform_path_as_subfolder (const char *path, char *out, size_t size);

// Whether a file can have this name: it isn't empty, "." or "..", and has no separator and no other character which file
// names can't have on this platform.
int
platform_is_file_name_allowed (const char *name);

// Whether the system can open a file with this path. Windows allows 259 UTF-16 units, and 255 for each name in the path;
// elsewhere only PATH_MAX counts, and the result is always true.
int
platform_path_fits (const char *path);

// Whether a new file may be renamed over this one: not when the user may not write to it. The system itself only looks at the
// permissions of the folder; except on Windows, where the renaming fails, so the result is always true there.
int
platform_may_replace_file (const char *path);

// The path of a temporary file, in the same folder as `path`, which is renamed to `path` when it's complete: `path` with the
// suffix. On Windows, where a path with a suffix is too long much sooner, it's a short name which no file has when the suffix
// doesn't fit. Returns 0 on success. Otherwise the result is an empty string: it's never a truncated name, which could be the
// one of the file itself.
int
platform_temp_path_for (const char *path, const char *suffix, char *out, size_t size);

// The path of the file which is really written: if `path` is a symbolic link, the file which it finally points to, otherwise
// `path` itself. A file which is renamed over a link replaces the link and leaves the real file as it was, so the temporary
// file has to be made for, and renamed to, this path. Links in the folders above are left as they are, as they don't matter
// for that. The real file doesn't need to exist: it's created then. On Windows the result is always `path`.
// Returns 0 on success. Otherwise, with links which point to each other or a path which is too long, the result is an empty
// string.
int
platform_resolve_link (const char *path, char *out, size_t size);

// Gives the file `to` the permissions of the file `from`, when that exists: a new file which is going to replace an old one
// should be accessible to the same users. Does nothing on Windows.
void
platform_copy_permissions (const char *from, const char *to);

#endif /* platformfile_h */
