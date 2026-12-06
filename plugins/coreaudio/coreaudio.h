/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2023 Oleksiy Yakovenko and other contributors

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

#ifndef coreaudio_h
#define coreaudio_h

// Command IDs for the CoreAudio output plugin's plugin.command method.
// Only valid for the plugin with id "coreaudio".
enum {
    // int command (DDB_COREAUDIO_CMD_GET_OUTPUT_LATENCY_MS)
    // Returns the output latency in milliseconds, as reported by the device
    // (device latency + safety offset + stream latency), or 0 if unknown.
    // Used to delay the visualization data, to keep it in sync with the audio, e.g. on AirPlay.
    // Safe to call from the audio thread.
    DDB_COREAUDIO_CMD_GET_OUTPUT_LATENCY_MS = 1001,
};

#endif /* coreaudio_h */
