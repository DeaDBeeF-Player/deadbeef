/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2019 Oleksiy Yakovenko and other contributors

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

#ifndef eqpreset_h
#define eqpreset_h

#define EQ_PARAM_COUNT 19

// The equalizer of the playing DSP chain. Parameter 0 is the preamp, 1..18 are the bands, all in dB.
// The streamer can replace and free the chain at any time, on its own thread. So the UI uses these functions, which keep
// the chain while they work, and never holds a pointer to the equalizer.
// After a change, call streamer_dsp_refresh (if it was switched on or off) and streamer_dsp_chain_save.

// Returns 1 if the equalizer is switched on, 0 if it's off, and -1 if there is none
int
eq_get_enabled (void);

// Returns 0 on success, and -1 if there is no equalizer
int
eq_set_enabled (int enabled);

// Returns 0 on success, and -1 if there is no equalizer
int
eq_get_params (int first, int count, float *values);

// Returns 0 on success, and -1 if there is no equalizer
int
eq_set_params (int first, int count, const float *values);

// Returns 0 on success
int
eq_preset_save (const char *fname);

int
eq_preset_load (const char *fname, float *preamp, float values[18]);

int
eq_preset_load_fb2k (const char *fname, float values[18]);

#endif /* eqpreset_h */
