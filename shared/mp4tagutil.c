/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2017 Oleksiy Yakovenko and other contributors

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
#include <unistd.h>
#include <fcntl.h>
#include <limits.h>
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include "mp4tagutil.h"
#include "platformfile.h"
#include "tagpriority.h"
#include <mp4p/mp4p.h>
#include <deadbeef/strdupa.h>
#include <deadbeef/common.h>

#ifndef __linux__
#define off64_t off_t
#define lseek64 lseek
#define O_LARGEFILE 0
#endif

extern DB_functions_t *deadbeef;

#define COPYRIGHT_SYM "\xa9"

static const char *_mp4_atom_map[] = {
    COPYRIGHT_SYM "alb", "album",
    COPYRIGHT_SYM "ART", "artist",
    "aART", "band",
    COPYRIGHT_SYM "cmt", "comment",
    COPYRIGHT_SYM "day", "year",
    COPYRIGHT_SYM "nam", "title",
    COPYRIGHT_SYM "gen", "genre",
    "gnre", "genre",
    "trkn", "track",
    "disk", "disc",
    COPYRIGHT_SYM "wrt", "composer",
    COPYRIGHT_SYM "too", "encoder",
    "tmpo", "bpm",
    "cprt", "copyright",
    COPYRIGHT_SYM "grp", "grouping",
    "cpil", "compilation",
    "pcst", "podcast",
    "catg", "category",
    "keyw", "keyword",
    "desc", "description",
    COPYRIGHT_SYM "lyr", "lyrics",
    "purd", "purchase date",
    "MusicBrainz Track Id", "musicbrainz_trackid",
    "DISCID", "DISCID",
    "iTunSMPB", "iTunSMPB",
    // NOTE: these replaygain fields are read/written in a special way,
    // but they need to be here to be "known" fields, so that they're cleaned up on write.
    "replaygain_track_gain", "replaygain_track_gain",
    "replaygain_track_peak", "replaygain_track_peak",
    "replaygain_album_gain", "replaygain_album_gain",
    "replaygain_album_peak", "replaygain_album_peak",

    NULL, NULL
};

// Atoms which iTunes stores as big-endian integers, and their size in bytes
static const struct {
    const char *type;
    uint32_t size;
} _mp4_int_atoms[] = {
    { "tmpo", 2 },
    { "cpil", 1 },
    { "pcst", 1 },
    { NULL, 0 }
};

static uint32_t
_mp4_int_atom_size (const char *type) {
    for (int i = 0; _mp4_int_atoms[i].type; i++) {
        if (!strcmp (_mp4_int_atoms[i].type, type)) {
            return _mp4_int_atoms[i].size;
        }
    }
    return 0;
}

/* For writing:
 * Load/get the existing udta atom
 * If present:
 *   Find ilst
 *   Remove all known non-custom fields, keep the rest
 *   Remove all custom fields
 * If not present:
 *   Create new udta/meta/ilst
 * Re-append all new non-custom fields
 * Re-append all new custom fields
 * Generate data block
 * If the new udta block can fit over the old one, with at least 8 bytes extra for the "free" atom:
 *   Overwrite the old block
 *   Pad with "free" atom if necessary
 * If can't fit: the entire moov atom has to be relocated!
 *   Rename the existing moov into "free"
 *   Append the modified moov block to the end of file, after the last atom
 *   IMPORTANT: the entirety of moov atom with all sub atoms needs to be loaded and saved
 * Further work:
 *   Find if there are "free" blocks between ftyp and mdat, and try to fit the moov there; If that works, truncate the file.
 */

static void
_remove_known_fields (mp4p_atom_t *ilst) {
    mp4p_atom_t *meta_atom = ilst->subatoms;
    while (meta_atom) {
        mp4p_atom_t *next = meta_atom->next;
        // When the atom is not writable, it wasn't parsed, and has the raw data: only its name can be used
        mp4p_ilst_meta_t *meta = meta_atom->write ? meta_atom->data : NULL;

        char type[5];
        memcpy (type, meta_atom->type, 4);
        type[4] = 0;

        for (int i = 0; _mp4_atom_map[i]; i += 2) {
            // NOTE: atom names are case sensitive,
            // but custom fields are not
            if (((!meta || !meta->custom) && !strcmp (type, _mp4_atom_map[i])) // all non-custom mapped fields
                || (meta && meta->custom && meta->data_version_flags == 1)) { // all custom text fields
                mp4p_atom_remove_subatom (ilst, meta_atom);
                break;
            }
        }
        meta_atom = next;
    }
}

// Makes the fields which stay in the file be written as they are there: mp4p loads only the first "data" atom of a field,
// and would write only that one, for example the first one of several pictures.
// The atoms must be clones, which don't own their data.
static int
_keep_original_fields (mp4p_atom_t *ilst, mp4p_file_callbacks_t *file) {
    for (mp4p_atom_t *atom = ilst->subatoms; atom; atom = atom->next) {
        if (!atom->write) {
            continue; // it has the original data already
        }
        uint32_t size = atom->size - 8;
        uint8_t *buffer = malloc (size);
        if (!buffer) {
            return -1;
        }
        if (file->seek (file, atom->pos + 8, SEEK_SET) < 0 || file->read (file, buffer, size) != (ssize_t)size) {
            free (buffer);
            return -1;
        }
        atom->data = buffer;
        atom->free = free;
        atom->write = NULL;
    }
    return 0;
}

