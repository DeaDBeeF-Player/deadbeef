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

// Members of the standard library which libsidplayfp uses, and which libstdc++ only exports since GCC 9. A plugin which is
// built with a newer compiler would take them from the system, and wouldn't load where that has an older libstdc++. So they
// are compiled into the plugin. Only single members can be added here: a copy of a whole class would have static members of
// its own, for example the ids of the locale facets, and wouldn't work with the rest of the library.
//
// Only for static builds. The check of meson/symbol_versions.py finds what is missing here.

#include <sstream>
#include <string>

#if defined(_GLIBCXX_RELEASE) && _GLIBCXX_RELEASE >= 9
template std::ostringstream::basic_ostringstream ();
template char *std::string::data (); // without optimization, in debug builds
#endif
