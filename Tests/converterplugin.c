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

// The converter plugin for the tests. These names are also used in the player, which is in the same program.

#define deadbeef converter_deadbeef
#define dsp_preset_free converter_dsp_preset_free
#define dsp_preset_load converter_dsp_preset_load
#define dsp_preset_save converter_dsp_preset_save

#include "../plugins/converter/converter.c"

// The command line of an encoder, as the conversion makes it
int
converter_test_encoder_cmdline (const char *encoder, char *enc, size_t size, const char *input, const char *output) {
    ddb_encoder_preset_t preset = { .encoder = (char *)encoder };
    char escaped_out[PLATFORM_ESCAPED_PATH_MAX];
    if (_escape_path (output, escaped_out, sizeof (escaped_out)) < 0) {
        return -1;
    }
    return _get_encoder_cmdline (&preset, enc, size, escaped_out, output, input);
}
