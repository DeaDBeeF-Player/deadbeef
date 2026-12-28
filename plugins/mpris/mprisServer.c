/*
    MPRIS plugin for DeaDBeeF Player
    Copyright (C) Peter Lamby and other contributors
    See the file COPYING for more details
*/

#include <stdint.h>
#include <inttypes.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <assert.h>
#include <pthread.h>

#include <glib.h>
#include <gio/gio.h>

#include "logging.h"
#include "lyricsformat.h"
#include "mprisServer.h"

extern DB_functions_t *deadbeef;
extern DB_misc_t plugin;

#define BUS_NAME "org.mpris.MediaPlayer2.DeaDBeeF"
#define OBJECT_NAME "/org/mpris/MediaPlayer2"
#define PLAYER_INTERFACE "org.mpris.MediaPlayer2.Player"
#define PROPERTIES_INTERFACE "org.freedesktop.DBus.Properties"
#define CURRENT_TRACK -1

typedef GVariant* (*ProduceVariantCb)(const char *valueStr);

struct MetaFormatRecord {
    const char *fieldName;
    const char *valueFormat;
    const ProduceVariantCb produceVariantCb;
    char *bytecode;
};

static const char xmlForNode[] =
    "<node name='/org/mpris/MediaPlayer2'>"
    "    <interface name='org.mpris.MediaPlayer2'>"
    "        <method name='Raise'/>"
    "        <method name='Quit'/>"
    "        <property access='read'    name='CanQuit'             type='b'/>"
    "        <property access='read'    name='CanRaise'            type='b'/>"
    "        <property access='read'    name='HasTrackList'        type='b'/>"
    "        <property access='read'    name='Identity'            type='s'/>"
    "        <property access='read' name='DesktopEntry'        type='s'/>"
    "        <property access='read'    name='SupportedUriSchemes' type='as'/>"
    "        <property access='read'    name='SupportedMimeTypes'  type='as'/>"
    "    </interface>"
    "    <interface name='org.mpris.MediaPlayer2.Player'>"
    "        <method name='Next'/>"
    "        <method name='Previous'/>"
    "        <method name='Pause'/>"
    "        <method name='PlayPause'/>"
    "        <method name='Stop'/>"
    "        <method name='Play'/>"
    "        <method name='Seek'>"
    "            <arg name='Offset'      type='x'/>"
    "        </method>"
    "        <method name='SetPosition'>"
    "            <arg name='TrackId'     type='o'/>"
    "            <arg name='Position'    type='x'/>"
    "        </method>"
    "        <method name='OpenUri'>"
    "            <arg name='Uri'         type='s'/>"
    "        </method>"
    "        <signal name='Seeked'>"
    "            <arg name='Position'    type='x' direction='out'/>"
    "        </signal>"
    "        <property access='read'         name='PlaybackStatus' type='s'/>"
    "        <property access='readwrite' name='LoopStatus'     type='s'/>"
    "        <property access='readwrite' name='Rate'           type='d'/>"
    "        <property access='readwrite' name='Shuffle'        type='b'/>"
    "        <property access='read'      name='Metadata'       type='a{sv}'/>"
    "        <property access='readwrite' name='Volume'         type='d'/>"
    "        <property access='read'      name='Position'       type='x'>"
    "            <annotation name='org.freedesktop.DBus.Property.EmitsChangedSignal' value='false'/>"
    "        </property>"
    "        <property access='read'         name='MinimumRate'   type='d'/>"
    "        <property access='read'         name='MaximumRate'   type='d'/>"
    "        <property access='read'         name='CanGoNext'     type='b'/>"
    "        <property access='read'         name='CanGoPrevious' type='b'/>"
    "        <property access='read'         name='CanPlay'       type='b'/>"
    "        <property access='read'         name='CanPause'      type='b'/>"
    "        <property access='read'         name='CanSeek'       type='b'/>"
    "        <property access='read'         name='CanControl'    type='b'>"
    "            <annotation name='org.freedesktop.DBus.Property.EmitsChangedSignal' value='false'/>"
    "        </property>"
    "    </interface>"
    "</node>";

static GDBusConnection *globalConnection = NULL;
static GMainContext *serverContext;
static GMainLoop *loop;

// The metadata is built on the thread that handles player messages and on the D-Bus thread
static pthread_once_t bytecodeOnce = PTHREAD_ONCE_INIT;
static pthread_mutex_t artworkMutex = PTHREAD_MUTEX_INITIALIZER;

// What was sent last, and the order of sending: taken before the artwork and the playlist lock, never while holding them
static pthread_mutex_t sentMutex = PTHREAD_MUTEX_INITIALIZER;
static GVariant *sentMetadata;
static int sentCanGo = -1;

#define TRACK_INFO_UPDATE_DELAY_MS 100
static gint updateScheduled;

void mprisArtworkLock(void) {
    pthread_mutex_lock(&artworkMutex);
}

void mprisArtworkUnlock(void) {
    pthread_mutex_unlock(&artworkMutex);
}

char *mprisFileUriFromPath(const char *path) {
    if (path == NULL || path[0] != '/') {
        return NULL;
    }
    return g_filename_to_uri(path, NULL, NULL);
}

// A valid D-Bus object path for the track at trackIndex of the playlist at playlistIndex
static void formatTrackId(char *buf, size_t size, int playlistIndex, int trackIndex) {
    if (playlistIndex >= 0 && trackIndex >= 0) {
        snprintf(buf, size, "/DeaDBeeF/%d/%d", playlistIndex, trackIndex);
    } else {
        // The playing track is not in the current playlist (e.g. it was removed): '-' is not allowed in an object path
        snprintf(buf, size, "/DeaDBeeF/NotInPlaylist");
    }
}

