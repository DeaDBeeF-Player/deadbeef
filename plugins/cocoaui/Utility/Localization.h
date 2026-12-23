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

// The macros of shared/localization.h for Objective-C: _(), C_() and P_() take C strings and NSStrings, and return what
// they are given:
//
//     label.stringValue = _(@"Output device:");
//     snprintf (buffer, sizeof (buffer), _("%d tracks"), count);
//     [NSString stringWithFormat:P_(@"%d track", @"%d tracks", count), count];
//
// The compiler checks the arguments of translated format strings in both cases.

#ifndef Localization_h
#define Localization_h

#import <Foundation/Foundation.h>
#include "../../../shared/localization.h"

#if ENABLE_NLS

#    define LOCALIZATION_OVERLOAD static inline __attribute__ ((overloadable))

LOCALIZATION_OVERLOAD const char *
cocoaui_localized (const char *context, const char *text) __attribute__ ((format_arg (2)));

LOCALIZATION_OVERLOAD NSString *
cocoaui_localized (const char *context, NSString *text) __attribute__ ((format_arg (2)));

LOCALIZATION_OVERLOAD const char *
cocoaui_localized_plural (const char *text, const char *plural, unsigned long n)
    __attribute__ ((format_arg (1), format_arg (2)));

LOCALIZATION_OVERLOAD NSString *
cocoaui_localized_plural (NSString *text, NSString *plural, unsigned long n)
    __attribute__ ((format_arg (1), format_arg (2)));

LOCALIZATION_OVERLOAD const char *
cocoaui_localized (const char *context, const char *text) {
    return tinytext_get (context, text);
}

LOCALIZATION_OVERLOAD NSString *
cocoaui_localized (const char *context, NSString *text) {
    const char *original = text.UTF8String;
    const char *translated = tinytext_get (context, original);
    return translated == original ? text : @(translated);
}

LOCALIZATION_OVERLOAD const char *
cocoaui_localized_plural (const char *text, const char *plural, unsigned long n) {
    return tinytext_get_plural (NULL, text, plural, n);
}

LOCALIZATION_OVERLOAD NSString *
cocoaui_localized_plural (NSString *text, NSString *plural, unsigned long n) {
    return @(tinytext_get_plural (NULL, text.UTF8String, plural.UTF8String, n));
}

#    undef _
#    undef C_
#    undef P_
#    define _(s) cocoaui_localized (NULL, s)
#    define C_(context, s) cocoaui_localized (context, s)
#    define P_(s, plural, n) cocoaui_localized_plural (s, plural, n)

#endif

#endif /* Localization_h */
