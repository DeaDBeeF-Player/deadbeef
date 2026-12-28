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

// Test of plugins/ffmpeg/windows/localfile.c with the real FFmpeg: a DSF file, which only the ffmpeg plugin plays, is read
// completely, and can be deleted meanwhile. Built with mingw and run under Wine or Windows by run-wine.sh. Exit code: 0
// pass, 1 failed check.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <libavformat/avformat.h>
#include "../dlopen.c"
#include "../fopen.c"
#include "../unlink.c"
#include "../utils.c"
#include "../../../plugins/ffmpeg/windows/localfile.c"

static int failures;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            printf ("FAIL line %d: %s\n", __LINE__, #cond); \
            failures++; \
        } \
    } while (0)

#define BLOCK 4096
#define BLOCKS 200
#define DATA_SIZE (BLOCK * 2 * BLOCKS)
#define RATE 2822400

// Those of dlfcn-win32, which isn't linked here
#undef dlopen
void *
dlopen (const char *path, int mode) {
    return NULL;
}

void *
dlsym (void *handle, const char *name) {
    return NULL;
}

static void
put (FILE *fp, uint64_t value, int bytes) {
    for (int i = 0; i < bytes; i++) {
        fputc ((int)(value >> (i * 8)) & 0xff, fp);
    }
}

// Silence, with a block number in each block
static void
write_dsf (const char *path) {
    FILE *fp = fopen (path, "wb");
    CHECK (fp != NULL);
    fputs ("DSD ", fp);
    put (fp, 28, 8);
    put (fp, 28 + 52 + 12 + DATA_SIZE, 8);
    put (fp, 0, 8);
    fputs ("fmt ", fp);
    put (fp, 52, 8);
    put (fp, 1, 4); // version
    put (fp, 0, 4); // raw
    put (fp, 2, 4); // stereo
    put (fp, 2, 4);
    put (fp, RATE, 4);
    put (fp, 1, 4);
    put (fp, (uint64_t)BLOCK * 8 * BLOCKS, 8);
    put (fp, BLOCK, 4);
    put (fp, 0, 4);
    fputs ("data", fp);
    put (fp, 12 + DATA_SIZE, 8);
    for (int i = 0; i < BLOCKS * 2; i++) {
        for (int j = 0; j < BLOCK; j++) {
            fputc (j == 0 ? i & 0xff : 0x69, fp);
        }
    }
    CHECK (fclose (fp) == 0);
}

// Opens the file once more, next to the handles which are open, and closes it. Returns 0 or the error code.
static DWORD
open_again (const char *path, DWORD access, DWORD share) {
    wchar_t *wpath = win_wide_path (path);
    HANDLE file = CreateFileW (wpath, access, share, NULL, OPEN_EXISTING, 0, NULL);
    DWORD err = file == INVALID_HANDLE_VALUE ? GetLastError () : 0;
    if (file != INVALID_HANDLE_VALUE) {
        CloseHandle (file);
    }
    free (wpath);
    return err;
}

#define SHARE_ALL (FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE)

// The size and a checksum of all packets
static int64_t
read_packets (AVFormatContext *context, uint32_t *sum) {
    AVPacket *packet = av_packet_alloc ();
    int64_t size = 0;
    *sum = 0;
    while (av_read_frame (context, packet) >= 0) {
        for (int i = 0; i < packet->size; i++) {
            *sum = *sum * 31 + packet->data[i];
        }
        size += packet->size;
        av_packet_unref (packet);
    }
    av_packet_free (&packet);
    return size;
}

static void
test_play (const char *path) {
    uint32_t sum[2] = { 0, 1 };
    write_dsf (path);
    for (int i = 0; i < 2; i++) {
        AVFormatContext *context = avformat_alloc_context ();
        AVIOContext *io = i == 0 ? ffmpeg_local_file_open (path) : NULL;
        CHECK (i == 1 || io != NULL);
        context->pb = io;
        int res = avformat_open_input (&context, path, NULL, NULL);
        CHECK (res == 0);
        if (res == 0) {
            CHECK (avformat_find_stream_info (context, NULL) >= 0);
            CHECK (context->nb_streams == 1 && !strcmp (context->iformat->name, "dsf"));
            DWORD err = open_again (path, DELETE, SHARE_ALL);
            if (i == 0) {
                CHECK (err == 0);
            }
            else {
                printf ("FFmpeg's own file: error %lu\n", (unsigned long)err);
            }
            CHECK (read_packets (context, &sum[i]) == DATA_SIZE);
            // back to the beginning, as when the user seeks
            uint32_t again;
            CHECK (av_seek_frame (context, -1, 0, AVSEEK_FLAG_ANY) >= 0);
            CHECK (read_packets (context, &again) == DATA_SIZE && again == sum[i]);
            avformat_close_input (&context);
        }
        ffmpeg_local_file_close (io);
        // nothing is left open
        CHECK (open_again (path, GENERIC_READ, 0) == 0);
    }
    CHECK (sum[0] == sum[1]);
    CHECK (unlink (path) == 0);
}

int
main (void) {
    wchar_t wtemp[MAX_PATH];
    char base[MAX_PATH * 3];
    char path[1000];
    GetTempPathW (MAX_PATH, wtemp);
    WideCharToMultiByte (CP_UTF8, 0, wtemp, -1, base, sizeof (base), NULL, NULL);

    static const char *const names[] = { "plain", "\xd0\x9e\xd0\xbb\xd1\x8f \xe6\x97\xa5" };
    for (int i = 0; i < 2; i++) {
        snprintf (path, sizeof (path), "%sddb-ffmpeg-%lu-%s.dsf", base, (unsigned long)GetCurrentProcessId (), names[i]);
        CHECK (ffmpeg_local_file_open (path) == NULL);
        test_play (path);
    }
    ffmpeg_local_file_close (NULL);

    // a file which isn't audio: the failure doesn't close the file, or free the reader
    FILE *fp = fopen (path, "wb");
    CHECK (fp && fputs ("text", fp) >= 0 && fclose (fp) == 0);
    AVFormatContext *context = avformat_alloc_context ();
    AVIOContext *io = ffmpeg_local_file_open (path);
    context->pb = io;
    CHECK (avformat_open_input (&context, path, NULL, NULL) < 0 && !context);
    ffmpeg_local_file_close (io);
    CHECK (open_again (path, GENERIC_READ, 0) == 0);
    CHECK (unlink (path) == 0);

    printf (failures ? "%d checks failed\n" : "all checks passed\n", failures);
    return failures ? 1 : 0;
}
