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

#include <stdlib.h>
#include "../../../shared/scriptable/scriptable_dsp.h"
#include "../../../shared/scriptable/scriptable_encoder.h"
#include "presetselection.h"

// Nothing can have this index
#define NOT_SAVED (-2)

static void
_replace_index_with_name (
    DB_functions_t *deadbeef,
    const char *index_key,
    const char *name_key,
    scriptableItem_t *list,
    const char *title) {
    char name[1024];
    deadbeef->conf_get_str (name_key, "", name, sizeof (name));

    // The last choice made in this window wins over the one of another user interface
    if (title && scriptableItemSubItemForName (list, title)) {
        snprintf (name, sizeof (name), "%s", title);
    }

    // This removes all keys which begin with the text, also the one of the name
    deadbeef->conf_remove_items (index_key);
    if (name[0]) {
        deadbeef->conf_set_str (name_key, name);
    }
}

void
converter_import_selected_presets (DB_functions_t *deadbeef, ddb_converter_t *converter) {
    scriptableItem_t *root = deadbeef->get_shared_scriptable_root ();

    int encoder = deadbeef->conf_get_int ("converter.encoder_preset", NOT_SAVED);
    if (encoder != NOT_SAVED) {
        ddb_encoder_preset_t *preset = encoder >= 0 ? converter->encoder_preset_get_for_idx (encoder) : NULL;
        _replace_index_with_name (
            deadbeef,
            "converter.encoder_preset",
            CONVERTER_ENCODER_PRESET_NAME_KEY,
            scriptableEncoderRoot (root),
            preset ? preset->title : NULL);
    }

    int dsp = deadbeef->conf_get_int ("converter.dsp_preset", NOT_SAVED);
    if (dsp != NOT_SAVED) {
        ddb_dsp_preset_t *preset = dsp >= 0 ? converter->dsp_preset_get_for_idx (dsp) : NULL;
        const char *title = preset ? preset->title : NULL;
        _replace_index_with_name (
            deadbeef,
            "converter.dsp_preset",
            CONVERTER_DSP_PRESET_NAME_KEY,
            scriptableDspRoot (root),
            dsp == -1 ? "Pass-through" : title);
    }

    if (encoder != NOT_SAVED || dsp != NOT_SAVED) {
        deadbeef->conf_save ();
    }
}