// The index of the playing track in the streamer's current playlist, or -1
static int playingTrackIndex(DB_functions_t *deadbeef, DB_playItem_t *track, int playlistIndex) {
    int idx = -1;
    ddb_playlist_t *pl = deadbeef->plt_get_for_idx(playlistIndex);
    if (pl) {
        idx = deadbeef->plt_get_item_idx(pl, track, PL_MAIN);
        deadbeef->plt_unref(pl);
    }
    return idx;
}

static GVariant* produceScalarString(const char *valueStr) {
    return g_variant_new_string(valueStr);
}

static GVariant* produceSingleStringArray(const char *valueStr) {
    GVariantBuilder arrayBuilder;
    g_variant_builder_init(&arrayBuilder, G_VARIANT_TYPE("as"));

    g_variant_builder_add(&arrayBuilder, "s", valueStr);

    return g_variant_builder_end(&arrayBuilder);
}

static GVariant* produceScalarInt(const char *valueStr) {
    gint32 value = atoi(valueStr);

    if (value <= 0) {
        return NULL;
    }

    return g_variant_new_int32(value);
}

static char* chompCr(char *str) {
    size_t len = strlen(str);

    if (len > 0 && str[len - 1] == '\r') {
        str[len - 1] = '\0';
    }

    return str;
}

static GVariant* produceArrayOfTokens(const char *valueStr) {
    char **tokens = g_strsplit(valueStr, "\n", -1);

    GVariantBuilder arrayBuilder;
    g_variant_builder_init(&arrayBuilder, G_VARIANT_TYPE("as"));

    for (char **token = tokens; *token; token++) {
        g_variant_builder_add(&arrayBuilder, "s", chompCr(*token));
    }

    g_strfreev(tokens);

    return g_variant_builder_end(&arrayBuilder);
}

static struct MetaFormatRecord metaFormatRecords[] = {
    { "xesam:title",          "%title%",                                                 produceScalarString      },
    { "xesam:album",          "%album%",                                                 produceScalarString      },
    { "xesam:artist",         "$if(%artist%,%artist%,Unknown Artist)",                   produceSingleStringArray },
    { "xesam:albumArtist",    "%album artist%",                                          produceSingleStringArray },
    { "xesam:trackNumber",    "%track number%",                                          produceScalarInt         },
    { "xesam:genre",          "%genre%",                                                 produceArrayOfTokens     },
    { "xesam:contentCreated", "%date%",                                                  produceScalarString      }, //TODO format date
    { "xesam:asText",         LYRICS_FORMAT,                                             produceScalarString     },
    { "xesam:comment",        "$meta(comment)",                                          produceSingleStringArray },
    { NULL                                                                                                        }
};

static void compileTfBytecode(void) {
    trace("Compiling tf bytecode\n");
    for (struct MetaFormatRecord *record = metaFormatRecords; record->fieldName; record++) {
        record->bytecode = deadbeef->tf_compile(record->valueFormat);
        assert(record->bytecode);
    }
}

static void freeTfBytecode(DB_functions_t *deadbeef) {
    trace("Freeing tf bytecode\n");
    for (struct MetaFormatRecord *record = metaFormatRecords; record->fieldName; record++) {
        deadbeef->tf_free(record->bytecode);
    }
}

// Called on a thread of the artwork plugin
static void coverartCallback(int error, ddb_cover_query_t *query, ddb_cover_info_t *cover) {
    struct MprisData *mprisData = (struct MprisData*) query->user_data;
    if (!(query->flags & DDB_ARTWORK_FLAG_CANCELLED)) {
        ArtworkData_t *art_data = &(mprisData->artworkData);
        char *cover_path = NULL;
        if (cover && cover->cover_found) {
            // NULL when the image is only in memory, or in a container such as an archive
            cover_path = mprisFileUriFromPath(cover->image_filename);
            trace("Loaded cover for %p, (uri: %s)\n", query->track, cover_path ? cover_path : "none");
        }

        // Replace the cover, unless another track is playing by now. Both tracks are referenced, so the same pointer
        // means the same track.
        gboolean isCurrent = FALSE;
        mprisArtworkLock();
        if (art_data->track == query->track) {
            char *old_path = art_data->path;
            art_data->path = cover_path;
            art_data->loading = 0;
            cover_path = old_path;
            isCurrent = TRUE;
        }
        mprisArtworkUnlock();
        g_free(cover_path);

        if (isCurrent) {
            scheduleTrackInfoUpdate(mprisData);
        }
    }

    if (cover) {
        mprisData->artworkData.artwork->cover_info_release(cover);
    }
    mprisData->deadbeef->pl_item_unref(query->track);
    free(query);
}