static mp4p_atom_t *
mp4tagutil_find_udta (mp4p_atom_t *moov, mp4p_atom_t **pmeta, mp4p_atom_t **pilst) {
    mp4p_atom_t *hdlr = NULL;
    mp4p_atom_t *meta = NULL;
    mp4p_atom_t *ilst = NULL;
    // find an existing udta with \0\0\0\0 mdir appl handler
    mp4p_atom_t *udta = mp4p_atom_find (moov, "moov/udta");
    while (udta) {
        if (mp4p_atom_type_compare (udta, "udta")) {
            udta = udta->next;
            continue;
        }
        // there can be multiple meta atoms
        mp4p_atom_t *subatom = udta->subatoms;
        while (subatom) {
            // check each meta subatom
            if (mp4p_atom_type_compare (subatom, "meta")) {
                meta = hdlr = ilst = NULL;
                subatom = subatom->next;
                continue;
            }
            meta = subatom;
            hdlr = mp4p_atom_find(subatom, "meta/hdlr");
            if (hdlr) {
                mp4p_hdlr_t *hdlr_data = hdlr->data;
                if (!mp4p_fourcc_compare (hdlr_data->component_subtype, "mdir")) {
                    ilst = mp4p_atom_find(subatom, "meta/ilst");
                    *pmeta = meta;
                    *pilst = ilst;
                    return udta;
                }
            }
            meta = hdlr = ilst = NULL;
            subatom = subatom->next;
        }
        udta = udta->next;
    }
    *pmeta = NULL;
    *pilst = NULL;
    return NULL;
}

// Whether the atoms at the top follow each other without gaps up to the end of the file. Otherwise some of them were not
// understood, for example because of a 64-bit size, and what is behind them would be cut off or overwritten.
// Zeros at the end of the file are allowed, since nothing is lost with them.
static int
_atoms_fill_file (mp4p_atom_t *mp4file, mp4p_file_callbacks_t *file) {
    uint64_t end = 0;
    for (mp4p_atom_t *atom = mp4file; atom; atom = atom->next) {
        if (atom->pos != end || atom->size < 8) {
            return 0;
        }
        end += atom->size;
    }

    off_t file_size = file->seek (file, 0, SEEK_END);
    if (file_size < 0 || end > (uint64_t)file_size || file->seek (file, (off_t)end, SEEK_SET) < 0) {
        return 0;
    }
    uint8_t buffer[4096];
    while (end < (uint64_t)file_size) {
        ssize_t size = file->read (file, buffer, sizeof (buffer));
        if (size <= 0) {
            return 0;
        }
        for (ssize_t i = 0; i < size; i++) {
            if (buffer[i]) {
                return 0;
            }
        }
        end += size;
    }
    return 1;
}

static int
_mp4tagutil_file_editable (mp4p_atom_t *mp4file, mp4p_file_callbacks_t *file) {
    mp4p_atom_t *moov = mp4p_atom_find(mp4file, "moov");
    mp4p_atom_t *mdat = mp4p_atom_find(mp4file, "mdat");
    if (!moov || !mdat || mp4p_atom_type_compare(mp4file, "ftyp")) {
        return 0;
    }

    return _atoms_fill_file (mp4file, file);
}

// NOTE: This is unused, since we're not moving mdat. Useful for reference.
//static void
//_mp4tagutil_update_stco (mp4p_atom_t *stco_atom, off_t delta) {
//    mp4p_stco_t *stco = stco_atom->data;
//    for (uint32_t i = 0; i < stco->number_of_entries; i++) {
//        stco->entries[i].offset += delta;
//    }
//}
//
//static void
//_mp4gagutil_update_all_stco (mp4p_atom_t *moov, off_t delta) {
//    mp4p_atom_t *trak = mp4p_atom_find (moov, "trak");
//    for (; trak; trak = trak->next) {
//        if (mp4p_atom_type_compare(trak, "trak")) {
//            continue;
//        }
//        mp4p_atom_t *stbl = mp4p_atom_find (trak, "trak/mdia/minf/stbl");
//        if (stbl) {
//            mp4p_atom_t *stco = mp4p_atom_find(stbl, "stbl/stco");
//            if (stco) {
//                _mp4tagutil_update_stco(stco, delta);
//            }
//
//            mp4p_atom_t *co64 = mp4p_atom_find(stbl, "stbl/co64");
//            if (co64) {
//                _mp4tagutil_update_stco(co64, delta);
//            }
//        }
//    }
//}

// Names of the existing custom text fields, to preserve their case when rewriting
typedef struct {
    char **names;
    int count;
} _mp4_field_names_t;

static void
_mp4_field_names_collect (mp4p_atom_t *ilst, _mp4_field_names_t *list) {
    for (mp4p_atom_t *meta_atom = ilst->subatoms; meta_atom; meta_atom = meta_atom->next) {
        // (an atom which is not writable wasn't parsed)
        mp4p_ilst_meta_t *meta = meta_atom->write ? meta_atom->data : NULL;
        if (!meta || !meta->custom || meta->data_version_flags != 1 || !meta->name) {
            continue;
        }
        char **names = realloc (list->names, sizeof (char *) * (list->count + 1));
        if (!names) {
            return;
        }
        list->names = names;
        char *copy = strdup (meta->name);
        if (!copy) {
            return;
        }
        list->names[list->count++] = copy;
    }
}

static void
_mp4_field_names_free (_mp4_field_names_t *list) {
    for (int i = 0; i < list->count; i++) {
        free (list->names[i]);
    }
    free (list->names);
    memset (list, 0, sizeof (_mp4_field_names_t));
}

