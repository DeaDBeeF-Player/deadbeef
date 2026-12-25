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

#ifndef ActionDisplayName_h
#define ActionDisplayName_h

#import <Foundation/Foundation.h>

/// The translated text to show for one name of the title of a plugin action. `name` doesn't need to be terminated.
NSString *
DdbActionDisplayName (const char *name, size_t len);

/// The translated names of the title of a plugin action, from the outermost submenu to the item
NSArray<NSString *> *
DdbActionDisplayPath (const char *title);

#endif /* ActionDisplayName_h */