GVariant* getMetadataForTrack(int track_id, struct MprisData *mprisData) {
    DB_playItem_t *track = NULL;
    DB_functions_t *deadbeef = mprisData->deadbeef;
    GVariant *tmp;
    GVariantBuilder *builder = g_variant_builder_new(G_VARIANT_TYPE("a{sv}"));

    track = deadbeef->streamer_get_playing_track();

    if (track != NULL) {
        char buf[500];
        int buf_size = sizeof(buf);
        int64_t duration = deadbeef->pl_get_item_duration(track) * 1000000;
        int playlistIndex = deadbeef->streamer_get_current_playlist();
        int id = playingTrackIndex(deadbeef, track, playlistIndex);

        formatTrackId(buf, sizeof(buf), playlistIndex, id);
        trace("get Metadata trackid: %s\n", buf);
        g_variant_builder_add(builder, "{sv}", "mpris:trackid", g_variant_new("o", buf));

        trace("get Metadata duration: %" PRId64 "\n", duration);
        if (duration > 0) {
            g_variant_builder_add(builder, "{sv}", "mpris:length", g_variant_new("x", duration));
        }

        // Not under pl_lock: the artwork plugin takes it while cover_get may be waiting for that plugin
        if (mprisData->artworkData.artwork != NULL) {
            ArtworkData_t *art_data = &(mprisData->artworkData);

            // The path is replaced and freed on another thread when a cover is loaded: copy it into the variant while
            // the lock is held
            mprisArtworkLock();
            if (art_data->track == track) {
                const char *albumArtUri = NULL;
                if (art_data->path) {
                    trace("cover ready. Artwork is: %s\n", art_data->path);
                    albumArtUri = art_data->path;
                }
                else if (art_data->loading) {
                    trace("The cover is still loading\n");
                }
                else {
                    trace("Cover not found, using default (uri: %s)\n", art_data->default_path ? art_data->default_path : "none");
                    albumArtUri = art_data->default_path;
                }
                if (albumArtUri != NULL) {
                    g_variant_builder_add(builder, "{sv}", "mpris:artUrl", g_variant_new("s", albumArtUri));
                }
            }
            else if (!art_data->disconnected) {
                // Replace track so that artwork won't be called multiple times, and drop the cover of the previous track
                if (art_data->track != NULL) {
                    deadbeef->pl_item_unref(art_data->track);
                }
                deadbeef->pl_item_ref(track);
                art_data->track = track;
                g_free(art_data->path);
                art_data->path = NULL;
                art_data->loading = 0;

                ddb_cover_query_t *artworkQuery = calloc(sizeof(ddb_cover_query_t),1);
                if (artworkQuery) {
                    trace("getting cover for track %p\n", track);
                    artworkQuery->_size = sizeof(ddb_cover_query_t);
                    // Released in coverartCallback, which is always called
                    deadbeef->pl_item_ref(track);
                    artworkQuery->track = track;
                    art_data->loading = 1;
                    artworkQuery->user_data = mprisData;
                    artworkQuery->source_id = art_data->source_id;
                    art_data->artwork->cover_get(artworkQuery, coverartCallback);
                }
            }
            mprisArtworkUnlock();
        }

        deadbeef->pl_lock();

        // init on first access
        pthread_once(&bytecodeOnce, compileTfBytecode);

        for (struct MetaFormatRecord *record = metaFormatRecords; record->fieldName; record++) {
            assert(record->valueFormat);
            assert(record->produceVariantCb);
            assert(record->bytecode);

            ddb_tf_context_t ctx = {
                sizeof(ddb_tf_context_t),
                DDB_TF_CONTEXT_NO_DYNAMIC | DDB_TF_CONTEXT_MULTILINE,
                track,
                NULL,
                0,
                0,
                PL_MAIN,
                0
            };

            if (deadbeef->tf_eval(&ctx, record->bytecode, buf, buf_size) < 0) {
                trace("failed to produce string for field %s\n", record->fieldName);
                continue;
            }

            if (g_str_equal(buf, "")) {
                trace("resulting string is empty, skipping %s field\n", record->fieldName);
                continue;
            }

            size_t len = strlen(buf);
            const char *end = NULL;
            if (!(g_utf8_validate (buf, -1, &end) && (end == buf + len))) {
                trace("meta string for '%s' failed utf8 validation: %s\n", record->fieldName, buf);
                continue;
            }

            trace("got string '%s' for field %s\n", buf, record->fieldName);

            GVariant *variant = record->produceVariantCb(buf);
            if (!variant) {
                trace("can't convert string '%s' to proper variant, skipping %s field\n", buf, record->fieldName);
                continue;
            }

            g_variant_builder_add(builder, "{sv}", record->fieldName, variant);
        }

        // A local path becomes a file:// URI with escaped characters (the file name bytes need not be UTF-8);
        // other locations (such as http://) are passed on when they are valid UTF-8
        const char *uri = deadbeef->pl_find_meta(track, ":URI");
        char *url = NULL;
        if (uri != NULL) {
            if (uri[0] == '/') {
                url = mprisFileUriFromPath(uri);
            }
            else if (uri[0] != '\0' && g_utf8_validate(uri, -1, NULL)) {
                url = g_strdup(uri);
            }
        }
        if (url != NULL) {
            trace("got url '%s'\n", url);
            g_variant_builder_add(builder, "{sv}", "xesam:url", g_variant_new_string(url));
            g_free(url);
        }
        else {
            trace("no valid url for '%s', skipping xesam:url field\n", uri ? uri : "");
        }

        deadbeef->pl_unlock();
        deadbeef->pl_item_unref(track);
    } else {
        trace("get Metadata trackid: /org/mpris/MediaPlayer2/TrackList/NoTrack\n");
        g_variant_builder_add(builder, "{sv}", "mpris:trackid", g_variant_new("o", "/org/mpris/MediaPlayer2/TrackList/NoTrack"));
    }
    tmp = g_variant_builder_end(builder);
    g_variant_builder_unref(builder);

    return tmp;
}

gboolean deadbeef_can_seek(DB_functions_t *deadbeef) {
    gboolean can_seek = FALSE;
    DB_output_t *output = deadbeef->get_output();
    if (output) {
        DB_playItem_t *track = deadbeef->streamer_get_playing_track();
        if (track) {
            can_seek = deadbeef->pl_get_item_duration(track) > 0;
            deadbeef->pl_item_unref(track);
        }
    }
    return can_seek;
}

static gboolean deadbeef_hasselectedorplayingtrack(struct MprisData *userData, int offset) {
    DB_functions_t *deadbeef = ((struct MprisData *)userData)->deadbeef;
    ddb_playlist_t *pl = NULL;
    DB_playItem_t *playing_track = deadbeef->streamer_get_playing_track();
    int idx = -1;
    if (playing_track) {
        pl = deadbeef->plt_get_for_idx(deadbeef->streamer_get_current_playlist());
        if (pl) {
            idx = deadbeef->plt_get_item_idx(pl, playing_track, PL_MAIN) + offset;
        }
        deadbeef->pl_item_unref(playing_track);
    } else {
        pl = deadbeef->plt_get_curr();
        if (pl) {
            idx = deadbeef->plt_get_cursor(pl, PL_MAIN) + offset;
        }
    }

    if (pl) {
        if (offset != 0 && (deadbeef->streamer_get_repeat() != DDB_REPEAT_OFF || deadbeef->streamer_get_shuffle() != DDB_SHUFFLE_OFF)) {
            int count = deadbeef->plt_get_item_count(pl, PL_MAIN);
            deadbeef->plt_unref(pl);
            return count > 0;
        }
        DB_playItem_t *track = deadbeef->plt_get_item_for_idx(pl, idx, PL_MAIN);
        deadbeef->plt_unref(pl);
        if (track) {
            deadbeef->pl_item_unref(track);
            return TRUE;
        }
    }
    return FALSE;
}

