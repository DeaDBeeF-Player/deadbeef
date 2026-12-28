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

// The converter plugin itself, which is compiled by converterplugin.c.

#include "SaveFiles.h"
#include "../plugins/converter/converter.h"

extern "C" DB_plugin_t *
converter_load (DB_functions_t *api);

class ConverterPluginTests : public SaveFilesTests {
};

TEST_F (ConverterPluginTests, save_encoder_preset_keeps_link_and_old_file_after_failure) {
    ddb_converter_t *converter = (ddb_converter_t *)converter_load (deadbeef);
    ddb_encoder_preset_t preset = {};
    preset.title = (char *)"Test";
    preset.ext = (char *)"foo";
    preset.encoder = (char *)"cp %i %o";
    expectSafeSaving ("conf/presets/encoders/Test.txt",
        "title Test\next foo\nencoder cp %i %o\nmethod 0\nid3v2_version 0\ntag_id3v2 0\ntag_id3v1 0\ntag_apev2 0\n"
        "tag_flac 0\ntag_oggvorbis 0\ntag_mp4 0\n", [&] {
        return converter->encoder_preset_save (&preset, 1);
    });
}
