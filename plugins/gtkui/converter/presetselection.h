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

#ifndef presetselection_h
#define presetselection_h

#include <deadbeef/deadbeef.h>
#include "../../converter/converter.h"

#ifdef __cplusplus
extern "C" {
#endif

// The settings with the names of the selected presets, the same as in CocoaUI
#define CONVERTER_ENCODER_PRESET_NAME_KEY "converter.encoder_preset_name"
#define CONVERTER_DSP_PRESET_NAME_KEY "converter.dsp_preset_name"

// Older versions saved the selected presets as indexes in the lists of the converter plugin. This replaces them with the
// names, so that the same presets stay selected. It does nothing when it was done before.
// The converter plugin must still have the lists which it loaded at the start: call this before presets can be edited.
void
converter_import_selected_presets (DB_functions_t *deadbeef, ddb_converter_t *converter);

#ifdef __cplusplus
}
#endif

#endif /* presetselection_h */
