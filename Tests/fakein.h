/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2018 Oleksiy Yakovenko and other contributors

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

#ifndef fakein_h
#define fakein_h

#ifdef __cplusplus
extern "C" {
#endif

// amount of sleep (µsec) on each read, for simulating slow streaming
void
fakein_set_sleep (int sleep);

// format of the tracks which are opened from now on (32 bit float; 1 or 2 channels), the default is 44100, 2
void
fakein_set_format (int samplerate, int channels);

// value of all samples of the given frame in the track "/ramp.fake"
float
fakein_ramp_value (int frame);

#ifdef __cplusplus
}
#endif

#endif /* fakein_h */
