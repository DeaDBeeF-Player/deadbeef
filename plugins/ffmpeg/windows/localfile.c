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

#include <errno.h>
#include <io.h>
#include <stdint.h>
#include <stdio.h>
#include <libavutil/error.h>
#include <libavutil/mem.h>
#include "../localfile.h"

#define BUFFER_SIZE 32768

static int
_read_packet (void *opaque, uint8_t *buf, int size) {
    FILE *fp = opaque;
    size_t n = fread (buf, 1, size, fp);
    if (n == 0) {
        return ferror (fp) ? AVERROR (EIO) : AVERROR_EOF;
    }
    return (int)n;
}

static int64_t
_seek_packet (void *opaque, int64_t offset, int whence) {
    FILE *fp = opaque;
    if (whence & AVSEEK_SIZE) {
        int64_t size = _filelengthi64 (_fileno (fp));
        return size < 0 ? AVERROR (EIO) : size;
    }
    if (_fseeki64 (fp, offset, whence & ~AVSEEK_FORCE) != 0) {
        return AVERROR (EIO);
    }
    return _ftelli64 (fp);
}

AVIOContext *
ffmpeg_local_file_open (const char *path) {
    FILE *fp = fopen (path, "rb");
    if (!fp) {
        return NULL;
    }
    unsigned char *buffer = av_malloc (BUFFER_SIZE);
    AVIOContext *io = NULL;
    if (buffer) {
        io = avio_alloc_context (buffer, BUFFER_SIZE, 0, fp, _read_packet, NULL, _seek_packet);
    }
    if (!io) {
        av_free (buffer);
        fclose (fp);
    }
    return io;
}

void
ffmpeg_local_file_close (AVIOContext *io) {
    if (io) {
        fclose (io->opaque);
        av_freep (&io->buffer); // can be another one than at the beginning
        avio_context_free (&io);
    }
}
