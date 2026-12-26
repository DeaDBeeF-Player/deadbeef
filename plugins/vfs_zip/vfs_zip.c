/*
    ZIP VFS plugin for DeaDBeeF Player
    Copyright (C) 2009-2014 Oleksiy Yakovenko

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

#include <string.h>
#include <zip.h>
#include <stddef.h>
#include <stdlib.h>
#include <assert.h>
#include <deadbeef/deadbeef.h>

#if defined(LIBZIP_VERSION_MAJOR) && (LIBZIP_VERSION_MAJOR > 1 || (LIBZIP_VERSION_MAJOR == 1 && LIBZIP_VERSION_MINOR >= 2))
#    define HAVE_LIBZIP_FSEEK 1
#endif
#if defined(LIBZIP_VERSION_MAJOR) && (LIBZIP_VERSION_MAJOR > 1 || (LIBZIP_VERSION_MAJOR == 1 && LIBZIP_VERSION_MINOR >= 9))
#    define HAVE_LIBZIP_IS_SEEKABLE 1
#endif

#ifdef HAVE_LIBZIP_FSEEK
#    include <zlib.h>
#    if defined(ZLIB_VERNUM) && ZLIB_VERNUM >= 0x1240
#        define HAVE_ZRAN 1
#    endif
#endif

//#define trace(...) { fprintf(stderr, __VA_ARGS__); }
#define trace(fmt,...)

#define ENABLE_CACHE 1

#define min(x,y) ((x)<(y)?(x):(y))

static DB_functions_t *deadbeef;
static DB_vfs_t plugin;

#if ENABLE_CACHE
#define ZIP_BUFFER_SIZE 8192
#endif

#ifdef HAVE_ZRAN
#    define ZRAN_WINSIZE 32768
#    define ZRAN_INBUF_SIZE 16384
#    define ZRAN_MIN_SIZE 8192
#    define ZRAN_DEFAULT_SPAN (4 * 1024 * 1024)
#    define ZRAN_HOT_MARGIN (64 * 1024)
#    define ZRAN_MAX_POINTS 256

typedef struct {
    int64_t out;
    int64_t in;
    int bits;
    unsigned int win_len;
    uint8_t window[ZRAN_WINSIZE];
} ddb_zran_point_t;

typedef struct {
    struct zip_file *raw_zf;
    z_stream strm;
    int strm_init;
    int eof;
    int64_t size;
    int64_t span;
    int64_t uncomp_pos;
    int64_t comp_file_pos;
    uint8_t inbuf[ZRAN_INBUF_SIZE];
    uint8_t win[ZRAN_WINSIZE];
    unsigned int win_pos;
    unsigned int win_len;
    ddb_zran_point_t *points;
    size_t npoints;
    size_t cap_points;
    ddb_zran_point_t hot_point;
    int has_hot_point;
    int64_t hot_target;
} ddb_zran_t;

static void
zran_window_update (ddb_zran_t *zr, const uint8_t *data, size_t len) {
    if (len == 0) {
        return;
    }
    if (len >= ZRAN_WINSIZE) {
        memcpy (zr->win, data + (len - ZRAN_WINSIZE), ZRAN_WINSIZE);
        zr->win_pos = 0;
        zr->win_len = ZRAN_WINSIZE;
        return;
    }
    size_t first = ZRAN_WINSIZE - zr->win_pos;
    if (first > len) {
        first = len;
    }
    memcpy (zr->win + zr->win_pos, data, first);
    if (len > first) {
        memcpy (zr->win, data + first, len - first);
    }
    zr->win_pos = (unsigned int)((zr->win_pos + len) % ZRAN_WINSIZE);
    if (zr->win_len < ZRAN_WINSIZE) {
        zr->win_len += (unsigned int)len;
        if (zr->win_len > ZRAN_WINSIZE) {
            zr->win_len = ZRAN_WINSIZE;
        }
    }
}

static void
zran_capture_point (const ddb_zran_t *zr, ddb_zran_point_t *pt, int64_t comp_in, int bits) {
    pt->out = zr->uncomp_pos;
    pt->in = comp_in;
    pt->bits = bits;
    pt->win_len = zr->win_len;
    if (zr->win_len < ZRAN_WINSIZE) {
        if (zr->win_len > 0) {
            memcpy (pt->window, zr->win, zr->win_len);
        }
    }
    else {
        unsigned int tail = ZRAN_WINSIZE - zr->win_pos;
        memcpy (pt->window, zr->win + zr->win_pos, tail);
        if (zr->win_pos > 0) {
            memcpy (pt->window + tail, zr->win, zr->win_pos);
        }
    }
}

static void
zran_add_point (ddb_zran_t *zr, int64_t comp_in, int bits) {
    if (zr->npoints == zr->cap_points) {
        size_t new_cap = zr->cap_points ? zr->cap_points * 2 : 16;
        if (new_cap > ZRAN_MAX_POINTS) {
            new_cap = ZRAN_MAX_POINTS;
        }
        ddb_zran_point_t *np = realloc (zr->points, new_cap * sizeof (ddb_zran_point_t));
        if (!np) {
            return;
        }
        zr->points = np;
        zr->cap_points = new_cap;
    }

    zran_capture_point (zr, &zr->points[zr->npoints], comp_in, bits);
    zr->npoints++;
}

static ddb_zran_t *
zran_create (struct zip_file *raw_zf, int64_t size) {
    ddb_zran_t *zr = calloc (1, sizeof (ddb_zran_t));
    if (!zr) {
        return NULL;
    }
    zr->raw_zf = raw_zf;
    zr->size = size;
    zr->hot_target = -1;
    zr->span = ZRAN_DEFAULT_SPAN;
    if (size > (int64_t)ZRAN_MAX_POINTS * ZRAN_DEFAULT_SPAN) {
        zr->span = (size + ZRAN_MAX_POINTS - 1) / ZRAN_MAX_POINTS;
    }
    if (inflateInit2 (&zr->strm, -MAX_WBITS) != Z_OK) {
        free (zr);
        return NULL;
    }
    zr->strm_init = 1;
    return zr;
}

static void
zran_free (ddb_zran_t *zr) {
    if (!zr) {
        return;
    }
    if (zr->strm_init) {
        inflateEnd (&zr->strm);
    }
    free (zr->points);
    free (zr);
}

static int
zran_restore (ddb_zran_t *zr, const ddb_zran_point_t *pt) {
    int64_t seek_pos = pt ? (pt->in - (pt->bits ? 1 : 0)) : 0;
    if (zip_fseek (zr->raw_zf, (zip_int64_t)seek_pos, SEEK_SET) != 0) {
        return -1;
    }
    zr->eof = 1;
    if (inflateReset2 (&zr->strm, -MAX_WBITS) != Z_OK) {
        return -1;
    }
    zr->comp_file_pos = seek_pos;
    zr->strm.avail_in = 0;
    zr->strm.next_in = Z_NULL;

    if (pt && pt->bits > 0) {
        uint8_t prime_byte = 0;
        if (zip_fread (zr->raw_zf, &prime_byte, 1) != 1) {
            return -1;
        }
        zr->comp_file_pos += 1;
        if (inflatePrime (&zr->strm, pt->bits, prime_byte >> (8 - pt->bits)) != Z_OK) {
            return -1;
        }
    }

    if (pt && pt->win_len > 0) {
        if (inflateSetDictionary (&zr->strm, pt->window, pt->win_len) != Z_OK) {
            return -1;
        }
        memcpy (zr->win, pt->window, pt->win_len);
        zr->win_pos = pt->win_len % ZRAN_WINSIZE;
        zr->win_len = pt->win_len;
    }
    else {
        zr->win_pos = 0;
        zr->win_len = 0;
    }

    zr->uncomp_pos = pt ? pt->out : 0;
    zr->eof = 0;
    return 0;
}

static zip_int64_t
zran_read (ddb_zran_t *zr, uint8_t *dst, size_t len) {
    if (len == 0 || zr->eof) {
        return 0;
    }

    size_t total_out = 0;
    while (total_out < len) {
        if (zr->strm.avail_in == 0) {
            zip_int64_t rb = zip_fread (zr->raw_zf, zr->inbuf, ZRAN_INBUF_SIZE);
            if (rb < 0) {
                return total_out > 0 ? (zip_int64_t)total_out : -1;
            }
            if (rb == 0) {
                zr->eof = 1;
                break;
            }
            zr->comp_file_pos += rb;
            zr->strm.next_in = zr->inbuf;
            zr->strm.avail_in = (uInt)rb;
        }

        uInt chunk = (uInt)min (len - total_out, (size_t)0x40000000u);
        zr->strm.next_out = dst + total_out;
        zr->strm.avail_out = chunk;

        int ret = inflate (&zr->strm, Z_BLOCK);
        size_t produced = chunk - zr->strm.avail_out;
        if (produced > 0) {
            zran_window_update (zr, dst + total_out, produced);
            total_out += produced;
            zr->uncomp_pos += (int64_t)produced;
        }

        if (ret == Z_STREAM_END) {
            zr->eof = 1;
            break;
        }
        if (ret != Z_OK && ret != Z_BUF_ERROR) {
            return total_out > 0 ? (zip_int64_t)total_out : -1;
        }

        if ((zr->strm.data_type & 128) && !(zr->strm.data_type & 64) && zr->uncomp_pos > 0) {
            int64_t comp_in = zr->comp_file_pos - (int64_t)zr->strm.avail_in;
            int bits = zr->strm.data_type & 7;
            int64_t last_out = zr->npoints > 0 ? zr->points[zr->npoints - 1].out : 0;
            if (zr->uncomp_pos > last_out && zr->uncomp_pos - last_out >= zr->span
                && zr->npoints < ZRAN_MAX_POINTS) {
                zran_add_point (zr, comp_in, bits);
            }
            if (zr->hot_target > 0 && zr->uncomp_pos <= zr->hot_target) {
                zran_capture_point (zr, &zr->hot_point, comp_in, bits);
                zr->has_hot_point = 1;
            }
        }

        if (ret == Z_BUF_ERROR && produced == 0 && zr->strm.avail_in > 0) {
            break;
        }
    }

    return (zip_int64_t)total_out;
}

static int
zran_seek (ddb_zran_t *zr, int64_t target) {
    if (target == zr->uncomp_pos) {
        return 0;
    }

    const ddb_zran_point_t *best = NULL;
    if (zr->npoints > 0 && zr->points[0].out <= target) {
        size_t lo = 0;
        size_t hi = zr->npoints;
        while (lo + 1 < hi) {
            size_t mid = lo + (hi - lo) / 2;
            if (zr->points[mid].out <= target) {
                lo = mid;
            }
            else {
                hi = mid;
            }
        }
        best = &zr->points[lo];
    }

    int64_t best_out = best ? best->out : 0;
    if (zr->has_hot_point && zr->hot_point.out <= target && zr->hot_point.out > best_out) {
        best = &zr->hot_point;
        best_out = best->out;
    }

    if (target < zr->uncomp_pos || best_out > zr->uncomp_pos) {
        if (zran_restore (zr, best) != 0) {
            return -1;
        }
    }

    int64_t rem = target - zr->uncomp_pos;
    if (rem > 2 * ZRAN_HOT_MARGIN) {
        zr->hot_target = target - ZRAN_HOT_MARGIN;
    }

    uint8_t discard[16384];
    int rc = 0;
    while (rem > 0) {
        size_t want = (size_t)min (rem, (int64_t)sizeof (discard));
        zip_int64_t got = zran_read (zr, discard, want);
        if (got <= 0) {
            rc = -1;
            break;
        }
        rem -= got;
    }
    zr->hot_target = -1;
    return rc;
}
#endif

typedef struct {
    DB_FILE file;
    struct zip* z;
    struct zip_file *zf;
    int64_t offset;
    zip_uint64_t index;
    int64_t size;
#ifdef HAVE_LIBZIP_FSEEK
    int seekable;
#endif
#ifdef HAVE_ZRAN
    ddb_zran_t *zran;
#endif

#if ENABLE_CACHE
    uint8_t buffer[ZIP_BUFFER_SIZE];
    zip_int64_t buffer_remaining;
    int buffer_pos;
#endif
} ddb_zip_file_t;

static const char *scheme_names[] = { "zip://", NULL };

const char **
vfs_zip_get_schemes (void) {
    return scheme_names;
}

int
vfs_zip_is_streaming (void) {
    return 0;
}

// fname must have form of zip://full_filepath.zip:full_filepath_in_zip
DB_FILE*
vfs_zip_open (const char *fname) {
    trace ("vfs_zip: open %s\n", fname);
    if (strncasecmp (fname, "zip://", 6)) {
        return NULL;
    }

    fname += 6;

    struct zip *z = NULL;
    struct zip_stat st;

    const char *colon = fname;

    for (;;) {
        colon = strchr (colon, ':');
        if (!colon) {
            break;
        }

        char zipname[colon-fname+1];
        memcpy (zipname, fname, colon-fname);
        zipname[colon-fname] = 0;

        colon = colon+1;

        z = zip_open (zipname, 0, NULL);
        if (!z) {
            continue;
        }
        memset (&st, 0, sizeof (st));

        while (*colon == '/') {
            colon++;
        }
        int res = zip_stat(z, colon, 0, &st);
        if (res != 0) {
            zip_close (z);
            return NULL;
        }

        break;
    }

    if (!z) {
        return NULL;
    }

    struct zip_file *zf = NULL;
#ifdef HAVE_ZRAN
    ddb_zran_t *zran = NULL;
    int is_plain_deflate = ((st.valid & ZIP_STAT_COMP_METHOD) && st.comp_method == ZIP_CM_DEFLATE
        && (!(st.valid & ZIP_STAT_ENCRYPTION_METHOD) || st.encryption_method == ZIP_EM_NONE));
    if (is_plain_deflate && st.size > ZRAN_MIN_SIZE) {
        struct zip_file *raw_zf = zip_fopen_index (z, st.index, ZIP_FL_COMPRESSED);
        if (raw_zf) {
#    ifdef HAVE_LIBZIP_IS_SEEKABLE
            int raw_seekable = (zip_file_is_seekable (raw_zf) == 1);
#    else
            int raw_seekable = (zip_fseek (raw_zf, 0, SEEK_SET) == 0);
#    endif
            if (raw_seekable) {
                zran = zran_create (raw_zf, (int64_t)st.size);
            }
            if (zran) {
                zf = raw_zf;
            }
            else {
                zip_fclose (raw_zf);
            }
        }
    }
#endif

    if (!zf) {
        zf = zip_fopen_index (z, st.index, 0);
        if (!zf) {
            zip_close (z);
            return NULL;
        }
    }

    ddb_zip_file_t *f = malloc (sizeof (ddb_zip_file_t));
    if (!f) {
#ifdef HAVE_ZRAN
        if (zran) {
            zran_free (zran);
        }
#endif
        zip_fclose (zf);
        zip_close (z);
        return NULL;
    }
    memset (f, 0, sizeof (ddb_zip_file_t));
    f->file.vfs = &plugin;
    f->z = z;
    f->zf = zf;
    f->index = st.index;
    f->size = st.size;
#ifdef HAVE_ZRAN
    f->zran = zran;
#endif
#ifdef HAVE_LIBZIP_FSEEK
#    ifdef HAVE_ZRAN
    if (!f->zran) {
#    endif
#    ifdef HAVE_LIBZIP_IS_SEEKABLE
    f->seekable = (zip_file_is_seekable (zf) == 1);
#    else
    f->seekable = ((st.valid & ZIP_STAT_COMP_METHOD) && st.comp_method == ZIP_CM_STORE
        && (!(st.valid & ZIP_STAT_ENCRYPTION_METHOD) || st.encryption_method == ZIP_EM_NONE));
#    endif
#    ifdef HAVE_ZRAN
    }
#    endif
#endif
    trace ("vfs_zip: end open %s\n", fname);
    return (DB_FILE*)f;
}

void
vfs_zip_close (DB_FILE *f) {
    trace ("vfs_zip: close\n");
    ddb_zip_file_t *zf = (ddb_zip_file_t *)f;
#ifdef HAVE_ZRAN
    if (zf->zran) {
        zran_free (zf->zran);
    }
#endif
    if (zf->zf) {
        zip_fclose (zf->zf);
    }
    if (zf->z) {
        zip_close (zf->z);
    }
    free (zf);
}

size_t
vfs_zip_read (void *ptr, size_t size, size_t nmemb, DB_FILE *f) {
    ddb_zip_file_t *zf = (ddb_zip_file_t *)f;
//    printf ("read: %d\n", size*nmemb);

    size_t sz = size * nmemb;
#if ENABLE_CACHE
    while (sz) {
        if (zf->buffer_remaining == 0) {
            zf->buffer_pos = 0;
#ifdef HAVE_ZRAN
            zip_int64_t rb = zf->zran ? zran_read (zf->zran, zf->buffer, ZIP_BUFFER_SIZE)
                                      : zip_fread (zf->zf, zf->buffer, ZIP_BUFFER_SIZE);
#else
            zip_int64_t rb = zip_fread (zf->zf, zf->buffer, ZIP_BUFFER_SIZE);
#endif
            if (rb <= 0) {
                break;
            }
            zf->buffer_remaining = rb;
        }
        size_t from_buf = min (sz, zf->buffer_remaining);
        memcpy (ptr, zf->buffer+zf->buffer_pos, from_buf);
        zf->buffer_remaining -= from_buf;
        zf->buffer_pos += from_buf;
        zf->offset += from_buf;
        sz -= from_buf;
        ptr += from_buf;
    }
#else
    rb = zip_fread (zf->zf, ptr, sz);
    sz -= rb;
    zf->offset += rb;
#endif

    return (size * nmemb - sz) / size;
}

int
vfs_zip_seek (DB_FILE *f, int64_t offset, int whence) {
    ddb_zip_file_t *zf = (ddb_zip_file_t *)f;
//    printf ("seek: %lld (%d)\n", offset, whence);

    if (whence == SEEK_CUR) {
        offset = zf->offset + offset;
    }
    else if (whence == SEEK_END) {
        offset = zf->size + offset;
    }

    if (offset < 0 || offset > zf->size) {
        return -1;
    }

    if (offset == zf->offset) {
        return 0;
    }

#if ENABLE_CACHE
    int64_t offs = offset - zf->offset;
    if ((offs < 0 && -offs <= zf->buffer_pos) || (offs >= 0 && offs < zf->buffer_remaining)) {
        if (offs != 0) {
            //printf ("cache success\n");

            //printf ("[before] absoffs: %lld, offs: %lld, rem: %d, pos: %d\n", offset, offs, zf->buffer_remaining, zf->buffer_pos);

            // test cases:
            // fail: offs = -3, pos = 0, rem = 100
            // fail: offs = 10, pos = 95, rem = 5
            // succ: offs = -3, pos = 3, rem = 97 ----> pos = 0, rem=100
            // succ: offs = 10, pos = 0, rem = 100 ---> pos = 10, rem = 90

            zf->buffer_pos += offs;
            zf->buffer_remaining -= offs;
            //printf ("[after] offs: %lld, rem: %d, pos: %d\n", offs, zf->buffer_remaining, zf->buffer_pos);
            zf->offset = offset;
            assert (zf->buffer_pos < ZIP_BUFFER_SIZE);
            return 0;
        }
        else {
//            printf ("cache double success\n");
            return 0;
        }
    }
//    else {
//        printf ("cache miss: abs_offs: %lld, offs: %lld, rem: %d, pos: %d\n", offset, offs, zf->buffer_remaining, zf->buffer_pos);
//    }

    zf->offset += zf->buffer_remaining;
#endif
#ifdef HAVE_ZRAN
    if (zf->zran) {
        int rc = zran_seek (zf->zran, offset);
        if (rc != 0) {
            // libzip errors are sticky: retry once with a new zip_file, keeping the checkpoints
            struct zip_file *raw_zf = zip_fopen_index (zf->z, zf->index, ZIP_FL_COMPRESSED);
            if (raw_zf) {
                zip_fclose (zf->zf);
                zf->zf = zf->zran->raw_zf = raw_zf;
                if (zran_restore (zf->zran, NULL) == 0) {
                    rc = zran_seek (zf->zran, offset);
                }
            }
        }
#    if ENABLE_CACHE
        zf->buffer_pos = 0;
        zf->buffer_remaining = 0;
#    endif
        zf->offset = zf->zran->uncomp_pos;
        return rc;
    }
#endif
#ifdef HAVE_LIBZIP_FSEEK
    if (zf->seekable) {
        if (zip_fseek (zf->zf, (zip_int64_t)offset, SEEK_SET) == 0) {
#    if ENABLE_CACHE
            zf->buffer_pos = 0;
            zf->buffer_remaining = 0;
#    endif
            zf->offset = offset;
            return 0;
        }
        zf->seekable = 0;
    }
#endif
    if (offset < zf->offset) {
        // reopen
        zip_fclose (zf->zf);
        zf->zf = zip_fopen_index (zf->z, zf->index, 0);
        if (!zf->zf) {
            return -1;
        }
        zf->offset = 0;
    }
#if ENABLE_CACHE
    zf->buffer_pos = 0;
    zf->buffer_remaining = 0;
#endif
    char buf[4096];
    int64_t n = offset - zf->offset;
    while (n > 0) {
        int64_t sz = min (n, sizeof (buf));
        ssize_t rb = zip_fread (zf->zf, buf, sz);
        n -= rb;
        assert (n >= 0);
        zf->offset += rb;
        if (rb != sz) {
            break;
        }
    }
    if (n > 0) {
        return -1;
    }
    return 0;
}

int64_t
vfs_zip_tell (DB_FILE *f) {
    ddb_zip_file_t *zf = (ddb_zip_file_t *)f;
    return zf->offset;
}

void
vfs_zip_rewind (DB_FILE *f) {
    ddb_zip_file_t *zf = (ddb_zip_file_t *)f;
#ifdef HAVE_ZRAN
    if (zf->zran) {
        if (zran_seek (zf->zran, 0) == 0) {
            zf->offset = 0;
#    if ENABLE_CACHE
            zf->buffer_pos = 0;
            zf->buffer_remaining = 0;
#    endif
            return;
        }
        zran_free (zf->zran);
        zf->zran = NULL;
    }
#endif
#ifdef HAVE_LIBZIP_FSEEK
    if (zf->seekable) {
        if (zip_fseek (zf->zf, 0, SEEK_SET) == 0) {
            zf->offset = 0;
#    if ENABLE_CACHE
            zf->buffer_pos = 0;
            zf->buffer_remaining = 0;
#    endif
            return;
        }
        zf->seekable = 0;
    }
#endif
    zip_fclose (zf->zf);
    zf->zf = zip_fopen_index (zf->z, zf->index, 0);
    assert (zf->zf); // FIXME: better error handling?
    zf->offset = 0;
#if ENABLE_CACHE
    zf->buffer_pos = 0;
    zf->buffer_remaining = 0;
#endif
}

int64_t
vfs_zip_getlength (DB_FILE *f) {
    ddb_zip_file_t *zf = (ddb_zip_file_t *)f;
    return zf->size;
}

int
vfs_zip_scandir (const char *dir, struct dirent ***namelist, int (*selector) (const struct dirent *), int (*cmp) (const struct dirent **, const struct dirent **)) {
    trace ("vfs_zip_scandir: %s\n", dir);
    int error;
    struct zip *z = zip_open (dir, 0, &error);
    if (!z) {
        trace ("zip_open failed (code: %d)\n", error);
        return -1;
    }

    int num_files = 0;
    const int n = zip_get_num_files(z);
    *namelist = malloc(sizeof(void *) * n);
    for (int i = 0; i < n; i++) {
        const char *nm = zip_get_name(z, i, 0);
        // the name is a path inside of the archive, it can be longer than d_name
        const size_t nm_size = strlen(nm) + 1;
        size_t entry_size = offsetof(struct dirent, d_name) + nm_size;
        if (entry_size < sizeof(struct dirent)) {
            entry_size = sizeof(struct dirent);
        }
        struct dirent *entry = calloc(1, entry_size);
        if (!entry) {
            break;
        }
        memcpy(entry->d_name, nm, nm_size);
        if (selector && !selector(entry)) {
            free(entry);
            continue;
        }
        (*namelist)[num_files++] = entry;
        trace("vfs_zip: %s\n", nm);
    }

    zip_close (z);
    trace ("vfs_zip: scandir done\n");
    return num_files;
}

int
vfs_zip_is_container (const char *fname) {
    const char *ext = strrchr (fname, '.');
    if (ext && !strcasecmp (ext, ".zip")) {
        return 1;
    }
    return 0;
}
const char *
vfs_zip_get_scheme_for_name (const char *fname) {
    return scheme_names[0];
}

static DB_vfs_t plugin = {
    DDB_PLUGIN_SET_API_VERSION
    .plugin.version_major = 1,
    .plugin.version_minor = 0,
    .plugin.type = DB_PLUGIN_VFS,
    .plugin.id = "vfs_zip",
    .plugin.name = "ZIP vfs",
    .plugin.descr = "play files directly from zip files",
    .plugin.copyright = 
        "ZIP VFS plugin for DeaDBeeF Player\n"
        "Copyright (C) 2009-2014 Oleksiy Yakovenko\n"
        "\n"
        "This software is provided 'as-is', without any express or implied\n"
        "warranty.  In no event will the authors be held liable for any damages\n"
        "arising from the use of this software.\n"
        "\n"
        "Permission is granted to anyone to use this software for any purpose,\n"
        "including commercial applications, and to alter it and redistribute it\n"
        "freely, subject to the following restrictions:\n"
        "\n"
        "1. The origin of this software must not be misrepresented; you must not\n"
        " claim that you wrote the original software. If you use this software\n"
        " in a product, an acknowledgment in the product documentation would be\n"
        " appreciated but is not required.\n"
        "\n"
        "2. Altered source versions must be plainly marked as such, and must not be\n"
        " misrepresented as being the original software.\n"
        "\n"
        "3. This notice may not be removed or altered from any source distribution.\n"
    ,
    .plugin.website = "http://deadbeef.sf.net",
    .open = vfs_zip_open,
    .close = vfs_zip_close,
    .read = vfs_zip_read,
    .seek = vfs_zip_seek,
    .tell = vfs_zip_tell,
    .rewind = vfs_zip_rewind,
    .getlength = vfs_zip_getlength,
    .get_schemes = vfs_zip_get_schemes,
    .is_streaming = vfs_zip_is_streaming,
    .is_container = vfs_zip_is_container,
    .scandir = vfs_zip_scandir,
    .get_scheme_for_name = vfs_zip_get_scheme_for_name,
};

DB_plugin_t *
vfs_zip_load (DB_functions_t *api) {
    deadbeef = api;
    return DB_PLUGIN (&plugin);
}