static void onRootMethodCallHandler(GDBusConnection *connection, const char *sender, const char *objectPath,
                                    const char *interfaceName, const char *methodName, GVariant *parameters,
                                    GDBusMethodInvocation *invocation, void *userData) {
    trace("Method call on root interface. sender: %s, methodName %s\n", sender, methodName);
    DB_functions_t *deadbeef = ((struct MprisData *)userData)->deadbeef;

    if (strcmp(methodName, "Quit") == 0) {
        g_dbus_method_invocation_return_value(invocation, NULL);
        deadbeef->sendmessage(DB_EV_TERMINATE, 0, 0, 0);
    } else if (strcmp(methodName, "Raise") == 0) {
        GDesktopAppInfo *dskapp = g_desktop_app_info_new ("deadbeef.desktop");
        if (dskapp) {
            g_app_info_launch ((GAppInfo *) dskapp, NULL, NULL, NULL);
            g_object_unref (dskapp);
        } else {
            deadbeef->sendmessage (DB_EV_ACTIVATED, 0, 0, 0);
        }
        g_dbus_method_invocation_return_value(invocation, NULL);
    } else {
        trace("Error! Unsupported method. %s.%s\n", interfaceName, methodName);
        g_dbus_method_invocation_return_error(invocation, G_DBUS_ERROR, G_DBUS_ERROR_NOT_SUPPORTED,
                                              "Method %s.%s not supported", interfaceName, methodName);
    }
}

static GVariant* onRootGetPropertyHandler(GDBusConnection *connection, const char *sender, const char *objectPath,
                                          const char *interfaceName, const char *propertyName, GError **error,
                                          void *userData) {
    trace("Get property call on root interface. sender: %s, propertyName: %s\n", sender, propertyName);
    GVariant *result = NULL;

    if (strcmp(propertyName, "CanQuit") == 0) {
        result = g_variant_new_boolean(TRUE);
    } else if (strcmp(propertyName, "CanRaise") == 0) {
        result = g_variant_new_boolean(TRUE);
    } else if (strcmp(propertyName, "HasTrackList") == 0) {
        result = g_variant_new_boolean(FALSE);
    } else if (strcmp(propertyName, "Identity") == 0) {
        result = g_variant_new_string("DeaDBeeF");
    } else if (strcmp(propertyName, "DesktopEntry") == 0) {
        result = g_variant_new_string("deadbeef");
    } else if (strcmp(propertyName, "SupportedUriSchemes") == 0) {
        GVariantBuilder *builder = g_variant_builder_new(G_VARIANT_TYPE("as"));
        //TODO find uri schemata
        g_variant_builder_add(builder, "s", "file");
        g_variant_builder_add(builder, "s", "http");
        g_variant_builder_add(builder, "s", "cdda");
        result = g_variant_builder_end(builder);
        g_variant_builder_unref(builder);
    } else if (strcmp(propertyName, "SupportedMimeTypes") == 0){
        GVariantBuilder *builder = g_variant_builder_new(G_VARIANT_TYPE("as"));

        // MIME types from the .desktop file
        g_variant_builder_add(builder, "s", "audio/aac");
        g_variant_builder_add(builder, "s", "audio/aacp");
        g_variant_builder_add(builder, "s", "audio/x-it");
        g_variant_builder_add(builder, "s", "audio/x-flac");
        g_variant_builder_add(builder, "s", "audio/x-mod");
        g_variant_builder_add(builder, "s", "audio/mpeg");
        g_variant_builder_add(builder, "s", "audio/x-mpeg");
        g_variant_builder_add(builder, "s", "audio/x-mpegurl");
        g_variant_builder_add(builder, "s", "audio/mp3");
        g_variant_builder_add(builder, "s", "audio/prs.sid");
        g_variant_builder_add(builder, "s", "audio/x-scpls");
        g_variant_builder_add(builder, "s", "audio/x-s3m");
        g_variant_builder_add(builder, "s", "application/ogg");
        g_variant_builder_add(builder, "s", "application/x-ogg");
        g_variant_builder_add(builder, "s", "audio/x-vorbis+ogg");
        g_variant_builder_add(builder, "s", "audio/ogg");
        g_variant_builder_add(builder, "s", "audio/wma");
        g_variant_builder_add(builder, "s", "audio/x-xm");
        result = g_variant_builder_end(builder);
        g_variant_builder_unref(builder);
    }
    return result;
}

static const GDBusInterfaceVTable rootInterfaceVTable = {
    onRootMethodCallHandler,
    onRootGetPropertyHandler,
    NULL
};

