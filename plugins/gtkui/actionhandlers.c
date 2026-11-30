/*
    gtkui hotkey handlers
    Copyright (C) 2009-2013 Oleksiy Yakovenko and other contributors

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
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gio/gio.h>
#include <gtk/gtk.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <deadbeef/deadbeef.h>
#include "../../gettext.h"
#include "../../shared/deletefromdisk.h"
#include "callbacks.h"
#include "playlist/ddblistview.h"
#include "gtkui.h"
#include "gtkui_api.h"
#include "gtkui_deletefromdisk.h"
#include "interface.h"
#include "prefwin/prefwin.h"
#include "progress.h"
#include "search.h"
#include "support.h"
#include "trkproperties.h"
#include "wingeom.h"
#include "undostack.h"
#include "medialib/medialibmanager.h"

// disable custom title function, until we have new title formatting (0.7)
#define DISABLE_CUSTOM_TITLE

extern GtkWidget *mainwin;
extern DB_functions_t *deadbeef;
extern ddb_gtkui_t plugin;
#define trace(...) { deadbeef->log_detailed (&plugin.gui.plugin, 0, __VA_ARGS__); }

gboolean
action_open_files_handler_cb (void *userdata) {
    GSList *lst = show_file_chooser(_("Open file(s)..."), GTKUI_FILECHOOSER_OPENFILE, TRUE);
    if (lst) {
        gtkui_open_files (lst);
    }
    return FALSE;
}

int
action_open_files_handler (struct DB_plugin_action_s *action, ddb_action_context_t ctx) {
    gdk_threads_add_idle (action_open_files_handler_cb, NULL);
    return 0;
}

gboolean
action_add_files_handler_cb (void *user_data) {
    GSList *lst = show_file_chooser(_("Add file(s) to playlist..."), GTKUI_FILECHOOSER_OPENFILE, TRUE);
    if (lst) {
        gtkui_add_files (lst);
    }
    return FALSE;
}

int
action_add_files_handler (struct DB_plugin_action_s *action, ddb_action_context_t ctx) {
    gdk_threads_add_idle (action_add_files_handler_cb, NULL);
    return 0;
}

gboolean
action_add_folders_handler_cb (void *user_data) {
    GSList *lst = show_file_chooser(_("Add folder(s) to playlist..."), GTKUI_FILECHOOSER_OPENFOLDER, TRUE);
    if (lst) {
        gtkui_add_dirs (lst);
    }
    return FALSE;
}

int
action_add_folders_handler (struct DB_plugin_action_s *action, ddb_action_context_t ctx) {
    gdk_threads_add_idle (action_add_folders_handler_cb, NULL);
    return 0;
}

gboolean
action_quit_handler_cb (void *user_data) {
    gtkui_quit ();
    return FALSE;
}

int
action_quit_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_quit_handler_cb, NULL);
    return 0;
}

gboolean
action_deselect_all_handler_cb (void *user_data) {
    deadbeef->pl_lock ();
    DB_playItem_t *it = deadbeef->pl_get_first (PL_MAIN);
    while (it) {
        if (deadbeef->pl_is_selected (it)) {
            deadbeef->pl_set_selected (it, 0);
        }
        DB_playItem_t *next = deadbeef->pl_get_next (it, PL_MAIN);
        deadbeef->pl_item_unref (it);
        it = next;
    }
    deadbeef->pl_unlock ();
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_SELECTION, 0);
    return FALSE;
}

int
action_deselect_all_handler (struct DB_plugin_action_s *action, ddb_action_context_t ctx) {
    g_idle_add (action_deselect_all_handler_cb, NULL);
    return 0;
}

gboolean
action_select_all_handler_cb (void *user_data) {
    deadbeef->pl_select_all ();
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_SELECTION, 0);
    return FALSE;
}

int
action_select_all_handler (struct DB_plugin_action_s *action, ddb_action_context_t ctx) {
    g_idle_add (action_select_all_handler_cb, NULL);
    return 0;
}

gboolean
action_new_playlist_handler_cb (void *user_data) {
    int pl = gtkui_add_new_playlist ();
    if (pl != -1) {
        deadbeef->plt_set_curr_idx (pl);
    }
    return FALSE;
}

int
action_new_playlist_handler (struct DB_plugin_action_s *action, ddb_action_context_t ctx) {
    gdk_threads_add_idle (action_new_playlist_handler_cb, NULL);
    return 0;
}

int
action_remove_current_playlist_handler (struct DB_plugin_action_s *action, ddb_action_context_t ctx) {
    int idx = deadbeef->plt_get_curr_idx ();
    if (idx != -1) {
        gtkui_remove_playlist_at_index (idx);
    }
    return 0;
}

int
action_rename_current_playlist_handler (struct DB_plugin_action_s *action, ddb_action_context_t ctx) {
    int idx = deadbeef->plt_get_curr_idx ();
    if (idx != -1) {
        gtkui_rename_playlist_at_index(idx);
    }
    return 0;
}

gboolean
action_toggle_mainwin_handler_cb (void *user_data) {
    mainwin_toggle_visible ();
    return FALSE;
}

int
action_toggle_mainwin_handler (struct DB_plugin_action_s *action, ddb_action_context_t ctx) {
    g_idle_add (action_toggle_mainwin_handler_cb, NULL);
    return 0;
}

gboolean
action_show_mainwin_handler_cb (void *user_data) {
    int iconified = gdk_window_get_state(gtk_widget_get_window(mainwin)) & GDK_WINDOW_STATE_ICONIFIED;
    if (!(gtk_widget_get_visible (mainwin) && !iconified)) {
        wingeom_restore (mainwin, "mainwin", 40, 40, 500, 300, 0);
        if (iconified) {
            gtk_window_deiconify (GTK_WINDOW(mainwin));
        }
        else {
            gtk_window_present (GTK_WINDOW (mainwin));
        }
    }
    return FALSE;
}

int
action_show_mainwin_handler (struct DB_plugin_action_s *action, ddb_action_context_t ctx) {
    g_idle_add (action_show_mainwin_handler_cb, NULL);
    return 0;
}

gboolean
action_hide_mainwin_handler_cb (void *user_data) {
    int iconified = gdk_window_get_state(gtk_widget_get_window(mainwin)) & GDK_WINDOW_STATE_ICONIFIED;
    if (gtk_widget_get_visible (mainwin) && !iconified) {
        gtk_widget_hide (mainwin);
    }
    return FALSE;
}

int
action_hide_mainwin_handler (struct DB_plugin_action_s *action, ddb_action_context_t ctx) {
    g_idle_add (action_hide_mainwin_handler_cb, NULL);
    return 0;
}

// FIXME: this functionality was supposed to be enabled in 0.7.0, but was forgotten
#ifndef DISABLE_CUSTOM_TITLE
static void
on_toggle_set_custom_title (GtkToggleButton *togglebutton, gpointer user_data) {
    gboolean active = gtk_toggle_button_get_active (togglebutton);
    deadbeef->conf_set_int ("gtkui.location_set_custom_title", active);

    GtkWidget *ct = lookup_widget (GTK_WIDGET (user_data), "custom_title");
    gtk_widget_set_sensitive (ct, active);

    deadbeef->conf_save ();
}
#endif

gboolean
action_add_location_handler_cb (void *user_data) {
    GtkWidget *dlg = create_addlocationdlg ();

    GtkWidget *sct = lookup_widget (dlg, "set_custom_title");
    GtkWidget *ct = lookup_widget (dlg, "custom_title");

#ifndef DISABLE_CUSTOM_TITLE
    if (deadbeef->conf_get_int ("gtkui.location_set_custom_title", 0)) {
        gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (sct), TRUE);
        gtk_widget_set_sensitive (ct, TRUE);
    }
    else
#endif
    {
        gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (sct), FALSE);
        gtk_widget_set_sensitive (ct, FALSE);
    }

#ifndef DISABLE_CUSTOM_TITLE
    g_signal_connect ((gpointer) sct, "toggled",
            G_CALLBACK (on_toggle_set_custom_title),
            dlg);
#endif

    gtk_dialog_set_default_response (GTK_DIALOG (dlg), GTK_RESPONSE_OK);
    gtk_window_set_transient_for (GTK_WINDOW (dlg), GTK_WINDOW (mainwin));
    int res = gtk_dialog_run (GTK_DIALOG (dlg));
    if (res == GTK_RESPONSE_OK) {
        GtkEntry *entry = GTK_ENTRY (lookup_widget (dlg, "addlocation_entry"));
        if (entry) {
            const char *text = gtk_entry_get_text (entry);
            if (text) {
                char *text_copy = strdup(text);
                char *trimmed_text = gtkui_trim_whitespace(text_copy, strlen(text_copy));

                const char *custom_title = NULL;
#ifndef DISABLE_CUSTOM_TITLE
                if (deadbeef->conf_get_int ("gtkui.location_set_custom_title", 0)) {
                    custom_title = gtk_entry_get_text (GTK_ENTRY (ct));
                }
#endif
                gtkui_add_location(trimmed_text, custom_title);

                free (text_copy);
            }
        }
    }
    gtk_widget_destroy (dlg);
    return FALSE;
}

int
action_add_location_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    gdk_threads_add_idle (action_add_location_handler_cb, NULL);
    return 0;
}

static GtkWidget *helpwindow;

gboolean
action_show_help_handler_cb (void *user_data) {
    char fname[PATH_MAX];
    snprintf (fname, sizeof (fname), "%s/%s", deadbeef->get_system_dir(DDB_SYS_DIR_DOC), _("help.txt"));
    gtkui_show_info_window (fname, _("Help"), &helpwindow);
    return FALSE;
}

int
action_show_help_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    gdk_threads_add_idle (action_show_help_handler_cb, NULL);
    return 0;
}

int
action_remove_from_playlist_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    if (ctx == DDB_ACTION_CTX_SELECTION) {
        ddb_playlist_t *plt = deadbeef->plt_get_curr ();
        if (plt) {
            int cursor = deadbeef->plt_delete_selected (plt);
            if (cursor != -1) {
                DB_playItem_t *it = deadbeef->plt_get_item_for_idx (plt, cursor, PL_MAIN);
                if (it) {
                    deadbeef->pl_set_selected (it, 1);
                    deadbeef->pl_item_unref (it);
                }
            }
            deadbeef->plt_save_config (plt);
            deadbeef->plt_unref (plt);
            deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
        }
    }
    else if (ctx == DDB_ACTION_CTX_PLAYLIST) {
        ddb_playlist_t *plt_curr = deadbeef->plt_get_curr ();
        ddb_playlist_t *plt = deadbeef->action_get_playlist ();
        deadbeef->plt_clear (plt);
        deadbeef->plt_save_config (plt);
        if (plt == plt_curr) {
            deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
        }
        deadbeef->plt_unref (plt);
        deadbeef->plt_unref (plt_curr);
    }
    else if (ctx == DDB_ACTION_CTX_NOWPLAYING) {
        DB_playItem_t *it = deadbeef->streamer_get_playing_track_safe ();
        if (it) {
            deadbeef->pl_lock ();
            ddb_playlist_t *plt = deadbeef->plt_get_curr ();
            if (plt) {
                int idx = deadbeef->plt_get_item_idx (plt, it, PL_MAIN);
                if (idx != -1) {
                    deadbeef->plt_remove_item (plt, it);
                    deadbeef->plt_save_config (plt);
                    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
                }
                deadbeef->plt_unref (plt);
            }
            deadbeef->pl_unlock ();
            deadbeef->pl_item_unref (it);
        }
    }
    return 0;
}


static ddbDeleteFromDiskController_t _deleteCtl;

static void
_deleteCompleted (ddbDeleteFromDiskController_t ctl, int cancelled) {
    ddbDeleteFromDiskControllerFree(ctl);
    _deleteCtl = NULL;
}

gboolean
action_delete_from_disk_handler_cb (void *data) {
    if (_deleteCtl) {
        return FALSE;
    }

    ddbDeleteFromDiskControllerDelegate_t delegate = {
        .warningMessageForCtx = gtkui_warning_message_for_ctx,
        .deleteFile = gtkui_delete_file,
        .completed = _deleteCompleted,
    };

    ddb_playlist_t *plt = deadbeef->plt_get_curr ();
    if (!plt) {
        return FALSE;
    }

    ddb_action_context_t ctx = (int)(intptr_t)data;

    _deleteCtl = ddbDeleteFromDiskControllerInitWithPlaylist(ddbDeleteFromDiskControllerAlloc(), plt, ctx);

    ddbDeleteFromDiskControllerSetShouldSkipDeletedTracks(_deleteCtl, deadbeef->conf_get_int ("gtkui.skip_deleted_songs", 0));

    ddbDeleteFromDiskControllerRunWithDelegate(_deleteCtl, delegate);

    deadbeef->plt_unref (plt);

    return FALSE;
}
int
action_delete_from_disk_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    gdk_threads_add_idle (action_delete_from_disk_handler_cb, (void *)(intptr_t)ctx);
    return 0;
}

typedef struct {
    ddb_action_context_t ctx;
    ddb_playlist_t *plt;
} trkproperties_action_ctx_t;

gboolean
action_show_track_properties_handler_cb (void *data) {
    trkproperties_action_ctx_t *ctx = data;
    show_track_properties_dlg (ctx->ctx, ctx->plt);
    deadbeef->plt_unref (ctx->plt);
    free (data);
    return FALSE;
}

int
action_show_track_properties_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    trkproperties_action_ctx_t *data = calloc (1, sizeof (trkproperties_action_ctx_t));
    data->ctx = ctx;
    data->plt = deadbeef->action_get_playlist ();
    gdk_threads_add_idle (action_show_track_properties_handler_cb, data);
    return 0;
}

gboolean
action_find_handler_cb (void *data) {
    search_start ();
    return FALSE;
}

int
action_find_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    gdk_threads_add_idle (action_find_handler_cb, NULL);
    return 0;
}

gboolean
action_scroll_follows_playback_handler_cb (void *data) {
    int val = 1 - deadbeef->conf_get_int ("playlist.scroll.followplayback", 1);
    deadbeef->conf_set_int ("playlist.scroll.followplayback", val);
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "scroll_follows_playback")), val);
    return FALSE;
}

int
action_scroll_follows_playback_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_scroll_follows_playback_handler_cb, NULL);
    return 0;
}

gboolean
action_cursor_follows_playback_handler_cb (void *data) {
    int val = 1 - deadbeef->conf_get_int ("playlist.scroll.cursorfollowplayback", 1);
    deadbeef->conf_set_int ("playlist.scroll.cursorfollowplayback", val);
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "cursor_follows_playback")), val);
    return FALSE;
}

int
action_cursor_follows_playback_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_cursor_follows_playback_handler_cb, NULL);
    return 0;
}

// Returns the file's name without its extension ("Road Trip.m3u8" -> "Road Trip"); free with g_free
static char *
playlist_title_from_file (const char *fname) {
    char *title = g_path_get_basename (fname);
    char *ext = strrchr (title, '.');
    if (ext && ext != title) {
        *ext = 0;
    }
    return title;
}

// The file a playlist tab was loaded from or last saved to, which Save Playlist writes back to
#define PLAYLIST_FILE_META "gui.playlist_file"
// A fingerprint of the track list the file holds, taken when the tab was loaded or saved. Comparing it with the
// tab's current tracks tells whether there are unsaved changes, and an undo that restores the tracks makes them match.
#define PLAYLIST_FILE_FINGERPRINT_META "gui.playlist_file_fingerprint"

// Call with pl_lock held
static void
delete_playlist_meta (ddb_playlist_t *plt, const char *key) {
    for (DB_metaInfo_t *m = deadbeef->plt_get_metadata_head (plt); m; m = m->next) {
        if (!strcasecmp (m->key, key)) {
            deadbeef->plt_delete_metadata (plt, m);
            break;
        }
    }
}

// FNV-1a
static uint64_t
fingerprint_add (uint64_t hash, const void *data, size_t size) {
    const uint8_t *bytes = data;
    for (size_t i = 0; i < size; i++) {
        hash ^= bytes[i];
        hash *= 0x100000001b3ULL;
    }
    return hash;
}

// Fingerprints which tracks the playlist has and in what order. A track is its file plus its sample range, which
// tells apart the tracks of a CUE sheet or a multi-track file. Writes 16 hex digits and a terminating 0 to out.
// Call with pl_lock held.
static void
playlist_fingerprint_locked (ddb_playlist_t *plt, char out[17]) {
    uint64_t hash = 0xcbf29ce484222325ULL;
    ddb_playItem_t *it = deadbeef->plt_get_first (plt, PL_MAIN);
    while (it) {
        const char *uri = deadbeef->pl_find_meta (it, ":URI");
        if (uri) {
            hash = fingerprint_add (hash, uri, strlen (uri));
        }
        int64_t range[2] = { deadbeef->pl_item_get_startsample (it), deadbeef->pl_item_get_endsample (it) };
        hash = fingerprint_add (hash, range, sizeof (range));
        ddb_playItem_t *next = deadbeef->pl_get_next (it, PL_MAIN);
        deadbeef->pl_item_unref (it);
        it = next;
    }
    snprintf (out, 17, "%016llx", (unsigned long long)hash);
}

// Returns a copy of the tab's file path (free with free), or NULL if it has none
static char *
playlist_file_get (ddb_playlist_t *plt) {
    deadbeef->pl_lock ();
    const char *path = deadbeef->plt_find_meta (plt, PLAYLIST_FILE_META);
    char *res = path ? strdup (path) : NULL;
    deadbeef->pl_unlock ();
    return res;
}

static int
playlist_has_file (ddb_playlist_t *plt) {
    deadbeef->pl_lock ();
    int res = deadbeef->plt_find_meta (plt, PLAYLIST_FILE_META) != NULL;
    deadbeef->pl_unlock ();
    return res;
}

// Points the tab at fname, or at no file when fname is NULL, and counts its current tracks as saved
static void
playlist_file_set (ddb_playlist_t *plt, const char *fname) {
    deadbeef->pl_lock ();
    if (fname) {
        char fingerprint[17];
        playlist_fingerprint_locked (plt, fingerprint);
        deadbeef->plt_replace_meta (plt, PLAYLIST_FILE_META, fname);
        deadbeef->plt_replace_meta (plt, PLAYLIST_FILE_FINGERPRINT_META, fingerprint);
    }
    else {
        delete_playlist_meta (plt, PLAYLIST_FILE_META);
        delete_playlist_meta (plt, PLAYLIST_FILE_FINGERPRINT_META);
    }
    deadbeef->pl_unlock ();
}

// Returns 1 if the tab's tracks differ from what was loaded from or saved to its file
static int
playlist_file_is_modified (ddb_playlist_t *plt) {
    deadbeef->pl_lock ();
    const char *saved = deadbeef->plt_find_meta (plt, PLAYLIST_FILE_FINGERPRINT_META);
    char current[17];
    playlist_fingerprint_locked (plt, current);
    int res = !saved || strcmp (saved, current);
    deadbeef->pl_unlock ();
    return res;
}

typedef struct {
    char *fname;
    ddb_playlist_t *plt;
    int set_title;
} load_playlist_info_t;

static void
load_playlist_thread (void *data) {
    load_playlist_info_t *info = data;
    ddb_playlist_t *plt = info->plt;
    if (!deadbeef->plt_add_files_begin (plt, 0)) {
        deadbeef->plt_clear (plt);
        int abort = 0;
        ddb_playItem_t *last = deadbeef->plt_load2 (0, plt, NULL, info->fname, &abort, NULL, NULL);
        if (last && info->set_title) {
            char *title = playlist_title_from_file (info->fname);
            deadbeef->plt_set_title (plt, title);
            g_free (title);
        }
        // may sort the playlist, so the contents only match the file after it
        deadbeef->plt_add_files_end (plt, 0);
        // The old contents are gone, so a failed load must not leave Save pointing at the old file
        playlist_file_set (plt, last ? info->fname : NULL);
        deadbeef->plt_save_config (plt);
    }
    deadbeef->plt_unref (plt);
    g_free (info->fname);
    free (info);
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
}

// Returns the index of the tab whose file is fname, or -1
static int
find_playlist_with_file (const char *fname) {
    int res = -1;
    deadbeef->pl_lock ();
    int count = deadbeef->plt_get_count ();
    for (int i = 0; i < count && res == -1; i++) {
        ddb_playlist_t *plt = deadbeef->plt_get_for_idx (i);
        const char *path = deadbeef->plt_find_meta (plt, PLAYLIST_FILE_META);
        if (path && !strcmp (path, fname)) {
            res = i;
        }
        deadbeef->plt_unref (plt);
    }
    deadbeef->pl_unlock ();
    return res;
}

// Opens the playlist file in its own tab. If a tab already has this file, it switches to that tab instead, so two
// tabs never save to the same file. An empty current tab with no file of its own is reused.
static void
load_playlist (const char *fname) {
    int idx = find_playlist_with_file (fname);
    if (idx != -1) {
        deadbeef->plt_set_curr_idx (idx);
        return;
    }

    load_playlist_info_t *info = calloc (1, sizeof (load_playlist_info_t));
    ddb_playlist_t *curr = deadbeef->plt_get_curr ();
    if (curr && !deadbeef->plt_get_item_count (curr, PL_MAIN) && !playlist_has_file (curr)) {
        info->plt = curr;
        // the user may have named this tab already
        info->set_title = deadbeef->conf_get_int ("gtkui.name_playlist_from_folder", 1);
    }
    else {
        if (curr) {
            deadbeef->plt_unref (curr);
        }
        char *title = playlist_title_from_file (fname);
        idx = deadbeef->plt_add2 (deadbeef->plt_get_count (), title);
        g_free (title);
        if (idx == -1) {
            free (info);
            return;
        }
        deadbeef->plt_set_curr_idx (idx);
        info->plt = deadbeef->plt_get_for_idx (idx);
        if (!info->plt) {
            free (info);
            return;
        }
    }
    info->fname = g_strdup (fname);
    uintptr_t tid = deadbeef->thread_start (load_playlist_thread, info);
    deadbeef->thread_detach (tid);
}

gboolean
action_load_playlist_handler_cb (void *data) {
    GSList *lst = show_file_chooser(_("Load Playlist"), GTKUI_FILECHOOSER_LOADPLAYLIST, FALSE);

    if (lst)
    {
        gchar *fname = g_slist_nth_data (lst, 0);
        if (fname) {
            load_playlist (fname);
            g_free (fname);
        }
        g_slist_free(lst);
    }
    return FALSE;
}

int
action_load_playlist_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    gdk_threads_add_idle (action_load_playlist_handler_cb, NULL);
    return 0;
}

// Returns 1 if fname's extension selects the DeaDBeeF format, which plt_save uses unless a playlist plugin claims it
static int
is_dbpl_file (const char *fname) {
    const char *ext = strrchr (fname, '.');
    if (!ext) {
        return 1;
    }
    DB_playlist_t **plug = deadbeef->plug_get_playlist_list ();
    for (int i = 0; plug[i]; i++) {
        if (plug[i]->extensions && plug[i]->load && plug[i]->save) {
            for (int e = 0; plug[i]->extensions[e]; e++) {
                if (!strcasecmp (plug[i]->extensions[e], ext + 1)) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

static int
count_subtracks (ddb_playlist_t *plt) {
    int count = 0;
    deadbeef->pl_lock ();
    ddb_playItem_t *it = deadbeef->plt_get_first (plt, PL_MAIN);
    while (it) {
        if (deadbeef->pl_get_item_flags (it) & DDB_IS_SUBTRACK) {
            count++;
        }
        ddb_playItem_t *next = deadbeef->pl_get_next (it, PL_MAIN);
        deadbeef->pl_item_unref (it);
        it = next;
    }
    deadbeef->pl_unlock ();
    return count;
}

// The m3u and pls writers skip tracks that are part of a CUE sheet or a multi-track file.
// Returns 1 if saving can go ahead: nothing would be lost, or the user agreed to leave those tracks out.
static int
confirm_playlist_format (ddb_playlist_t *plt, const char *fname) {
    if (is_dbpl_file (fname)) {
        return 1;
    }
    int count = count_subtracks (plt);
    if (!count) {
        return 1;
    }

    char *name = g_path_get_basename (fname);
    GtkWidget *dlg = gtk_message_dialog_new (GTK_WINDOW (mainwin), GTK_DIALOG_MODAL, GTK_MESSAGE_WARNING,
                                             GTK_BUTTONS_NONE, _("Some tracks can't be saved to \"%s\""), name);
    g_free (name);
    gtk_message_dialog_format_secondary_text (
        GTK_MESSAGE_DIALOG (dlg),
        _("%d track(s) in this playlist come from CUE sheets or files with several tracks. This playlist format "
          "can't store them, so they will be left out. To keep them, save the playlist as .dbpl instead."),
        count);
    gtk_window_set_title (GTK_WINDOW (dlg), _("Warning"));
    gtk_dialog_add_button (GTK_DIALOG (dlg), _("Cancel"), GTK_RESPONSE_NO);
    gtk_dialog_add_button (GTK_DIALOG (dlg), _("Save Anyway"), GTK_RESPONSE_YES);
    int response = gtk_dialog_run (GTK_DIALOG (dlg));
    gtk_widget_destroy (dlg);
    return response == GTK_RESPONSE_YES;
}

// Writes the playlist to fname and makes it the tab's file. Shows an error message on failure.
// Returns 0 on success, -1 if it failed or the user cancelled.
static int
save_playlist_to_file (ddb_playlist_t *plt, const char *fname) {
    if (!confirm_playlist_format (plt, fname)) {
        return -1;
    }
    if (deadbeef->plt_save (plt, NULL, NULL, fname, NULL, NULL, NULL) < 0) {
        GtkWidget *dlg = gtk_message_dialog_new (GTK_WINDOW (mainwin), GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR,
                                                 GTK_BUTTONS_OK, _("Failed to save the playlist"));
        gtk_message_dialog_format_secondary_text (GTK_MESSAGE_DIALOG (dlg), _("Couldn't write to %s"), fname);
        gtk_window_set_title (GTK_WINDOW (dlg), _("Error"));
        gtk_dialog_run (GTK_DIALOG (dlg));
        gtk_widget_destroy (dlg);
        return -1;
    }
    playlist_file_set (plt, fname);
    // plt_save marks the playlist as saved, which would skip it at exit; store it now to keep the file path
    deadbeef->plt_save_config (plt);
    return 0;
}

// Asks where to save, suggesting the tab's file, or "<tab name>.dbpl" in the last playlist folder.
// Returns 0 on success, -1 if it failed or the user cancelled.
static int
save_playlist_with_dialog (ddb_playlist_t *plt) {
    char *path = playlist_file_get (plt);
    gchar *folder = NULL;
    gchar *name = NULL;
    if (path) {
        folder = g_path_get_dirname (path);
        name = g_path_get_basename (path);
        free (path);
    }
    else {
        char title[1000];
        deadbeef->plt_get_title (plt, title, sizeof (title));
        // a tab name can contain characters that aren't allowed in file names
        g_strdelimit (title, "/\\:*?\"<>|", '_');
        name = g_strdup_printf ("%s.dbpl", *title ? title : "untitled");
    }

    gchar *fname = show_save_playlist_chooser (_("Save Playlist As"), folder, name);
    int res = -1;
    if (fname) {
        res = save_playlist_to_file (plt, fname);
        g_free (fname);
    }
    g_free (folder);
    g_free (name);
    return res;
}

int
gtkui_confirm_close_playlist (ddb_playlist_t *plt) {
    char *fname = playlist_file_get (plt);
    // nothing to lose: the file has the same tracks, or the tab is empty
    if (fname ? !playlist_file_is_modified (plt) : !deadbeef->plt_get_item_count (plt, PL_MAIN)) {
        free (fname);
        return 0;
    }

    char title[500];
    deadbeef->plt_get_title (plt, title, sizeof (title));
    GtkWidget *dlg;
    if (fname) {
        dlg = gtk_message_dialog_new (GTK_WINDOW (mainwin), GTK_DIALOG_MODAL, GTK_MESSAGE_WARNING, GTK_BUTTONS_NONE,
                                      _("Save changes to the playlist \"%s\" before closing?"), title);
        gtk_message_dialog_format_secondary_text (GTK_MESSAGE_DIALOG (dlg),
                                                  _("If you don't save, your changes to %s will be lost."), fname);
    }
    else {
        dlg = gtk_message_dialog_new (GTK_WINDOW (mainwin), GTK_DIALOG_MODAL, GTK_MESSAGE_WARNING, GTK_BUTTONS_NONE,
                                      _("Save the playlist \"%s\" before closing?"), title);
        gtk_message_dialog_format_secondary_text (
            GTK_MESSAGE_DIALOG (dlg),
            _("This playlist hasn't been saved to a file. If you don't save it, its tracks will be lost."));
    }
    gtk_window_set_title (GTK_WINDOW (dlg), _("Warning"));
    gtk_dialog_add_button (GTK_DIALOG (dlg), _("Close Without Saving"), GTK_RESPONSE_NO);
    gtk_dialog_add_button (GTK_DIALOG (dlg), _("Cancel"), GTK_RESPONSE_CANCEL);
    gtk_dialog_add_button (GTK_DIALOG (dlg), fname ? _("Save") : _("Save As..."), GTK_RESPONSE_YES);
    gtk_dialog_set_default_response (GTK_DIALOG (dlg), GTK_RESPONSE_YES);
#if GTK_CHECK_VERSION(3,0,0)
    GtkWidget *btn = gtk_dialog_get_widget_for_response (GTK_DIALOG (dlg), GTK_RESPONSE_NO);
    gtk_style_context_add_class (gtk_widget_get_style_context (btn), "destructive-action");
#endif
    int response = gtk_dialog_run (GTK_DIALOG (dlg));
    gtk_widget_destroy (dlg);

    // the tab stays open if the user cancels, or the save fails or is cancelled
    int res = -1;
    if (response == GTK_RESPONSE_NO) {
        res = 0;
    }
    else if (response == GTK_RESPONSE_YES) {
        res = fname ? save_playlist_to_file (plt, fname) : save_playlist_with_dialog (plt);
    }
    free (fname);
    return res;
}

gboolean
action_save_playlist_handler_cb (void *data) {
    ddb_playlist_t *plt = deadbeef->plt_get_curr ();
    if (!plt) {
        return FALSE;
    }
    char *fname = playlist_file_get (plt);
    if (fname) {
        save_playlist_to_file (plt, fname);
        free (fname);
    }
    else {
        save_playlist_with_dialog (plt);
    }
    deadbeef->plt_unref (plt);
    return FALSE;
}

int
action_save_playlist_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    gdk_threads_add_idle (action_save_playlist_handler_cb, NULL);
    return 0;
}

gboolean
action_save_playlist_as_handler_cb (void *data) {
    ddb_playlist_t *plt = deadbeef->plt_get_curr ();
    if (!plt) {
        return FALSE;
    }
    save_playlist_with_dialog (plt);
    deadbeef->plt_unref (plt);
    return FALSE;
}

int
action_save_playlist_as_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    gdk_threads_add_idle (action_save_playlist_as_handler_cb, NULL);
    return 0;
}

gboolean
action_toggle_menu_handler_cb (void *data) {
    GtkWidget *menu = lookup_widget (mainwin, "menubar");
    int val = 1-deadbeef->conf_get_int ("gtkui.show_menu", 1);
    val ? gtk_widget_show (menu) : gtk_widget_hide (menu);
    deadbeef->conf_set_int ("gtkui.show_menu", val);
    return FALSE;
}

int
action_toggle_menu_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_toggle_menu_handler_cb, NULL);
    return 0;
}

gboolean
action_toggle_statusbar_handler_cb (void *data) {
    GtkWidget *sb = lookup_widget (mainwin, "statusbar");
    if (sb) {
        int val = 1 - deadbeef->conf_get_int ("gtkui.statusbar.visible", 1);
        deadbeef->conf_set_int ("gtkui.statusbar.visible", val);
        gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "view_status_bar")), val);
        val ? gtk_widget_show (sb) : gtk_widget_hide (sb);
        deadbeef->conf_save ();
    }
    return FALSE;
}

int
action_toggle_statusbar_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_toggle_statusbar_handler_cb, NULL);
    return 0;
}

gboolean
action_toggle_designmode_handler_cb (void *data) {
    GtkWidget *menuitem = lookup_widget (mainwin, "design_mode1");
    gboolean act = gtk_check_menu_item_get_active (GTK_CHECK_MENU_ITEM (menuitem));
    act = !act;
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (menuitem), act);
    return FALSE;
}

int
action_toggle_designmode_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_toggle_designmode_handler_cb, NULL);
    return 0;
}

gboolean
action_dsp_preferences_handler_cb (void *data) {
    prefwin_run (PREFWIN_TAB_INDEX_DSP);
    return FALSE;
}

int
action_dsp_preferences_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    gdk_threads_add_idle (action_dsp_preferences_handler_cb, NULL);
    return 0;
}


gboolean
action_preferences_handler_cb (void *data) {
    prefwin_run (-1);
    return FALSE;
}

int
action_preferences_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    gdk_threads_add_idle (action_preferences_handler_cb, NULL);
    return 0;
}

gboolean
action_sort_custom_handler_cb (void *data) {
    GtkWidget *dlg = create_sortbydlg ();
    gtk_dialog_set_default_response (GTK_DIALOG (dlg), GTK_RESPONSE_OK);

    GtkComboBox *combo = GTK_COMBO_BOX (lookup_widget (dlg, "sortorder"));
    GtkTextView *sortfmt = GTK_TEXT_VIEW (lookup_widget (dlg, "sortfmt"));
    GtkTextBuffer *sortbuffer = gtk_text_view_get_buffer(sortfmt);

    gtk_combo_box_set_active (combo, deadbeef->conf_get_int ("gtkui.sortby_order", 0));
    deadbeef->conf_lock ();
    const char* fmt = deadbeef->conf_get_str_fast ("gtkui.sortby_fmt_v2", "");
    gtk_text_buffer_set_text (sortbuffer, fmt, (gint)strlen(fmt));
    deadbeef->conf_unlock ();

    int r = gtk_dialog_run (GTK_DIALOG (dlg));

    if (r == GTK_RESPONSE_OK) {
        GtkComboBox *combo = GTK_COMBO_BOX (lookup_widget (dlg, "sortorder"));
        GtkTextView *sortfmt = GTK_TEXT_VIEW (lookup_widget (dlg, "sortfmt"));
        GtkTextBuffer *sortbuffer = gtk_text_view_get_buffer(sortfmt);
        int order = gtk_combo_box_get_active (combo);
        GtkTextIter start, end;
        gtk_text_buffer_get_start_iter(sortbuffer, &start);
        gtk_text_buffer_get_end_iter(sortbuffer, &end);
        char *fmt = gtk_text_buffer_get_text (sortbuffer, &start, &end, FALSE);

        deadbeef->conf_set_int ("gtkui.sortby_order", order);
        deadbeef->conf_set_str ("gtkui.sortby_fmt_v2", fmt);


        ddb_playlist_t *plt = deadbeef->plt_get_curr ();
        deadbeef->plt_sort_v2 (plt, PL_MAIN, -1, fmt, order == 0 ? DDB_SORT_ASCENDING : DDB_SORT_DESCENDING);
        deadbeef->plt_save_config (plt);
        deadbeef->plt_unref (plt);

        free( fmt);

        deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
    }

    gtk_widget_destroy (dlg);
    dlg = NULL;
    return FALSE;
}

int
action_sort_custom_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    gdk_threads_add_idle (action_sort_custom_handler_cb, NULL);
    return 0;
}

int
action_crop_selected_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    deadbeef->pl_crop_selected ();
    deadbeef->pl_save_current ();
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
    return 0;
}

gboolean
action_toggle_eq_handler_cb (void *data) {
    GtkWidget *menuitem = lookup_widget (mainwin, "view_eq");
    gboolean act = gtk_check_menu_item_get_active (GTK_CHECK_MENU_ITEM (menuitem));
    act = !act;
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (menuitem), act);
    return FALSE;
}

int
action_toggle_eq_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_toggle_eq_handler_cb, NULL);
    return 0;
}

gboolean
action_show_eq_handler_cb (void *data) {
    GtkWidget *menuitem = lookup_widget (mainwin, "view_eq");
    gboolean act = gtk_check_menu_item_get_active (GTK_CHECK_MENU_ITEM (menuitem));
    if (!act) {
        gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (menuitem), 1);
    }
    return FALSE;
}

int
action_show_eq_handler(DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_show_eq_handler_cb, NULL);
    return 0;
}

gboolean
action_hide_eq_handler_cb (void *data) {
    GtkWidget *menuitem = lookup_widget (mainwin, "view_eq");
    gboolean act = gtk_check_menu_item_get_active (GTK_CHECK_MENU_ITEM (menuitem));
    if (act) {
        gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (menuitem), 0);
    }
    return FALSE;
}

int
action_hide_eq_handler(DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_hide_eq_handler_cb, NULL);
    return 0;
}

gboolean
action_playback_loop_off_handler_cb (void *data) {
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "loop_disable")), 1);
    return FALSE;
}

int
action_playback_loop_off_handler(DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_playback_loop_off_handler_cb, NULL);
    return 0;
}

gboolean
action_playback_loop_single_handler_cb (void *data) {
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "loop_single")), 1);
    return FALSE;
}

int
action_playback_loop_single_handler(DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_playback_loop_single_handler_cb, NULL);
    return 0;
}

gboolean
action_playback_loop_all_handler_cb (void *data) {
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "loop_all")), 1);
    return FALSE;
}

int
action_playback_loop_all_handler(DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_playback_loop_all_handler_cb, NULL);
    return 0;
}

gboolean
action_playback_order_random_handler_cb (void *data) {
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "order_random")), 1);
    return FALSE;
}

int
action_playback_order_random_handler(DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_playback_order_random_handler_cb, NULL);
    return 0;
}

gboolean
action_playback_order_shuffle_albums_handler_cb (void *data) {
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "order_shuffle_albums")), 1);
    return FALSE;
}

int
action_playback_order_shuffle_albums_handler(DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_playback_order_shuffle_albums_handler_cb, NULL);
    return 0;
}

gboolean
action_playback_order_shuffle_handler_cb (void *data) {
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "order_shuffle")), 1);
    return FALSE;
}

int
action_playback_order_shuffle_handler(DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_playback_order_shuffle_handler_cb, NULL);
    return 0;
}

gboolean
action_playback_order_linear_handler_cb (void *data) {
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "order_linear")), 1);
    return FALSE;
}

int
action_playback_order_linear_handler(DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_playback_order_linear_handler_cb, NULL);
    return 0;
}

gboolean
action_playback_order_cycle_handler_cb (void *data) {
    int shuffle = deadbeef->streamer_get_shuffle ();
    switch (shuffle) {
    case DDB_SHUFFLE_OFF:
        gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "order_shuffle")), 1);
        break;
    case DDB_SHUFFLE_TRACKS:
        gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "order_shuffle_albums")), 1);
        break;
    case DDB_SHUFFLE_ALBUMS:
        gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "order_random")), 1);
        break;
    case DDB_SHUFFLE_RANDOM:
        gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "order_linear")), 1);
        break;
    }
    return FALSE;
}

int
action_playback_order_cycle_handler(DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_playback_order_cycle_handler_cb, NULL);
    return 0;
}

gboolean
action_playback_loop_cycle_handler_cb (void *data) {
    int repeat = deadbeef->streamer_get_repeat ();
    switch (repeat) {
    case DDB_REPEAT_ALL:
        gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "loop_single")), 1);
        break;
    case DDB_REPEAT_SINGLE:
        gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "loop_disable")), 1);
        break;
    case DDB_REPEAT_OFF:
        gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (lookup_widget (mainwin, "loop_all")), 1);
        break;
    }
    return FALSE;
}

int
action_playback_loop_cycle_handler(DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_playback_loop_cycle_handler_cb, NULL);
    return 0;
}

gboolean
action_toggle_logwindow_handler_cb (void *data) {
    gtkui_toggle_log_window();
    return FALSE;
}

int
action_toggle_logwindow_handler(DB_plugin_action_t *act, ddb_action_context_t ctx) {
    g_idle_add (action_toggle_logwindow_handler_cb, NULL);
    return 0;
}

int
action_undo(DB_plugin_action_t *act, ddb_action_context_t ctx) {
    gtkui_undostack_perform_undo();
    return 0;
}

int
action_redo(DB_plugin_action_t *act, ddb_action_context_t ctx) {
    gtkui_undostack_perform_redo();
    return 0;
}

int
action_ml_refresh_handler (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    gtkui_medialib_refresh ();
    return 0;
}
