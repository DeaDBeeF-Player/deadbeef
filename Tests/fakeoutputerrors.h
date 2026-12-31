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

// The ALSA and PulseAudio output plugins with fake libraries, whose device or server can't be used

#ifndef FAKEOUTPUTERRORS_H
#define FAKEOUTPUTERRORS_H

#include <deadbeef/deadbeef.h>

#ifdef __cplusplus
extern "C" {
#endif

// The errors of the next calls, 0 for success
void
fake_alsa_set_errors (int open_error, int format_error, int params_error);

DB_plugin_t *
fake_alsa_load (DB_functions_t *api);

void
fake_pulse_set_error (int error);

DB_plugin_t *
fake_pulse_load (DB_functions_t *api);

#ifdef __cplusplus
}
#endif

#endif
