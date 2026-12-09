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

// Wrapper for the upstream libdispatch header <os/generic_win_base.h>.
//
// The upstream header unconditionally typedefs mode_t and pthread_attr_t, which
// conflicts with the definitions provided by the MinGW-w64 headers (sys/types.h
// and winpthreads' pthread.h). Make the real header skip those typedefs, so that
// unmodified upstream libdispatch can be used on MinGW.

#ifndef deadbeef_os_generic_win_base_h
#define deadbeef_os_generic_win_base_h

#include <sys/types.h>
#include <pthread.h>

// the real header skips its mode_t typedef when HAVE_MODE_T is defined
#ifndef HAVE_MODE_T
#define HAVE_MODE_T 1
#endif

// the real header has no guard for pthread_attr_t: redirect its typedef to an unused name
#define pthread_attr_t deadbeef_dispatch_unused_pthread_attr_t
#include_next <os/generic_win_base.h>
#undef pthread_attr_t

#endif
