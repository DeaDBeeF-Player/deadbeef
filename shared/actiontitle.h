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

// The title of an action (DB_plugin_action_t) is a path of menus with the item at the end, "View/Show\/Hide Menu".
// A '/' which belongs to a name is written as "\/". The translations have each name of the path as a separate text, with
// its "\/", so a name must be looked up before the "\/" is replaced.

#ifndef actiontitle_h
#define actiontitle_h

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/// Returns the first '/' in `title` which separates two names, or NULL if there is none.
const char *
action_title_find_separator (const char *title);

/// Returns the text to show for one name of a title: the translation, with "\/" replaced with "/".
/// `name` is the name as it is in the title, and `len` is its length.
/// `localize` returns the translation of a text, or the text itself if there is none.
/// The result must be freed with `free`.
char *
action_title_copy_display_name (const char *name, size_t len, const char *(*localize) (const char *text));

#ifdef __cplusplus
}
#endif

#endif /* actiontitle_h */
