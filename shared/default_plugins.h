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

#ifndef default_plugins_h
#define default_plugins_h

// The output and GUI plugins which are used when the "output_plugin" and "gui_plugin" config variables are not set.
//
// Meson defines both for every platform (meson.build, options default_output_plugin and default_gui_plugin).
// The Xcode project defines DDB_DEFAULT_OUTPUT_PLUGIN="coreaudio" itself, next to OSX_APPBUNDLE (macOS always
// defaults to coreaudio). The fallbacks here are only for builds which define neither.
//
// The GUI plugin value is the name of the plugin file, ddb_gui_<name>, not the plugin id.

#ifndef DDB_DEFAULT_OUTPUT_PLUGIN
#    ifdef OSX_APPBUNDLE
#        define DDB_DEFAULT_OUTPUT_PLUGIN "coreaudio"
#    else
#        define DDB_DEFAULT_OUTPUT_PLUGIN "alsa"
#    endif
#endif

#ifndef DDB_DEFAULT_GUI_PLUGIN
#    define DDB_DEFAULT_GUI_PLUGIN "GTK3"
#endif

#endif /* default_plugins_h */