static void onPlayerMethodCallHandler(GDBusConnection *connection, const char *sender, const char *objectPath,
                                      const char *interfaceName, const char *methodName, GVariant *parameters,
                                      GDBusMethodInvocation *invocation, void *userData) {
    trace("Method call on Player interface. sender: %s, methodName %s\n", sender, methodName);
    trace("Parameter signature is %s\n", g_variant_get_type_string (parameters));
    struct MprisData *mprisData = (struct MprisData *)userData;
    DB_functions_t *deadbeef = mprisData->deadbeef;

    if (strcmp(methodName, "Next") == 0) {
        g_dbus_method_invocation_return_value(invocation, NULL);
        deadbeef->sendmessage(DB_EV_NEXT, 0, 0, 0);
    } else if (strcmp(methodName, "Previous") == 0) {
        g_dbus_method_invocation_return_value(invocation, NULL);

        if (mprisData->previousAction == PREVIOUS_ACTION_PREV_OR_RESTART && mprisData->prevOrRestart && mprisData->prevOrRestart->callback2 != NULL) {
            mprisData->prevOrRestart->callback2(mprisData->prevOrRestart, DDB_ACTION_CTX_MAIN);
        } else {
            deadbeef->sendmessage(DB_EV_PREV, 0, 0, 0);
        }
    } else if (strcmp(methodName, "Pause") == 0) {
        g_dbus_method_invocation_return_value(invocation, NULL);
        deadbeef->sendmessage(DB_EV_PAUSE, 0, 0, 0);
    } else if (strcmp(methodName, "PlayPause") == 0) {
        g_dbus_method_invocation_return_value(invocation, NULL);

        if (deadbeef->get_output()->state() == OUTPUT_STATE_PLAYING) {
            deadbeef->sendmessage(DB_EV_PAUSE, 0, 0, 0);
        } else {
            deadbeef->sendmessage(DB_EV_PLAY_CURRENT, 0, 0, 0);
        }

    } else if (strcmp(methodName, "Stop") == 0) {
        g_dbus_method_invocation_return_value(invocation, NULL);
        deadbeef->sendmessage(DB_EV_STOP, 0, 0, 0);
    } else if (strcmp(methodName, "Play") == 0) {
        if (deadbeef->get_output()->state() != OUTPUT_STATE_PLAYING)
            deadbeef->sendmessage(DB_EV_PLAY_CURRENT, 0, 0, 0);
        g_dbus_method_invocation_return_value(invocation, NULL);
    } else if (strcmp(methodName, "Seek") == 0) {
        DB_playItem_t *track = deadbeef->streamer_get_playing_track();

        if (track != NULL) {
            float durationInMilliseconds = deadbeef->pl_get_item_duration(track) * 1000.0;
            float positionInMilliseconds= deadbeef->streamer_get_playpos() * 1000.0;
            int64_t offsetInMicroseconds;
            g_variant_get(parameters, "(x)", &offsetInMicroseconds);
            float offsetInMilliseconds = offsetInMicroseconds / 1000.0;

            float newPositionInMilliseconds = positionInMilliseconds + offsetInMilliseconds;
            if (newPositionInMilliseconds < 0) {
                newPositionInMilliseconds = 0;
            }
            if (newPositionInMilliseconds > durationInMilliseconds) {
                deadbeef->sendmessage(DB_EV_NEXT, 0, 0, 0);
            } else {
                deadbeef->sendmessage(DB_EV_SEEK, 0, newPositionInMilliseconds, 0);
            }

            deadbeef->pl_item_unref(track);
        }
        g_dbus_method_invocation_return_value(invocation, NULL);
    } else if (strcmp(methodName, "SetPosition") == 0) {
        int64_t position = 0;
        const char *trackId = NULL;

        g_variant_get(parameters, "(&ox)", &trackId, &position);
        trace("Set %s position %" PRId64 ".\n", trackId, position);

        DB_playItem_t *track = deadbeef->streamer_get_playing_track();
        if (track != NULL) {
            int playlistIndex = deadbeef->streamer_get_current_playlist();
            int playid = playingTrackIndex(deadbeef, track, playlistIndex);
            char buf[200];
            formatTrackId(buf, sizeof(buf), playlistIndex, playid);
            if (strcmp(buf, trackId) == 0) {
                deadbeef->sendmessage(DB_EV_SEEK, 0, position / 1000.0, 0);
            }
            deadbeef->pl_item_unref(track);
        }
        g_dbus_method_invocation_return_value(invocation, NULL);
    } else if (strcmp(methodName, "OpenUri") == 0) {
        const char *uri = NULL;

        g_variant_get(parameters, "(&s)", &uri);
        trace("OpenUri: %s\n", uri);
        //TODO it is probably better to create a new playlist for that. Maybe we can even play it without playlist
        ddb_playlist_t *pl = deadbeef->plt_get_curr();
        int ret = deadbeef->plt_add_file2(0, pl, uri, NULL, NULL);
        deadbeef->plt_unref(pl);
        if (ret == 0) {
            pl = deadbeef->plt_get_curr();
            DB_playItem_t *track = deadbeef->plt_get_last(pl, PL_MAIN);
            int track_id = deadbeef->plt_get_item_idx(pl, track, PL_MAIN);
            deadbeef->plt_unref(pl);
            deadbeef->pl_item_unref(track);
            deadbeef->sendmessage(DB_EV_PLAY_NUM, 0, track_id, 0);
        }
        g_dbus_method_invocation_return_value(invocation, NULL);
    } else {
        trace("Error! Unsupported method. %s.%s\n", interfaceName, methodName);
        g_dbus_method_invocation_return_error(invocation, G_DBUS_ERROR, G_DBUS_ERROR_NOT_SUPPORTED,
                                              "Method %s.%s not supported", interfaceName, methodName);
    }
}

