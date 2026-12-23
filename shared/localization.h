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

// The macros for translated texts, for the player and its plugins:
//
//     _("Text")                               the translation of a text
//     C_("context", "Text")                   the same, for a text which has different translations in different places
//     P_("%d track", "%d tracks", count)      the plural form for count
//     N_("Text")                              only marks the text, for example in a static array: use _() on it later
//
// They use the tinytext library, which the player initializes (main.c). A build without localization (ENABLE_NLS is 0
// or not defined) doesn't have the library, and the macros give the text itself.

#ifndef localization_h
#define localization_h

#ifdef HAVE_CONFIG_H
#    include <config.h>
#endif

#if ENABLE_NLS
#    include "../external/tinytext/src/tinytext.h"
#else
#    define _(s) (s)
#    define C_(context, s) (s)
#    define P_(s, plural, n) ((n) == 1 ? (s) : (plural))
#    define N_(s) s
#endif

#endif /* localization_h */