// The explicitly set original key wins, then the case of the existing field with the same name (full length match)
static const char *
_mp4_custom_field_name (const _mp4_field_names_t *existing, const DB_metaInfo_t *m) {
    if (m->original_key) {
        return m->original_key;
    }
    for (int i = 0; i < existing->count; i++) {
        if (!strcasecmp (existing->names[i], m->key)) {
            return existing->names[i];
        }
    }
    return m->key;
}

static void
_mp4tagutil_add_metadata_fields(mp4p_atom_t *ilst, DB_playItem_t *it, const _mp4_field_names_t *existing) {
    deadbeef->pl_lock ();
    DB_metaInfo_t *m = deadbeef->pl_get_metadata_head (it);
    while (m) {
        if (strchr (":!_", m->key[0])) {
            break;
        }

        if (!strcasecmp (m->key, "track")
            || !strcasecmp (m->key, "numtracks")
            || !strcasecmp (m->key, "disc")
            || !strcasecmp (m->key, "numdiscs")
            || !strcasecmp (m->key, "genre")) {
            m = m->next;
            continue;
        }

        int i;
        for (i = 0; _mp4_atom_map[i]; i += 2) {
            if (!strcasecmp (_mp4_atom_map[i+1], m->key)) {
                break;
            }
        }

        const char *value = m->value;
        const char *end = m->value + m->valuesize;
        while (value < end) {
            uint32_t int_size = _mp4_atom_map[i] ? _mp4_int_atom_size (_mp4_atom_map[i]) : 0;
            char *numend = NULL;
            double num = int_size ? strtod (value, &numend) : 0;
            if (int_size && numend != value && num >= 0 && num <= (int_size == 1 ? INT8_MAX : INT16_MAX)) {
                // iTunes only recognizes these atoms when stored as integers
                mp4p_atom_append(ilst, mp4p_ilst_create_int(_mp4_atom_map[i], (int32_t)(num + 0.5), int_size));
            }
            else if (!_mp4_atom_map[i] || strlen (_mp4_atom_map[i]) != 4) {
                mp4p_atom_append(ilst, mp4p_ilst_create_custom(_mp4_atom_map[i] ? _mp4_atom_map[i] : _mp4_custom_field_name (existing, m), value));
            }
            else {
                mp4p_atom_append(ilst, mp4p_ilst_create_text(_mp4_atom_map[i], value));
            }
            size_t l = strlen (value) + 1;
            value += l;
        }
        m = m->next;
    }

    DB_metaInfo_t *genre = deadbeef->pl_meta_for_key (it, "genre");
    if (genre) {
        const char *end = genre->value + genre->valuesize;
        int is_single = genre->value + strlen (genre->value) + 1 >= end;
        for (const char *value = genre->value; value < end; value += strlen (value) + 1) {
            // Several genres are all written as text: programs read either the number or the texts
            mp4p_atom_append(ilst, is_single ? mp4p_ilst_create_genre (value) : mp4p_ilst_create_text (COPYRIGHT_SYM "gen", value));
        }
    }
    const char *track = deadbeef->pl_find_meta (it, "track");
    const char *numtracks = deadbeef->pl_find_meta (it, "numtracks");
    const char *disc = deadbeef->pl_find_meta (it, "disc");
    const char *numdiscs = deadbeef->pl_find_meta (it, "numdiscs");

    uint16_t itrack = 0, inumtracks = 0, idisc = 0, inumdiscs = 0;
    if (track) {
        itrack = atoi (track);
    }
    if (numtracks) {
        inumtracks = atoi (numtracks);
    }
    if (disc) {
        idisc = atoi (disc);
    }
    if (numdiscs) {
        inumdiscs = atoi (numdiscs);
    }
    if (itrack || inumtracks) {
        mp4p_atom_append (ilst, mp4p_ilst_create_track_disc ("trkn", itrack, inumtracks));
    }
    if (idisc || inumdiscs) {
        mp4p_atom_append (ilst, mp4p_ilst_create_track_disc ("disk", idisc, inumdiscs));
    }

    static const char *tag_rg_names[] = {
        "REPLAYGAIN_ALBUM_GAIN",
        "REPLAYGAIN_ALBUM_PEAK",
        "REPLAYGAIN_TRACK_GAIN",
        "REPLAYGAIN_TRACK_PEAK",
        NULL
    };

    // replaygain key names in deadbeef internal metadata
    static const char *ddb_internal_rg_keys[] = {
        ":REPLAYGAIN_ALBUMGAIN",
        ":REPLAYGAIN_ALBUMPEAK",
        ":REPLAYGAIN_TRACKGAIN",
        ":REPLAYGAIN_TRACKPEAK",
        NULL
    };

    // add replaygain values
    for (int n = 0; ddb_internal_rg_keys[n]; n++) {
        if (deadbeef->pl_find_meta (it, ddb_internal_rg_keys[n])) {
            float value = deadbeef->pl_get_item_replaygain (it, n);
            char s[100];
            // https://wiki.hydrogenaud.io/index.php?title=ReplayGain_2.0_specification#Metadata_format
            switch (n) {
            case DDB_REPLAYGAIN_ALBUMGAIN:
            case DDB_REPLAYGAIN_TRACKGAIN:
                snprintf (s, sizeof (s), "%.2f dB", value);
                break;
            case DDB_REPLAYGAIN_ALBUMPEAK:
            case DDB_REPLAYGAIN_TRACKPEAK:
                snprintf (s, sizeof (s), "%.6f", value);
                break;
            }
            mp4p_atom_append(ilst, mp4p_ilst_create_custom(tag_rg_names[n], s));
        }
    }

    deadbeef->pl_unlock ();
}