static GVariant* onPlayerGetPropertyHandler(GDBusConnection *connection, const char *sender, const char *objectPath,
                                            const char *interfaceName, const char *propertyName, GError **error,
                                            void *userData) {
    trace("Get property call on Player interface. sender: %s, propertyName: %s\n", sender, propertyName);
    DB_functions_t *deadbeef = ((struct MprisData *)userData)->deadbeef;
    GVariant *result = NULL;

    if (strcmp(propertyName, "PlaybackStatus") == 0) {
        DB_output_t *output = deadbeef->get_output();

        if (output != NULL) {
            switch (output->state()) {
            case OUTPUT_STATE_PLAYING:
                result = g_variant_new_string("Playing");
                break;
            case OUTPUT_STATE_PAUSED:
                result = g_variant_new_string("Paused");
                break;
            case OUTPUT_STATE_STOPPED:
            default:
                result = g_variant_new_string("Stopped");
                break;
            }
        } else {
            result = g_variant_new_string("Stopped");
        }
    } else if (strcmp(propertyName, "LoopStatus") == 0) {
        int loop = deadbeef->conf_get_int("playback.loop", PLAYBACK_MODE_LOOP_ALL);

        switch (loop) {
        case PLAYBACK_MODE_NOLOOP:
            result = g_variant_new_string("None");
            break;
        case PLAYBACK_MODE_LOOP_ALL:
            result = g_variant_new_string("Playlist");
            break;
        case PLAYBACK_MODE_LOOP_SINGLE:
            result = g_variant_new_string("Track");
            break;
        default:
            result = g_variant_new_string("None");
            break;
        }
    } else if (strcmp(propertyName, "Rate") == 0
            || strcmp(propertyName, "MaximumRate") == 0
            || strcmp(propertyName, "MinimumRate") == 0) {
        result = g_variant_new("d", 1.0);
    } else if (strcmp(propertyName, "Shuffle") == 0) {
        if (deadbeef->conf_get_int("playback.order", PLAYBACK_ORDER_LINEAR) == PLAYBACK_ORDER_LINEAR) {
            result = g_variant_new_boolean(FALSE);
        } else {
            result = g_variant_new_boolean(TRUE);
        }
    } else if (strcmp(propertyName, "Metadata") == 0) {
        result = getMetadataForTrack(CURRENT_TRACK, userData);
    } else if (strcmp(propertyName, "Volume") == 0) {
        float volume = (deadbeef->volume_get_db() * 0.02) + 1;

        result = g_variant_new("d", volume);
    } else if (strcmp(propertyName, "Position") == 0) {
        DB_playItem_t *track = deadbeef->streamer_get_playing_track();

        if (track == NULL) {
            result = g_variant_new("x", 0);
        } else {
            float positionInSeconds = deadbeef->streamer_get_playpos();

            result = g_variant_new("x", (uint64_t)(positionInSeconds * 1000000.0));
            deadbeef->pl_item_unref(track);
        }
    } else if (strcmp(propertyName, "CanGoNext") == 0) {
        result = g_variant_new_boolean(deadbeef_hasselectedorplayingtrack(userData, 1));
    } else if (strcmp(propertyName, "CanGoPrevious") == 0) {
        result = g_variant_new_boolean(deadbeef_hasselectedorplayingtrack(userData, -1));
    } else if (strcmp(propertyName, "CanPlay") == 0) {
        result = g_variant_new_boolean(deadbeef_hasselectedorplayingtrack(userData, 0));
    } else if (strcmp(propertyName, "CanPause") == 0) {
        result = g_variant_new_boolean(TRUE);
    } else if (strcmp(propertyName, "CanSeek") == 0) {
        result = g_variant_new_boolean(deadbeef_can_seek(deadbeef));
    } else if (strcmp(propertyName, "CanControl") == 0) {
        result = g_variant_new_boolean(TRUE);
    }
    return result;
}

static int onPlayerSetPropertyHandler(GDBusConnection *connection, const char *sender, const char *objectPath,
                                      const char *interfaceName, const char *propertyName, GVariant *value,
                                      GError **error, gpointer userData) {
    trace("Set property call on Player interface. sender: %s, propertyName: %s\n", sender, propertyName);
    DB_functions_t *deadbeef = ((struct MprisData *)userData)->deadbeef;

    if (strcmp(propertyName, "LoopStatus") == 0) {
        if (deadbeef->conf_get_int("mpris.disable_shuffle_repeat", 0)) {
            return TRUE;
        }
        // Owned by the variant
        const char *status = NULL;
        g_variant_get(value, "&s", &status);
        if (status != NULL) {
            trace("status is %s\n", status);
            if (strcmp(status, "None") == 0) {
                deadbeef->conf_set_int("playback.loop", PLAYBACK_MODE_NOLOOP);
            } else if (strcmp(status, "Playlist") == 0) {
                deadbeef->conf_set_int("playback.loop", PLAYBACK_MODE_LOOP_ALL);
            } else if (strcmp(status, "Track") == 0) {
                deadbeef->conf_set_int("playback.loop", PLAYBACK_MODE_LOOP_SINGLE);
            }

            deadbeef->sendmessage(DB_EV_CONFIGCHANGED, 0, 0, 0);
        }
    } else if (strcmp(propertyName, "Rate") == 0) {
        trace("Setting the rate is not supported\n");
    } else if (strcmp(propertyName, "Shuffle") == 0) {
        if (deadbeef->conf_get_int("mpris.disable_shuffle_repeat", 0)) {
            return TRUE;
        }
        if (g_variant_get_boolean(value)) {
            deadbeef->conf_set_int("playback.order", PLAYBACK_ORDER_SHUFFLE_TRACKS);
        } else {
            deadbeef->conf_set_int("playback.order", PLAYBACK_ORDER_LINEAR);
        }
        deadbeef->sendmessage(DB_EV_CONFIGCHANGED, 0, 0, 0);
    } else if (strcmp(propertyName, "Volume") == 0) {
        double volume = g_variant_get_double(value);
        if (volume > 1.0) {
            volume = 1.0;
        } else if (volume < 0.0) {
            volume = 0.0;
        }
        float newVolume = ((float)volume * 50) - 50;

        deadbeef->volume_set_db(newVolume);
    }

    return TRUE;
}

static const GDBusInterfaceVTable playerInterfaceVTable = {
    onPlayerMethodCallHandler,
    onPlayerGetPropertyHandler,
    onPlayerSetPropertyHandler
};

//***********
//* SIGNALS *
//***********
// There is no connection without a session bus, and until the bus has answered. Clients that connect later read the
// properties themselves.
static gboolean isConnected(const char *signalName) {
    if (g_atomic_pointer_get(&globalConnection) == NULL) {
        trace("not connected to the bus, %s is not sent\n", signalName);
        return FALSE;
    }
    return TRUE;
}

