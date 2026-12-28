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

// The artwork plugin for the tests, without downloads and without the formats which need a library. Another plugin in the
// same program has a global variable "plugin" too, "deadbeef" is that of the player, and two files of this plugin have static
// variables with the same names.

#undef USE_METAFLAC
#undef USE_OGG
#undef USE_OPUS
#undef USE_VFS_CURL

#define plugin artwork_plugin
#define deadbeef artwork_deadbeef

#include "../plugins/artwork/artwork.c"

#undef trace
#include "../plugins/artwork/artwork_internal.c"

#undef trace
#define sync_queue cache_sync_queue
#include "../plugins/artwork/cache.c"
