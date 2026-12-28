/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2025 Oleksiy Yakovenko and other contributors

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

#ifndef __DSPCONFIG_H
#define __DSPCONFIG_H

#include <gtk/gtk.h>

void
dsp_setup_init (GtkWidget *prefwin);

void
dsp_setup_free (void);

void
dsp_setup_chain_changed (void);

/// To be called after the equalizer panel has changed the playing equalizer
void
dsp_setup_equalizer_changed (void);

/// To be called after another window has changed the list of presets, or the names in it
void
dsp_setup_presets_changed (void);

#endif