void emitVolumeChanged(float volume) {
    if (!isConnected("Volume")) {
        return;
    }
    GVariantBuilder *builder = g_variant_builder_new(G_VARIANT_TYPE_ARRAY);
    volume = (volume * 0.02) + 1;
    trace("Volume property changed: %f\n", volume);

    g_variant_builder_add(builder, "{sv}", "Volume", g_variant_new("d", volume));
    GVariant *signal[] = {
        g_variant_new_string(PLAYER_INTERFACE),
        g_variant_builder_end(builder),
        g_variant_new_strv(NULL, 0)
    };

    g_dbus_connection_emit_signal(globalConnection, NULL, OBJECT_NAME, PROPERTIES_INTERFACE, "PropertiesChanged",
                                  g_variant_new_tuple(signal, 3), NULL);

    g_variant_builder_unref(builder);
}

void emitSeeked(float position) {
    if (!isConnected("Seeked")) {
        return;
    }
    int64_t positionInMicroseconds = position * 1000000.0;
    trace("Seeked to %" PRId64 "\n", positionInMicroseconds);

    g_dbus_connection_emit_signal(globalConnection, NULL, OBJECT_NAME, PLAYER_INTERFACE, "Seeked",
                                  g_variant_new("(x)", positionInMicroseconds), NULL);
}

static void sendMetadata(int trackId, struct MprisData *userData, gboolean onlyIfChanged) {
    if (!isConnected("Metadata")) {
        return;
    }
    pthread_mutex_lock(&sentMutex);
    GVariant *metadata = g_variant_ref_sink(getMetadataForTrack(trackId, userData));
    if (onlyIfChanged && sentMetadata != NULL && g_variant_equal(metadata, sentMetadata)) {
        g_variant_unref(metadata);
        pthread_mutex_unlock(&sentMutex);
        return;
    }

    GVariantBuilder *builder = g_variant_builder_new(G_VARIANT_TYPE_ARRAY);

    g_variant_builder_add(builder, "{sv}", "Metadata", metadata);

    GVariant *signal[] = {
            g_variant_new_string(PLAYER_INTERFACE),
            g_variant_builder_end(builder),
            g_variant_new_strv(NULL, 0)
    };

    g_dbus_connection_emit_signal(globalConnection, NULL, OBJECT_NAME, PROPERTIES_INTERFACE, "PropertiesChanged",
                                  g_variant_new_tuple(signal, 3), NULL);

    g_variant_builder_unref(builder);

    if (sentMetadata != NULL) {
        g_variant_unref(sentMetadata);
    }
    sentMetadata = metadata;
    pthread_mutex_unlock(&sentMutex);
}

void emitMetadataChanged(int trackId, struct MprisData *userData) {
    sendMetadata(trackId, userData, FALSE);
}

static void sendCanGo(struct MprisData *userData, gboolean onlyIfChanged) {
    if (!isConnected("CanGoNext")) {
        return;
    }
    pthread_mutex_lock(&sentMutex);
    gboolean canPlay = deadbeef_hasselectedorplayingtrack(userData, 0);
    gboolean canGoNext = deadbeef_hasselectedorplayingtrack(userData, 1);
    gboolean canGoPrevious = deadbeef_hasselectedorplayingtrack(userData, -1);
    int canGo = (canPlay ? 1 : 0) | (canGoNext ? 2 : 0) | (canGoPrevious ? 4 : 0);
    if (onlyIfChanged && canGo == sentCanGo) {
        pthread_mutex_unlock(&sentMutex);
        return;
    }
    sentCanGo = canGo;

    GVariantBuilder *builder = g_variant_builder_new(G_VARIANT_TYPE_ARRAY);

    g_variant_builder_add(builder, "{sv}", "CanPlay", g_variant_new_boolean(canPlay));
    g_variant_builder_add(builder, "{sv}", "CanGoNext", g_variant_new_boolean(canGoNext));
    g_variant_builder_add(builder, "{sv}", "CanGoPrevious", g_variant_new_boolean(canGoPrevious));

    GVariant *signal[] = {
            g_variant_new_string(PLAYER_INTERFACE),
            g_variant_builder_end(builder),
            g_variant_new_strv(NULL, 0)
    };

    g_dbus_connection_emit_signal(globalConnection, NULL, OBJECT_NAME, PROPERTIES_INTERFACE, "PropertiesChanged",
                                  g_variant_new_tuple(signal, 3), NULL);

    g_variant_builder_unref(builder);
    pthread_mutex_unlock(&sentMutex);
}

void emitCanGoChanged(struct MprisData *userData) {
    sendCanGo(userData, FALSE);
}

static gboolean updateTrackInfo(gpointer data) {
    // Before the values are read, so that a change after that schedules the next update
    g_atomic_int_set(&updateScheduled, 0);
    sendMetadata(CURRENT_TRACK, data, TRUE);
    sendCanGo(data, TRUE);
    return FALSE;
}

void scheduleTrackInfoUpdate(struct MprisData *userData) {
    if (!g_atomic_int_compare_and_exchange(&updateScheduled, 0, 1)) {
        return;
    }
    GSource *source = g_timeout_source_new(TRACK_INFO_UPDATE_DELAY_MS);
    g_source_set_callback(source, updateTrackInfo, userData, NULL);
    g_source_attach(source, serverContext);
    g_source_unref(source);
}

