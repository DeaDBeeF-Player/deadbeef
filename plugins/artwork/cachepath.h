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

#ifndef cachepath_h
#define cachepath_h

#include <stddef.h>

// The path of a file in the cover cache: the name with the suffix, and "-" instead of the characters which file names can't
// have. When this is too long for the system, a hash of the name is used instead of the name. Returns 0 on success, otherwise
// the result is an empty string.
int
make_cover_cache_path (const char *folder, const char *name, const char *suffix, char *out, size_t size);

// The folder of a file, or "." for a name without a folder. The caller frees it. Unlike dirname (), whose result is in a buffer
// shared by all threads on macOS, it can be used by several threads at the same time.
char *
make_folder_path (const char *path);

// Creates the folder of a file, and the missing ones above it. Several threads may do that for the same folder at the same
// time. Returns 1 when the folder exists in the end, otherwise 0.
int
ensure_dir (const char *path);

#endif /* cachepath_h */
