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

#ifndef scope_render_h
#define scope_render_h

#include "../scope/scope.h"
#include "visrender.h"

#ifdef __cplusplus
extern "C" {
#endif

/// Draw the whole scope. The draw data is generated for the size of the surface, with the Y axis flipped.
void
ddb_scope_render (
    const ddb_vis_surface_t *surface,
    const ddb_scope_draw_data_t *draw_data,
    uint32_t color,
    uint32_t background);

#ifdef __cplusplus
}
#endif

#endif /* scope_render_h */