// Calculates the size of the changed moov, and finds the place for it: that of the old one, together with the padding
// directly before and after it, or the end of the file when it doesn't fit there. No other atom is moved.
// The first atom of the file must be another one.
static void
_place_moov (mp4p_atom_t *mp4file, mp4p_atom_t *moov) {
    mp4p_atom_t *begin = NULL;
    for (mp4p_atom_t *curr = mp4file; curr != moov; curr = curr->next) {
        if (mp4p_atom_type_compare (curr, "free")) {
            begin = NULL;
        }
        else if (!begin) {
            begin = curr;
        }
    }
    uint64_t pos = begin ? begin->pos : moov->pos;

    mp4p_atom_t *end = moov->next; // the first atom which must stay where it is
    while (end && !mp4p_atom_type_compare (end, "free")) {
        end = end->next;
    }

    // Take moov out of the list, and all padding before the end of the place, since mp4p writes only the first "free" atom
    mp4p_atom_t *before = mp4file;
    while (before->next != end) {
        mp4p_atom_t *next = before->next;
        if (next == moov) {
            before->next = moov->next;
        }
        else if (!mp4p_atom_type_compare (next, "free")) {
            before->next = next->next;
            mp4p_atom_free (next);
        }
        else {
            before = next;
        }
    }

    mp4p_atom_update_size (moov);

    // What is left of the place must be filled with padding, which has at least 8 bytes
    int fits = !end || pos + moov->size == end->pos || pos + moov->size + 8 <= end->pos;
    if (fits) {
        moov->pos = pos;
        moov->next = end;
        before->next = moov;
        before = moov;
        pos += moov->size;
    }
    if (end && pos < end->pos) {
        mp4p_atom_t *padding = mp4p_atom_new ("free");
        padding->pos = pos;
        padding->size = (uint32_t)(end->pos - pos);
        padding->next = end;
        before->next = padding;
    }
    if (!fits) {
        mp4p_atom_t *tail = end;
        while (tail->next) {
            tail = tail->next;
        }
        moov->pos = tail->pos + tail->size;
        moov->next = NULL;
        tail->next = moov;
    }
}

// FIXME: much of this code should be moved to mp4parser lib when finalized
mp4p_atom_t *
mp4tagutil_modify_meta (mp4p_atom_t *mp4file, mp4p_file_callbacks_t *file, DB_playItem_t *it) {
    if (!_mp4tagutil_file_editable (mp4file, file)) {
        return NULL;
    }

    mp4p_atom_t *mp4file_orig = mp4file;

    mp4file = mp4p_atom_clone_list (mp4file_orig);

    mp4p_atom_t *meta = NULL;
    mp4p_atom_t *ilst = NULL;
    _mp4_field_names_t existing_names;
    memset (&existing_names, 0, sizeof (existing_names));

    mp4p_atom_t *moov = mp4p_atom_find(mp4file, "moov");

    mp4p_atom_t *udta = mp4tagutil_find_udta (moov, &meta, &ilst);

    // FIXME: atoms after "udta" are not unsupported
    if (udta && udta->next) {
        mp4p_atom_free_list (mp4file);
        return NULL;
    }

    if (!udta) {
        // delete any udta without meta
        for (;;) {
            mp4p_atom_t *invalid_udta = mp4p_atom_find(moov, "moov/udta");
            if (!invalid_udta) {
                break;
            }
            mp4p_atom_remove_subatom(moov, invalid_udta);
        }

        // create new udta
        udta = mp4p_atom_append (moov, mp4p_atom_new ("udta"));
    }

    if (!meta) {
        // append meta/hdlr/ilst if needed
        meta = mp4p_atom_append (udta, mp4p_meta_create_atom());
        mp4p_atom_t *hdlr = mp4p_atom_append (meta, mp4p_atom_new ("hdlr"));
        mp4p_hdlr_init (hdlr, "\0\0\0\0", "mdir", "appl");
        ilst = mp4p_atom_append (meta, mp4p_atom_new ("ilst"));
    }
    else {
        // cleanup the pre-existing keyvalue list
        _mp4_field_names_collect (ilst, &existing_names);
        _remove_known_fields (ilst);
        if (_keep_original_fields (ilst, file) != 0) {
            _mp4_field_names_free (&existing_names);
            mp4p_atom_free_list (mp4file);
            return NULL;
        }
    }

    _mp4tagutil_add_metadata_fields(ilst, it, &existing_names);
    _mp4_field_names_free (&existing_names);

    _place_moov (mp4file, moov);

//    printf ("------------orig\n");
//    mp4p_dbg_dump_atom(mp4file_orig);
//    printf ("------------new\n");
//    mp4p_dbg_dump_atom(mp4file);
//    printf ("------------\n");

    return mp4file;
}

// The same as mp4p_file_open_readwrite, which on Windows opens the file in text mode, which damages it, and doesn't take
// UTF-8 paths
static ssize_t
_fd_read (mp4p_file_callbacks_t *stream, void *ptr, size_t size) {
    return read (stream->handle, ptr, size);
}

static ssize_t
_fd_write (mp4p_file_callbacks_t *stream, void *ptr, size_t size) {
    return write (stream->handle, ptr, size);
}

static off_t
_fd_seek (mp4p_file_callbacks_t *stream, off_t offset, int whence) {
    return lseek (stream->handle, offset, whence);
}

