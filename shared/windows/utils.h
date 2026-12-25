/*
    shared/windows/utils.h
    Copyright (C) 2018-2023 Jakub Wasylków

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

#include <wchar.h>

// convert from UTF-8 and UTF-16 (WCHAR_T) and vice-versa
// works as junk_iconv() and has same argument strucutre
int win_charset_conv (const void *in, int inlen, void *out, int outlen, const char *cs_in, const char *cs_out);

// convert an UTF-8 path to a wide path with backslashes, to be freed by the caller; NULL on failure
wchar_t *win_wide_path (const char *path);

// path_short converts path to DOS path (8.3 naming, ASCII)
int path_short(const char * path_in, char * path_out, int len);

// path_long expands given path
int path_long(const char * path_in, char * path_out, int len);

// declare the process per monitor DPI aware (version 2), to be called before it makes a window; not for the GTK UIs,
// for which GTK sets up its own DPI awareness
void windows_set_per_monitor_dpi_awareness (void);

// replace arguments with UTF-8 formatted arguments from win32 api
void windows_arg_fix(int *argc, char **argv);
