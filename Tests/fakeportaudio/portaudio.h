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

/*
    Stands in for the header of the PortAudio library, which isn't needed to build the tests: only what the output plugin
    uses. The functions are in fakeportaudio.c.
*/

#ifndef FAKEPORTAUDIO_PORTAUDIO_H
#define FAKEPORTAUDIO_PORTAUDIO_H

typedef int PaError;
typedef enum PaErrorCode {
    paNoError = 0,
    paNotInitialized = -10000,
    paUnanticipatedHostError = -9999,
    paInvalidChannelCount = -9998,
    paInvalidSampleRate = -9997,
    paInvalidDevice = -9996,
    paSampleFormatNotSupported = -9994,
    paBadStreamPtr = -9988,
    paDeviceUnavailable = -9985,
    paStreamIsStopped = -9983,
    paStreamIsNotStopped = -9982,
} PaErrorCode;

typedef int PaDeviceIndex;
typedef int PaHostApiIndex;
typedef double PaTime;
typedef void PaStream;
typedef unsigned long PaSampleFormat;
typedef unsigned long PaStreamFlags;
typedef unsigned long PaStreamCallbackFlags;

#define paFloat32 ((PaSampleFormat)0x01)
#define paInt32 ((PaSampleFormat)0x02)
#define paInt24 ((PaSampleFormat)0x04)
#define paInt16 ((PaSampleFormat)0x08)
#define paInt8 ((PaSampleFormat)0x10)

#define paNoFlag ((PaStreamFlags)0)
#define paFramesPerBufferUnspecified (0)

typedef enum PaHostApiTypeId {
    paDirectSound = 1,
    paMME = 2,
} PaHostApiTypeId;

typedef struct PaHostApiInfo {
    PaHostApiTypeId type;
    const char *name;
} PaHostApiInfo;

typedef struct PaDeviceInfo {
    const char *name;
    PaHostApiIndex hostApi;
    int maxOutputChannels;
    PaTime defaultLowOutputLatency;
    double defaultSampleRate;
} PaDeviceInfo;

typedef struct PaStreamParameters {
    PaDeviceIndex device;
    int channelCount;
    PaSampleFormat sampleFormat;
    PaTime suggestedLatency;
    void *hostApiSpecificStreamInfo;
} PaStreamParameters;

typedef struct PaStreamCallbackTimeInfo {
    PaTime outputBufferDacTime;
} PaStreamCallbackTimeInfo;

typedef enum PaStreamCallbackResult {
    paContinue = 0,
    paComplete = 1,
    paAbort = 2,
} PaStreamCallbackResult;

typedef int PaStreamCallback (
    const void *input,
    void *output,
    unsigned long frameCount,
    const PaStreamCallbackTimeInfo *timeInfo,
    PaStreamCallbackFlags statusFlags,
    void *userData);

PaError
Pa_Initialize (void);

PaError
Pa_Terminate (void);

const char *
Pa_GetErrorText (PaError err);

PaDeviceIndex
Pa_GetDeviceCount (void);

PaDeviceIndex
Pa_GetDefaultOutputDevice (void);

const PaDeviceInfo *
Pa_GetDeviceInfo (PaDeviceIndex device);

const PaHostApiInfo *
Pa_GetHostApiInfo (PaHostApiIndex api);

PaError
Pa_IsFormatSupported (const PaStreamParameters *input, const PaStreamParameters *output, double samplerate);

PaError
Pa_OpenStream (
    PaStream **stream,
    const PaStreamParameters *input,
    const PaStreamParameters *output,
    double samplerate,
    unsigned long frames_per_buffer,
    PaStreamFlags flags,
    PaStreamCallback *callback,
    void *user_data);

PaError
Pa_CloseStream (PaStream *stream);

PaError
Pa_StartStream (PaStream *stream);

PaError
Pa_StopStream (PaStream *stream);

PaError
Pa_AbortStream (PaStream *stream);

PaError
Pa_IsStreamStopped (PaStream *stream);

PaError
Pa_IsStreamActive (PaStream *stream);

#endif