static off_t
_fd_tell (mp4p_file_callbacks_t *stream) {
    return lseek (stream->handle, 0, SEEK_CUR);
}

static int
_fd_truncate (mp4p_file_callbacks_t *stream, off_t length) {
    return ftruncate (stream->handle, length);
}

static mp4p_file_callbacks_t *
_open_readwrite (const char *fname) {
    int fd = platform_open (fname, O_RDWR | O_LARGEFILE, 0);
    if (fd == -1) {
        return NULL;
    }
    mp4p_file_callbacks_t *file = calloc (1, sizeof (mp4p_file_callbacks_t));
    if (!file) {
        close (fd);
        return NULL;
    }
    file->handle = fd;
    file->read = _fd_read;
    file->write = _fd_write;
    file->seek = _fd_seek;
    file->tell = _fd_tell;
    file->truncate = _fd_truncate;
    return file; // to be closed by mp4p_file_close
}

// Whether the track was made by mp4_insert_with_chapters
static int
_is_chapter (DB_playItem_t *it) {
    return (deadbeef->pl_get_item_flags (it) & (DDB_IS_SUBTRACK | DDB_TAG_CUESHEET)) == DDB_IS_SUBTRACK;
}

// Replaces the fields which a chapter has for itself, and which are other ones in the tags of the file
static void
_replace_fields_of_chapter (DB_playItem_t *it, DB_playItem_t *from) {
    static const char *keys[] = { "title", "track", NULL };
    deadbeef->pl_lock ();
    for (int i = 0; keys[i]; i++) {
        deadbeef->pl_delete_meta (it, keys[i]);
        DB_metaInfo_t *meta = deadbeef->pl_meta_for_key (from, keys[i]);
        if (meta) {
            deadbeef->pl_append_meta_full (it, keys[i], meta->value, meta->valuesize);
        }
    }
    deadbeef->pl_unlock ();
}

// The track to write into the file: a chapter gets the title and the number which the file has.
// Returns a new reference.
static DB_playItem_t *
_track_for_file (DB_playItem_t *it, mp4p_atom_t *mp4file, mp4p_file_callbacks_t *file) {
    if (!_is_chapter (it)) {
        deadbeef->pl_item_ref (it);
        return it;
    }
    DB_playItem_t *file_track = deadbeef->pl_item_alloc ();
    mp4_load_tags (mp4file, file, file_track);
    DB_playItem_t *res = deadbeef->pl_item_alloc ();
    deadbeef->pl_item_copy (res, it);
    _replace_fields_of_chapter (res, file_track);
    deadbeef->pl_item_unref (file_track);
    return res;
}

// The size of the file changes with its tags
static void
_update_file_size (DB_playItem_t *it, const char *fname) {
    DB_FILE *fp = deadbeef->fopen (fname);
    if (!fp) {
        return;
    }
    int64_t size = deadbeef->fgetlength (fp);
    deadbeef->fclose (fp);
    if (size >= 0) {
        char s[100];
        snprintf (s, sizeof (s), "%lld", (long long)size);
        deadbeef->pl_replace_meta (it, ":FILE_SIZE", s);
    }
}

int
mp4_write_metadata (DB_playItem_t *it) {
    char fname[PATH_MAX];
    deadbeef->pl_get_meta (it, ":URI", fname, sizeof (fname));

    mp4p_file_callbacks_t *file = _open_readwrite (fname);

    if (!file) {
        return -1;
    }

    mp4p_atom_t *mp4file = mp4p_open(file);

#if 0 // FIXME: skipping junk is unsupported yet with file callbacks (junklib can't read using this interface -- a VFS wrapper needed?
    int junk = deadbeef->junk_get_leading_size (fp);
    if (junk >= 0) {
        deadbeef->fseek (fp, junk, SEEK_SET);
    }
    else {
        junk = 0;
    }
#endif

    if (!mp4file) {
        mp4p_file_close(file);
        return -1;
    }

    DB_playItem_t *track = _track_for_file (it, mp4file, file);
    mp4p_atom_t *mp4file_updated = mp4tagutil_modify_meta(mp4file, file, track);
    deadbeef->pl_item_unref (track);
    if (!mp4file_updated) {
        mp4p_atom_free_list(mp4file);
        mp4p_file_close(file);
        return -1;
    }

    int res = mp4p_update_metadata (file, mp4file_updated);

    int close_err =  mp4p_file_close(file);

    mp4p_atom_free_list(mp4file);
    mp4p_atom_free_list(mp4file_updated);

    if (res < 0) {
        return -1;
    }
    if (close_err < 0) {
        return -1;
    }
    _update_file_size (it, fname);
    return 0;
}