void emitPlaybackStatusChanged(int status, struct MprisData *userData) {
    if (!isConnected("PlaybackStatus")) {
        return;
    }
    GVariantBuilder *builder = g_variant_builder_new(G_VARIANT_TYPE_ARRAY);
    DB_functions_t *deadbeef = ((struct MprisData *)userData)->deadbeef;

    switch (status) {
        case OUTPUT_STATE_PLAYING:
            g_variant_builder_add(builder, "{sv}", "PlaybackStatus", g_variant_new_string("Playing"));
            break;
        case OUTPUT_STATE_PAUSED:
            g_variant_builder_add(builder, "{sv}", "PlaybackStatus", g_variant_new_string("Paused"));
            break;
        case OUTPUT_STATE_STOPPED:
        default:
            g_variant_builder_add(builder, "{sv}", "PlaybackStatus", g_variant_new_string("Stopped"));
            break;
    }

    g_variant_builder_add(builder, "{sv}", "CanSeek", g_variant_new_boolean(deadbeef_can_seek(deadbeef)));


    GVariant *signal[] = {
        g_variant_new_string(PLAYER_INTERFACE),
        g_variant_builder_end(builder),
        g_variant_new_strv(NULL, 0)
    };

    g_dbus_connection_emit_signal(globalConnection, NULL, OBJECT_NAME, PROPERTIES_INTERFACE, "PropertiesChanged",
                                  g_variant_new_tuple(signal, 3), NULL);

    g_variant_builder_unref(builder);
}

void emitLoopStatusChanged(int status) {
    if (!isConnected("LoopStatus")) {
        return;
    }
    GVariantBuilder *builder = g_variant_builder_new(G_VARIANT_TYPE_ARRAY);

    switch (status) {
    case PLAYBACK_MODE_NOLOOP:
        g_variant_builder_add(builder, "{sv}", "LoopStatus", g_variant_new_string("None"));
        break;
    case PLAYBACK_MODE_LOOP_ALL:
        g_variant_builder_add(builder, "{sv}", "LoopStatus", g_variant_new_string("Playlist"));
        break;
    case PLAYBACK_MODE_LOOP_SINGLE:
        g_variant_builder_add(builder, "{sv}", "LoopStatus", g_variant_new_string("Track"));
        break;
    default:
        g_variant_builder_add(builder, "{sv}", "LoopStatus", g_variant_new_string("None"));
        break;
    }
    GVariant *signal[] = {
        g_variant_new_string(PLAYER_INTERFACE),
        g_variant_builder_end(builder),
        g_variant_new_strv(NULL, 0)
    };

    g_dbus_connection_emit_signal(globalConnection, NULL, OBJECT_NAME, PROPERTIES_INTERFACE, "PropertiesChanged",
                                  g_variant_new_tuple(signal, 3), NULL);

    g_variant_builder_unref(builder);
}

void emitShuffleStatusChanged(int status) {
    if (!isConnected("Shuffle")) {
        return;
    }
    GVariantBuilder *builder = g_variant_builder_new(G_VARIANT_TYPE_ARRAY);

    g_variant_builder_add(builder, "{sv}", "Shuffle", g_variant_new_boolean(status != PLAYBACK_ORDER_LINEAR));
    GVariant *signal[] = {
        g_variant_new_string(PLAYER_INTERFACE),
        g_variant_builder_end(builder),
        g_variant_new_strv(NULL, 0)
    };

    g_dbus_connection_emit_signal(globalConnection, NULL, OBJECT_NAME, PROPERTIES_INTERFACE, "PropertiesChanged",
                                  g_variant_new_tuple(signal, 3), NULL);

    g_variant_builder_unref(builder);
}

static void onBusAcquiredHandler(GDBusConnection *connection, const char *name, void *userData) {
    g_atomic_pointer_set(&globalConnection, connection);
    trace("Bus accquired\n");
}

static void onNameAcquiredHandler(GDBusConnection *connection, const char *name, void *userData) {
    trace("name accquired: %s\n", name);
    GDBusInterfaceInfo **interfaces = ((struct MprisData*)userData)->gdbusNodeInfo->interfaces;

    trace("Registering" OBJECT_NAME "object...\n");
    g_dbus_connection_register_object(connection, OBJECT_NAME, interfaces[0], &rootInterfaceVTable, userData, NULL,
                                      NULL);

    g_dbus_connection_register_object(connection, OBJECT_NAME, interfaces[1], &playerInterfaceVTable, userData, NULL,
                                      NULL);
}

static void onConnotConnectToBus(GDBusConnection *connection, const char *name, void *user_data){
    trace("cannot connect to bus\n");
}

void prepareServer(void) {
    serverContext = g_main_context_new();
    loop = g_main_loop_new(serverContext, FALSE);
}

void* startServer(void *data) {
    int ownerId;
    struct MprisData *mprisData = data;

    g_main_context_push_thread_default(serverContext);

    mprisData->gdbusNodeInfo = g_dbus_node_info_new_for_xml(xmlForNode, NULL);

    ownerId = g_bus_own_name(G_BUS_TYPE_SESSION, BUS_NAME, G_BUS_NAME_OWNER_FLAGS_REPLACE,
                             onBusAcquiredHandler, onNameAcquiredHandler, onConnotConnectToBus,
                             (void *)mprisData, NULL);

    g_main_loop_run(loop);

    g_bus_unown_name(ownerId);
    g_dbus_node_info_unref(mprisData->gdbusNodeInfo);

    freeTfBytecode(mprisData->deadbeef);

    g_main_context_pop_thread_default(serverContext);

    return 0;
}

static gboolean quitLoop(gpointer data) {
    g_main_loop_quit(loop);
    return FALSE;
}

void stopServer(void) {
    trace("Stopping...\n");
    // g_main_loop_quit does nothing when the loop does not run yet: quit from inside the loop
    GSource *source = g_idle_source_new();
    g_source_set_priority(source, G_PRIORITY_HIGH);
    g_source_set_callback(source, quitLoop, NULL, NULL);
    g_source_attach(source, serverContext);
    g_source_unref(source);
}

void freeServer(void) {
    g_main_loop_unref(loop);
    loop = NULL;
    g_main_context_unref(serverContext);
    serverContext = NULL;

    if (sentMetadata != NULL) {
        g_variant_unref(sentMetadata);
        sentMetadata = NULL;
    }
    sentCanGo = -1;
    updateScheduled = 0;
}