static uint32_t
_read_be32 (const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

// Adds the text of the field. Many programs write a "data" atom for each value into the atom of the field, and mp4p loads
// only the first one, so the others are read from the file.
static void
_append_text_values (DB_playItem_t *it, const char *key, mp4p_atom_t *meta_atom, mp4p_file_callbacks_t *file) {
    mp4p_ilst_meta_t *meta = meta_atom->data;
    deadbeef->pl_append_meta (it, key, meta->text);

    uint32_t size = meta_atom->size - 8;
    if (size <= mp4p_ilst_meta_atomdata_write (meta, NULL, 0)) {
        return;
    }
    uint8_t *buffer = malloc (size);
    if (!buffer) {
        return;
    }
    off_t pos = file->tell (file);
    file->seek (file, meta_atom->pos + 8, SEEK_SET);
    if (file->read (file, buffer, size) == (ssize_t)size) {
        int is_first = 1;
        // size, "data", type of the data, locale, text
        for (uint32_t offs = 0; size - offs >= 16;) {
            const uint8_t *atom = buffer + offs;
            uint32_t atom_size = _read_be32 (atom);
            if (atom_size < 8 || atom_size > size - offs) {
                break;
            }
            if (atom_size >= 16 && !memcmp (atom + 4, "data", 4)) {
                if (!is_first && (_read_be32 (atom + 8) & 0xff) == 1) {
                    char *text = strndup ((const char *)atom + 16, atom_size - 16);
                    if (text) {
                        deadbeef->pl_append_meta (it, key, text);
                        free (text);
                    }
                }
                is_first = 0;
            }
            offs += atom_size;
        }
    }
    file->seek (file, pos, SEEK_SET);
    free (buffer);
}

static void
_load_mp4_tag (mp4p_atom_t *mp4file, mp4p_file_callbacks_t *file, DB_playItem_t *it) {
    int got_itunes_tags = 0;
    mp4p_atom_t *moov = mp4p_atom_find(mp4file, "moov");

    mp4p_atom_t *unused = NULL;
    mp4p_atom_t *ilst = NULL;

    mp4p_atom_t *udta = mp4tagutil_find_udta (moov, &unused, &ilst);
    if (!udta || !ilst) {
        return;
    }

    for (mp4p_atom_t *meta_atom = ilst->subatoms; meta_atom; meta_atom = meta_atom->next) {
        if (!meta_atom->write) {
            // When the atom is not writable, it indicates it wasn't parsed
            continue;
        }
        got_itunes_tags = 1;

        mp4p_ilst_meta_t *meta = meta_atom->data;

        char type[5];
        memcpy (type, meta_atom->type, 4);
        type[4] = 0;
        const char *name = meta->name ? meta->name : type;

        if (!strcasecmp (name, "replaygain_track_gain")) {
            deadbeef->pl_set_item_replaygain (it, DDB_REPLAYGAIN_TRACKGAIN, atof (meta->text));
        }
        else if (!strcasecmp (name, "replaygain_album_gain")) {
            deadbeef->pl_set_item_replaygain (it, DDB_REPLAYGAIN_ALBUMGAIN, atof (meta->text));
        }
        else if (!strcasecmp (name, "replaygain_track_peak")) {
            deadbeef->pl_set_item_replaygain (it, DDB_REPLAYGAIN_TRACKPEAK, atof (meta->text));
        }
        else if (!strcasecmp (name, "replaygain_album_peak")) {
            deadbeef->pl_set_item_replaygain (it, DDB_REPLAYGAIN_ALBUMPEAK, atof (meta->text));
        }
        else {
            int i = 0;
            for (; _mp4_atom_map[i]; i += 2) {
                if (!strcasecmp (name, _mp4_atom_map[i])) {
                    if (meta->text) {
                        _append_text_values (it, _mp4_atom_map[i+1], meta_atom, file);
                    }
                    else if (meta->blob
                             && (meta->data_version_flags & 0xff) == MP4P_ILST_DATA_TYPE_BE_SIGNED_INT
                             && meta->data_size >= 1 && meta->data_size <= 8) {
                        // big-endian signed integer, e.g. tmpo written by iTunes
                        int64_t value = (int8_t)meta->blob[0];
                        for (uint32_t n = 1; n < meta->data_size; n++) {
                            value = (int64_t)((uint64_t)value << 8) | meta->blob[n];
                        }
                        char s[30];
                        snprintf (s, sizeof (s), "%lld", (long long)value);
                        deadbeef->pl_append_meta (it, _mp4_atom_map[i+1], s);
                    }
                    else if (meta->values) {
                        if (!memcmp (meta_atom->type, "trkn", 4)) {
                            if (meta->data_size >= 6) { // leading + idx + total
                                uint16_t track = meta->values[1];
                                uint16_t total = meta->values[2];
                                char s[10];
                                if (track) {
                                    snprintf (s, sizeof (s), "%d", (int)track);
                                    deadbeef->pl_replace_meta (it, "track", s);
                                }
                                if (total) {
                                    snprintf (s, sizeof (s), "%d", (int)total);
                                    deadbeef->pl_replace_meta (it, "numtracks", s);
                                }
                            }
                        }
                        else if (!memcmp (meta_atom->type, "disk", 4)) {
                            if (meta->data_size >= 6) { // leading + idx + total
                                uint16_t track = meta->values[1];
                                uint16_t total = meta->values[2];
                                char s[10];
                                if (track) {
                                    snprintf (s, sizeof (s), "%d", (int)track);
                                    deadbeef->pl_replace_meta (it, "disc", s);
                                }
                                if (total) {
                                    snprintf (s, sizeof (s), "%d", (int)total);
                                    deadbeef->pl_replace_meta (it, "numdiscs", s);
                                }
                            }
                        }
                        else if (!strcmp (_mp4_atom_map[i+1], "genre")) {
                            if (meta->values[0]) {
                                const char *genre = mp4p_genre_name_for_index(meta->values[0]);
                                if (genre) {
                                    deadbeef->pl_append_meta (it, _mp4_atom_map[i+1], genre);
                                }
                            }
                        }
                        else {
                            char s[10];
                            snprintf (s, sizeof (s), "%d", (int)meta->values[0]);
                            deadbeef->pl_replace_meta (it, _mp4_atom_map[i+1], s);
                        }
                    }
                    break;
                }
            }

            if (!_mp4_atom_map[i] && meta->name && meta->text) {
                // unknown field
                _append_text_values (it, meta->name, meta_atom, file);
            }

        }
    }
    if (got_itunes_tags) {
        uint32_t f = deadbeef->pl_get_item_flags (it);
        f |= DDB_TAG_ITUNES;
        deadbeef->pl_set_item_flags (it, f);
    }
}



void
mp4_load_tags (mp4p_atom_t *mp4file, mp4p_file_callbacks_t *file, DB_playItem_t *it) {
    // the MP4 tag wins over the APEv2 and ID3 tags, whose fields the track may have already
    DB_playItem_t *other = deadbeef->pl_item_alloc ();
    deadbeef->pl_item_copy (other, it);
    deadbeef->pl_delete_all_meta (it);
    _load_mp4_tag (mp4file, file, it);
    ddb_tags_add_missing (deadbeef, it, other);
    deadbeef->pl_item_unref (other);
}

static ssize_t
_file_read (mp4p_file_callbacks_t *stream, void *ptr, size_t size) {
    return deadbeef->fread (ptr, 1, size, (DB_FILE *)stream->ptrhandle);
}

static off_t
_file_seek (mp4p_file_callbacks_t *stream, off_t offset, int whence) {
    return deadbeef->fseek ((DB_FILE *)stream->ptrhandle, offset, whence);
}

static off_t
_file_tell (mp4p_file_callbacks_t *stream) {
    return (off_t)deadbeef->ftell ((DB_FILE *)stream->ptrhandle);
}

void
mp4_init_ddb_file_callbacks (mp4p_file_callbacks_t *cb) {
    cb->read = _file_read;
    cb->seek = _file_seek;
    cb->tell = _file_tell;
}

static int
_read_metadata_of_file (DB_playItem_t *it, mp4p_file_callbacks_t *cb, DB_FILE *fp) {
    mp4p_atom_t *mp4file = mp4p_open (cb);
    if (!mp4p_atom_find (mp4file, "moov")) {
        mp4p_atom_free_list (mp4file);
        return -1;
    }

    DB_playItem_t *chapter = NULL;
    if (_is_chapter (it)) {
        chapter = deadbeef->pl_item_alloc ();
        deadbeef->pl_item_copy (chapter, it);
    }

    deadbeef->pl_delete_all_meta (it);

    // APEv2 and ID3 tags add what the MP4 tag doesn't have
    ddb_tags_read_by_priority (deadbeef, it, fp, 0);
    mp4_load_tags (mp4file, cb, it);
    mp4p_atom_free_list (mp4file);

    if (chapter) {
        _replace_fields_of_chapter (it, chapter);
        deadbeef->pl_item_unref (chapter);
    }
    return 0;
}

int
mp4_read_metadata (DB_playItem_t *it) {
    char fname[PATH_MAX];
    deadbeef->pl_get_meta (it, ":URI", fname, sizeof (fname));
    DB_FILE *fp = deadbeef->fopen (fname);
    if (!fp) {
        return -1;
    }

    if (fp->vfs->is_streaming ()) {
        deadbeef->fclose (fp);
        return -1;
    }

    mp4p_file_callbacks_t cb;
    memset (&cb, 0, sizeof (cb));
    cb.ptrhandle = fp;
    mp4_init_ddb_file_callbacks(&cb);

    int res = _read_metadata_of_file (it, &cb, fp);
    deadbeef->fclose (fp);

    return res;
}

mp4p_atom_t *
mp4_get_cover_atom (mp4p_atom_t *mp4file) {
    mp4p_atom_t *moov = mp4p_atom_find(mp4file, "moov");
    if (!moov) {
        return NULL;
    }
    mp4p_atom_t *meta = NULL;
    mp4p_atom_t *ilst = NULL;
    mp4p_atom_t *udta = mp4tagutil_find_udta (moov, &meta, &ilst);
    if (!udta || !ilst) {
        return NULL;
    }

    for (mp4p_atom_t *curr = ilst->subatoms; curr; curr = curr->next) {
        if (!mp4p_atom_type_compare(curr, "covr")) {
            return curr;
        }
    }
    return NULL;
}

static mp4p_atom_t *
_find_chapter_trak (mp4p_atom_t *mp4file, uint32_t track_id) {
    for (mp4p_atom_t *trak_atom = mp4p_atom_find (mp4file, "moov/trak"); trak_atom; trak_atom = trak_atom->next) {
        if (mp4p_atom_type_compare (trak_atom, "trak") || !mp4p_trak_has_chapters (trak_atom)) {
            continue;
        }
        mp4p_atom_t *text_atom = mp4p_atom_find (trak_atom, "trak/mdia/minf/stbl/stsd/text");
        mp4p_atom_t *tkhd_atom = mp4p_atom_find (trak_atom, "trak/tkhd");
        if (text_atom && tkhd_atom) {
            mp4p_tkhd_t *tkhd = tkhd_atom->data;
            if (tkhd->track_id == track_id) {
                return trak_atom;
            }
        }
    }
    return NULL;
}

mp4_chapter_t *
mp4_load_chapters (mp4p_atom_t *mp4file, mp4p_atom_t *trak, DB_FILE *fp, int junk, int samplerate, int *num_chapters) {
    *num_chapters = 0;

    mp4p_atom_t *chap_atom = mp4p_atom_find (trak, "trak/tref/chap");
    if (!chap_atom) {
        return NULL;
    }
    mp4p_chap_t *chap = chap_atom->data;

    for (int i = 0; i < chap->number_of_entries; i++) {
        mp4p_atom_t *trak_atom = _find_chapter_trak (mp4file, chap->entries[i]);
        if (!trak_atom) {
            continue;
        }

        mp4p_atom_t *stts_atom = mp4p_atom_find (trak_atom, "trak/mdia/minf/stbl/stts");
        mp4p_atom_t *mdhd_atom = mp4p_atom_find (trak_atom, "trak/mdia/mdhd");
        mp4p_atom_t *stbl_atom = mp4p_atom_find (trak_atom, "trak/mdia/minf/stbl");
        mp4p_atom_t *stsz_atom = mp4p_atom_find (stbl_atom, "stbl/stsz");
        if (stts_atom == NULL || mdhd_atom == NULL || stbl_atom == NULL || stsz_atom == NULL) {
            return NULL;
        }

        mp4p_mdhd_t *mdhd = mdhd_atom->data;
        mp4p_stsz_t *stsz = stsz_atom->data;

        if (mdhd->time_scale == 0 || stsz->number_of_entries == 0) {
            return NULL;
        }

        // When all chapters have one size, the file has no table which would limit their number
        int64_t file_size = deadbeef->fgetlength (fp);
        if (file_size >= 0 && (uint64_t)stsz->sample_size * stsz->number_of_entries > (uint64_t)file_size) {
            return NULL;
        }

        mp4_chapter_t *chapters = calloc (stsz->number_of_entries, sizeof (mp4_chapter_t));
        if (!chapters) {
            return NULL;
        }

        int64_t curr_sample = 0;
        for (uint32_t sample = 0; sample < stsz->number_of_entries; sample++) {
            uint64_t offs = mp4p_sample_offset (stbl_atom, sample);
            uint32_t size = mp4p_sample_size (stbl_atom, sample);

            mp4_chapter_t *ch = &chapters[*num_chapters];

            // chapter text sample: 16-bit big endian length, followed by the text
            uint8_t *buffer = size >= 2 ? malloc (size) : NULL;
            if (buffer) {
                deadbeef->fseek (fp, offs + junk, SEEK_SET);
                if (size == deadbeef->fread (buffer, 1, size, fp)) {
                    int len = (buffer[0] << 8) | buffer[1];
                    len = min (len, (int)size - 2);
                    if (len > 0) {
                        ch->title = strndup ((const char *)&buffer[2], len);
                    }
                }
                free (buffer);
            }

            ch->startsample = curr_sample;
            uint64_t duration = mp4p_stts_sample_duration (stts_atom, sample);
            curr_sample += (int64_t)(duration * samplerate / mdhd->time_scale);
            ch->endsample = curr_sample - 1;
            (*num_chapters)++;
        }
        return chapters;
    }
    return NULL;
}

void
mp4_chapters_free (mp4_chapter_t *chapters, int num_chapters) {
    if (!chapters) {
        return;
    }
    for (int i = 0; i < num_chapters; i++) {
        free (chapters[i].title);
    }
    free (chapters);
}

DB_playItem_t *
mp4_insert_with_chapters (
    ddb_playlist_t *plt,
    DB_playItem_t *after,
    DB_playItem_t *origin,
    const mp4_chapter_t *chapters,
    int num_chapters,
    const char *filetype,
    int samplerate) {
    deadbeef->pl_lock ();
    DB_playItem_t *ins = after;
    int untitled_count = 0; // only chapters without a (valid) title consume a number
    for (int i = 0; i < num_chapters; i++) {
        const char *uri = deadbeef->pl_find_meta_raw (origin, ":URI");
        const char *dec = deadbeef->pl_find_meta_raw (origin, ":DECODER");
        DB_playItem_t *it = deadbeef->pl_item_alloc_init (uri, dec);
        deadbeef->pl_set_meta_int (it, ":TRACKNUM", i);
        deadbeef->pl_set_meta_int (it, "TRACK", i);
        // poor-man utf8 check
        if (!chapters[i].title || deadbeef->junk_detect_charset (chapters[i].title)) {
            char s[1000];
            snprintf (s, sizeof (s), "Chapter %d", ++untitled_count);
            deadbeef->pl_add_meta (it, "title", s);
        }
        else {
            deadbeef->pl_add_meta (it, "title", chapters[i].title);
        }
        deadbeef->pl_item_set_startsample (it, chapters[i].startsample);
        deadbeef->pl_item_set_endsample (it, chapters[i].endsample);
        deadbeef->pl_replace_meta (it, ":FILETYPE", filetype);
        float duration = (float)(chapters[i].endsample - chapters[i].startsample + 1) / samplerate;
        deadbeef->plt_set_item_duration (plt, it, duration);
        after = deadbeef->plt_insert_item (plt, after, it);
        deadbeef->pl_item_unref (it);
    }
    deadbeef->pl_item_ref (after);

    DB_playItem_t *first = deadbeef->pl_get_next (ins, PL_MAIN);

    if (!first) {
        first = deadbeef->plt_get_first (plt, PL_MAIN);
    }

    if (!first) {
        deadbeef->pl_unlock ();
        return NULL;
    }
    // copy metadata from embedded tags
    uint32_t f = deadbeef->pl_get_item_flags (origin);
    f |= DDB_IS_SUBTRACK;
    deadbeef->pl_set_item_flags (origin, f);
    deadbeef->pl_items_copy_junk (origin, first, after);
    deadbeef->pl_item_unref (first);

    deadbeef->pl_unlock ();
    return after;
}
