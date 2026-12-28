/*
    Converter UI for DeaDBeeF Player
    Copyright (C) 2009-2015 Oleksiy Yakovenko and other contributors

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

#include <limits.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <pthread.h>
#include <unistd.h>
#include <deadbeef/deadbeef.h>
#include "../../../shared/commonfolder.h"
#include "../../../shared/failedfiles.h"
#include "../../../shared/platformfile.h"
#include "../../../shared/scriptable/scriptable_dsp.h"
#include "../../../shared/scriptable/scriptable_encoder.h"
#include "../../converter/converter.h"
#include "../dspconfig.h"
#include "../gtkui.h"
#include "../scriptable/gtkScriptableSelectViewController.h"
#include "../support.h"
#include "converterui.h"
#include "converteruicallbacks.h"
#include "converteruiinterface.h"
#include "presetselection.h"

static ddb_converter_t *converter_plugin;

static int converter_active;

// A drop-down list of presets, with the button which edits the list
typedef struct {
    scriptableItem_t *list;
    scriptableModel_t *model;
    gtkScriptableSelectViewController_t *view_controller;
} preset_selector_t;

typedef struct {
    GtkWidget *converter;
    preset_selector_t encoder_selector;
    preset_selector_t dsp_selector;

    DB_playItem_t **convert_items;
    ddb_playlist_t *convert_playlist;

    int convert_items_count;
    // The folder which has all tracks, for preserving the folder structure
    char *common_folder;
    char *outfolder;
    char *outfile;
    int preserve_folder_structure;
    int write_to_source_folder;
    int bypass_same_format;
    int retag_after_copy;
    int output_bps;
    int output_is_float;
    int overwrite_action;
    ddb_encoder_preset_t *encoder_preset;
    ddb_dsp_preset_t *dsp_preset;
    GtkWidget *progress;
    GtkWidget *progress_entry;
    int cancelled;
    ddb_failed_files_t failed_files; // of the worker thread, until it has finished
} converter_ctx_t;

static converter_ctx_t *current_ctx;

static const char *default_format = "[%tracknumber%. ][%artist% - ]%title%";

static void
preset_selector_init (
    preset_selector_t *selector,
    GtkWidget *box,
    scriptableItem_t *list,
    const char *name_key,
    gtkScriptableSelectViewControllerDelegate_t *delegate) {
    selector->list = list;
    selector->model = scriptableModelInit (scriptableModelAlloc (), deadbeef, name_key);
    selector->view_controller = gtkScriptableSelectViewControllerNew ();
    gtkScriptableSelectViewControllerSetScriptable (selector->view_controller, list);
    gtkScriptableSelectViewControllerSetModel (selector->view_controller, selector->model);
    // Only from now on the selection is saved
    gtkScriptableSelectViewControllerSetDelegate (selector->view_controller, delegate, NULL);
    GtkWidget *view = gtkScriptableSelectViewControllerGetView (selector->view_controller);
    gtk_box_pack_start (GTK_BOX (box), view, TRUE, TRUE, 0);
}

// To be called before the window is destroyed, so that nothing is saved while the drop-down list loses its items
static void
preset_selector_stop (preset_selector_t *selector) {
    gtkScriptableSelectViewControllerSetDelegate (selector->view_controller, NULL, NULL);
}

static void
preset_selector_free (preset_selector_t *selector) {
    gtkScriptableSelectViewControllerFree (selector->view_controller);
    scriptableModelFree (selector->model);
    memset (selector, 0, sizeof (preset_selector_t));
}

// NULL if nothing is selected
static scriptableItem_t *
preset_selector_get_selected (preset_selector_t *selector) {
    int index = gtkScriptableSelectViewControllerIndexOfSelectedItem (selector->view_controller);
    return index >= 0 ? scriptableItemChildAtIndex (selector->list, index) : NULL;
}

// The selected encoder, or NULL. To be freed with encoder_preset_free.
static ddb_encoder_preset_t *
get_selected_encoder_preset (converter_ctx_t *conv) {
    scriptableItem_t *item = preset_selector_get_selected (&conv->encoder_selector);
    if (!item) {
        return NULL;
    }
    ddb_encoder_preset_t *preset = converter_plugin->encoder_preset_alloc ();
    if (preset) {
        scriptableEncoderPresetToConverterEncoderPreset (item, preset);
    }
    return preset;
}

// The selected DSP preset, or NULL if it has no plugins. To be freed with dsp_preset_free.
static ddb_dsp_preset_t *
get_selected_dsp_preset (converter_ctx_t *conv) {
    scriptableItem_t *item = preset_selector_get_selected (&conv->dsp_selector);
    ddb_dsp_context_t *chain = item ? scriptableDspConfigToDspChain (item) : NULL;
    if (!chain) {
        return NULL;
    }
    ddb_dsp_preset_t *preset = converter_plugin->dsp_preset_alloc ();
    if (preset) {
        preset->chain = chain;
    }
    else {
        deadbeef->dsp_preset_free (chain);
    }
    return preset;
}

static void
destroy_converter_window (converter_ctx_t *conv) {
    preset_selector_stop (&conv->encoder_selector);
    preset_selector_stop (&conv->dsp_selector);
    gtk_widget_destroy (conv->converter);
    preset_selector_free (&conv->encoder_selector);
    preset_selector_free (&conv->dsp_selector);
}

static void
on_converter_progress_cancel (GtkDialog *dialog, gint response_id, gpointer user_data) {
    converter_ctx_t *ctx = user_data;
    ctx->cancelled = 1;
}

static void
on_converter_realize                 (GtkWidget        *widget,
                                        gpointer         user_data);

typedef struct {
    GtkWidget *entry;
    char *text;
} update_progress_info_t;

static gboolean
update_progress_cb (gpointer ctx) {
    update_progress_info_t *info = ctx;
    gtk_entry_set_text (GTK_ENTRY (info->entry), info->text);
    free (info->text);
    g_object_unref (info->entry);
    free (info);
    return FALSE;
}

static void
report_failed_files (const ddb_failed_files_t *files) {
    if (files->count == 0) {
        return;
    }

    GString *text = g_string_new (NULL);
    for (unsigned i = 0; i < files->name_count; i++) {
        // (a file name isn't always valid UTF-8)
        char *name = g_filename_display_name (files->names[i]);
        g_string_append_printf (text, "%s%s", i > 0 ? "\n" : "", name);
        g_free (name);
    }
    long more = (long)files->count - files->name_count;
    if (more > 0) {
        g_string_append_c (text, '\n');
        g_string_append_printf (text, P_("+ %ld more item", "+ %ld more items", more), more);
    }

    GtkWidget *dlg = gtk_message_dialog_new (GTK_WINDOW (mainwin), GTK_DIALOG_MODAL, GTK_MESSAGE_WARNING, GTK_BUTTONS_OK, P_("%u file couldn't be converted.", "%u files couldn't be converted.", files->count), files->count);
    gtk_message_dialog_format_secondary_text (GTK_MESSAGE_DIALOG (dlg), "%s", text->str);
    g_string_free (text, TRUE);
    gtk_window_set_title (GTK_WINDOW (dlg), _("Converter Warning"));
    g_signal_connect (dlg, "response", G_CALLBACK (gtk_widget_destroy), NULL);
    gtk_widget_show (dlg);
}

// The end of the conversion. The progress dialog uses the context, so it's freed here, after the dialog.
static gboolean
converter_finished_cb (gpointer ctx) {
    converter_ctx_t *conv = ctx;
    // does nothing if the user has closed the dialog
    gtk_widget_destroy (conv->progress);
    g_object_unref (conv->progress_entry);
    g_object_unref (conv->progress);
    report_failed_files (&conv->failed_files);
    ddb_failed_files_clear (&conv->failed_files);
    free (conv);
    return FALSE;
}

// cond_wait of the plugin API can't be used: it locks the mutex itself, so the answer can't be checked before waiting
struct overwrite_prompt_ctx {
    const char *fname; // valid until the answer
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    int answered;
    int result;
};

static gboolean
overwrite_prompt_cb (void *ctx) {
    struct overwrite_prompt_ctx *ctl = ctx;
    GtkWidget *dlg = gtk_message_dialog_new (GTK_WINDOW (mainwin), GTK_DIALOG_MODAL, GTK_MESSAGE_WARNING, GTK_BUTTONS_YES_NO, _("The file already exists. Overwrite?"));
    gtk_window_set_transient_for (GTK_WINDOW (dlg), GTK_WINDOW (mainwin));
    gtk_window_set_title (GTK_WINDOW (dlg), _("Converter Warning"));
    gtk_message_dialog_format_secondary_text (GTK_MESSAGE_DIALOG (dlg), "%s", ctl->fname);

    int response = gtk_dialog_run (GTK_DIALOG (dlg));
    gtk_widget_destroy (dlg);
    pthread_mutex_lock (&ctl->mutex);
    ctl->result = response == GTK_RESPONSE_YES ? 1 : 0;
    ctl->answered = 1;
    pthread_cond_signal (&ctl->cond);
    pthread_mutex_unlock (&ctl->mutex);
    return FALSE;
}

static gboolean
overwrite_prompt_free_cb (void *ctx) {
    struct overwrite_prompt_ctx *ctl = ctx;
    pthread_cond_destroy (&ctl->cond);
    pthread_mutex_destroy (&ctl->mutex);
    free (ctl);
    return FALSE;
}

static int
overwrite_prompt (const char *outpath) {
    struct overwrite_prompt_ctx *ctl = calloc (1, sizeof (struct overwrite_prompt_ctx));
    if (!ctl) {
        return 0;
    }
    pthread_mutex_init (&ctl->mutex, NULL);
    pthread_cond_init (&ctl->cond, NULL);
    ctl->fname = outpath;
    gdk_threads_add_idle (overwrite_prompt_cb, ctl);

    pthread_mutex_lock (&ctl->mutex);
    while (!ctl->answered) {
        pthread_cond_wait (&ctl->cond, &ctl->mutex);
    }
    int result = ctl->result;
    pthread_mutex_unlock (&ctl->mutex);
    // in the main thread, where overwrite_prompt_cb has returned by then
    g_idle_add (overwrite_prompt_free_cb, ctl);
    return result;
}

static void
converter_worker (void *ctx) {
    deadbeef->background_job_increment ();
    converter_ctx_t *conv = ctx;

    ddb_converter_settings_t settings = {
        .output_bps = conv->output_bps,
        .output_is_float = conv->output_is_float,
        .encoder_preset = conv->encoder_preset,
        .dsp_preset = conv->dsp_preset,
        .bypass_conversion_on_same_format = conv->bypass_same_format,
        .rewrite_tags_after_copy = conv->retag_after_copy,
    };

    for (int n = 0; n < conv->convert_items_count; n++) {
        update_progress_info_t *info = malloc (sizeof (update_progress_info_t));
        info->entry = conv->progress_entry;
        g_object_ref (info->entry);
        deadbeef->pl_lock ();
        info->text = strdup (deadbeef->pl_find_meta (conv->convert_items[n], ":URI"));
        deadbeef->pl_unlock ();
        g_idle_add (update_progress_cb, info);

        char outpath[PLATFORM_PATH_MAX];
        converter_plugin->get_output_path2 (conv->convert_items[n], conv->convert_playlist, conv->outfolder, conv->outfile, conv->encoder_preset, conv->preserve_folder_structure, conv->common_folder, conv->write_to_source_folder, outpath, sizeof (outpath));

        int skip = 0;
        char *real_out = realpath(outpath, NULL);
        if (real_out) {
            skip = 1;
            deadbeef->pl_lock();
            char *real_in = realpath(deadbeef->pl_find_meta(conv->convert_items[n], ":URI"), NULL);
            deadbeef->pl_unlock();
            const int paths_match = real_in && !strcmp(real_in, real_out);
            free(real_in);
            free(real_out);
            if (paths_match) {
                fprintf (stderr, "converter: destination file is the same as source file, skipping\n");
            }
            else if (conv->overwrite_action == 2 || (conv->overwrite_action == 1 && overwrite_prompt(outpath))) {
                skip = 0; // convert2 replaces the file at the end, if it succeeds
            }
        }

        if (!skip) {
            int result = converter_plugin->convert2 (&settings, conv->convert_items[n], outpath, &conv->cancelled);
            deadbeef->pl_lock ();
            const char *uri = deadbeef->pl_find_meta (conv->convert_items[n], ":URI");
            ddb_failed_files_add_conversion (&conv->failed_files, uri, result, conv->cancelled);
            deadbeef->pl_unlock ();
        }
        if (conv->cancelled) {
            for (; n < conv->convert_items_count; n++) {
                deadbeef->pl_item_unref (conv->convert_items[n]);
            }
            break;
        }
        deadbeef->pl_item_unref (conv->convert_items[n]);
    }
    if (conv->convert_items) {
        free (conv->convert_items);
    }
    if (conv->convert_playlist) {
        deadbeef->plt_unref (conv->convert_playlist);
    }
    free (conv->common_folder);
    if (conv->outfolder) {
        free (conv->outfolder);
    }
    if (conv->outfile) {
        free (conv->outfile);
    }
    converter_plugin->encoder_preset_free (conv->encoder_preset);
    converter_plugin->dsp_preset_free (conv->dsp_preset);
    g_idle_add (converter_finished_cb, conv);
    deadbeef->background_job_decrement ();
}

// The folder in the text field, or the home folder when it's empty. The caller must free the result.
static char *
get_output_folder (converter_ctx_t *conv) {
    const char *folder = gtk_entry_get_text (GTK_ENTRY (lookup_widget (conv->converter, "output_folder")));
    char home[PLATFORM_PATH_MAX];
    if (!folder[0]) {
        platform_home_dir (home, sizeof (home));
        folder = home;
    }
    return strdup (folder);
}

// Takes the settings from the dialog and shows the progress dialog. The conversion is started after closing the dialog.
static int
converter_prepare (converter_ctx_t *conv)
{
    // the files can have been moved while the window was open
    free (conv->common_folder);
    conv->common_folder = tracks_get_common_folder (conv->convert_items, conv->convert_items_count);

    // they are set already if there was no encoder at the previous attempt
    free (conv->outfolder);
    free (conv->outfile);

    conv->outfolder = get_output_folder (conv);
    const char *outfile = gtk_entry_get_text (GTK_ENTRY (lookup_widget (conv->converter, "output_file")));
    if (outfile[0] == 0) {
        outfile = default_format;
    }
    conv->outfile = strdup (outfile);
    conv->preserve_folder_structure = gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (lookup_widget (conv->converter, "preserve_folders")));
    conv->write_to_source_folder = gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (lookup_widget (conv->converter, "write_to_source_folder")));
    conv->bypass_same_format = gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (lookup_widget (conv->converter, "bypass_same_format")));
    conv->retag_after_copy = gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (lookup_widget (conv->converter, "retag_after_copy")));
    conv->overwrite_action = gtk_combo_box_get_active (GTK_COMBO_BOX (lookup_widget (conv->converter, "overwrite_action")));

    GtkComboBox *combo = GTK_COMBO_BOX (lookup_widget (conv->converter, "output_format"));
    int selected_format = gtk_combo_box_get_active (combo);
    switch (selected_format) {
    case 1 ... 4:
        conv->output_bps = selected_format * 8;
        conv->output_is_float = 0;
        break;
    case 5:
        conv->output_bps = 32;
        conv->output_is_float = 1;
        break;
    default:
        conv->output_bps = -1; // same as input, or encoder default
        break;
    }

    conv->encoder_preset = get_selected_encoder_preset (conv);
    if (!conv->encoder_preset) {
        GtkWidget *dlg = gtk_message_dialog_new (GTK_WINDOW (conv->converter), GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR, GTK_BUTTONS_OK, _("Please select encoder"));
        gtk_window_set_transient_for (GTK_WINDOW (dlg), GTK_WINDOW (conv->converter));
        gtk_window_set_title (GTK_WINDOW (dlg), _("Converter Error"));

        gtk_dialog_run (GTK_DIALOG (dlg));
        gtk_widget_destroy (dlg);
        return -1;
    }

    conv->dsp_preset = get_selected_dsp_preset (conv);

    GtkWidget *progress = gtk_dialog_new_with_buttons (_("Converting…"), GTK_WINDOW (mainwin), GTK_DIALOG_DESTROY_WITH_PARENT, GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL, NULL);
    GtkWidget *vbox = gtk_dialog_get_content_area (GTK_DIALOG (progress));
    GtkWidget *entry = gtk_entry_new ();
    gtk_widget_set_size_request (entry, 400, -1);
    gtk_editable_set_editable (GTK_EDITABLE (entry), FALSE);
    gtk_widget_show (entry);
    gtk_box_pack_start (GTK_BOX (vbox), entry, TRUE, TRUE, 12);

    g_signal_connect ((gpointer)progress, "response", G_CALLBACK (on_converter_progress_cancel), conv);

    gtk_widget_show (progress);

    // the user can close the dialog before the end of the conversion
    conv->progress = g_object_ref (progress);
    conv->progress_entry = g_object_ref (entry);
    return 0;
}

static int preview_delay_timer = 0;

static gboolean
preview_update (gpointer user_data)
{
    // reset delay
    if (preview_delay_timer) {
        g_source_remove (preview_delay_timer);
        preview_delay_timer = 0;
    }

    converter_ctx_t *conv = current_ctx;
    if (!conv) {
        return FALSE;
    }

    GtkTreeView *tree_view = GTK_TREE_VIEW (lookup_widget (conv->converter, "preview_tree"));
    GtkListStore *store = GTK_LIST_STORE (gtk_tree_view_get_model (tree_view));

    if (!tree_view || !store) {
        return FALSE;
    }
    gtk_list_store_clear (store);

    // get filename format
    GtkEntry *output_file = GTK_ENTRY (lookup_widget (conv->converter, "output_file"));
    const char *format = gtk_entry_get_text (output_file);
    if (!format || format[0] == 0) {
        // use default format when entry is empty
        format = default_format;
    }

    char *tf = deadbeef->tf_compile (format);
    if (!tf) {
        return FALSE;
    }

    // the file names have the extension of the encoder
    ddb_encoder_preset_t *p = get_selected_encoder_preset (conv);
    if (!p) {
        deadbeef->tf_free (tf);
        return FALSE;
    }

    char *output_folder = get_output_folder (conv);
    int preserve_folders = gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (lookup_widget (conv->converter, "preserve_folders")));
    int write_to_source = gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (lookup_widget (conv->converter, "write_to_source_folder")));

    // detach model from treeview while adding lots of items to increase performance
    g_object_ref (store);
    gtk_tree_view_set_model (tree_view, NULL);

    // NOTE: while displaying is not a problem, adding lots of rows to a GtkListStore
    // can be quite slow (about 20s for ~60.000 rows)
    // so we better prevent those huge numbers from locking the UI
    int num_items = MIN (1000, conv->convert_items_count);
    for (int n = 0; n < num_items; n++) {
        DB_playItem_t *it = conv->convert_items[n];
        if (it) {
            char outpath[PLATFORM_PATH_MAX];
            converter_plugin->get_output_path2 (it, conv->convert_playlist, output_folder, format, p, preserve_folders, conv->common_folder, write_to_source, outpath, sizeof (outpath));

            GtkTreeIter iter;
            gtk_list_store_insert_with_values (store, &iter, -1, 0, outpath, -1);
        }
    }
    // reattach model to treeview
    gtk_tree_view_set_model (tree_view, GTK_TREE_MODEL (store));
    g_object_unref (store);
    free (output_folder);
    converter_plugin->encoder_preset_free (p);
    deadbeef->tf_free (tf);
    return FALSE;
}

static void
preview_timeout_add (void)
{
    if (preview_delay_timer) {
        g_source_remove (preview_delay_timer);
        preview_delay_timer = 0;
    }
    preview_delay_timer = g_timeout_add (100, preview_update, NULL);
}

static void
create_preview_treeview (converter_ctx_t *conv)
{
    GtkWidget *treeview = lookup_widget (conv->converter, "preview_tree");
    GtkListStore *store = gtk_list_store_new (1, G_TYPE_STRING);
    gtk_tree_view_set_model (GTK_TREE_VIEW (treeview), GTK_TREE_MODEL (store));

    GtkCellRenderer   *renderer = gtk_cell_renderer_text_new ();
    GtkTreeViewColumn *column = gtk_tree_view_column_new_with_attributes ("Preview",
                                                       renderer,
                                                       "text", 0,
                                                       NULL);
    gtk_tree_view_column_set_sizing (column, GTK_TREE_VIEW_COLUMN_AUTOSIZE);
    gtk_tree_view_insert_column (GTK_TREE_VIEW (treeview), column, 0);
}

// Takes over the reference to the playlist, which can be NULL. To be called with pl_lock.
static void
take_playlist_tracks (converter_ctx_t *conv, ddb_playlist_t *plt, int only_selected) {
    conv->convert_playlist = plt;
    if (!plt) {
        return;
    }

    int count = only_selected ? deadbeef->plt_getselcount (plt) : deadbeef->plt_get_item_count (plt, PL_MAIN);
    if (count <= 0) {
        return;
    }
    conv->convert_items = malloc (sizeof (DB_playItem_t *) * count);
    if (!conv->convert_items) {
        return;
    }

    DB_playItem_t *it = deadbeef->plt_get_first (plt, PL_MAIN);
    while (it) {
        DB_playItem_t *next = deadbeef->pl_get_next (it, PL_MAIN);
        if (!only_selected || deadbeef->pl_is_selected (it)) {
            assert (conv->convert_items_count < count);
            conv->convert_items[conv->convert_items_count++] = it;
        }
        else {
            deadbeef->pl_item_unref (it);
        }
        it = next;
    }
}

static void
encoder_selection_did_change (gtkScriptableSelectViewController_t *view_controller, scriptableItem_t *item, void *context) {
    // update preview to show new filename extensions
    preview_update (NULL);
}

static void
encoder_presets_did_change (
    gtkScriptableSelectViewController_t *view_controller,
    gtkScriptableChange_t change_type,
    void *context) {
    // with a delay: it's called for each typed character of a value
    preview_timeout_add ();
}

static void
dsp_presets_did_change (
    gtkScriptableSelectViewController_t *view_controller,
    gtkScriptableChange_t change_type,
    void *context) {
    if (change_type != ScriptableItemChangeProperty) {
        // the settings window can be open, and has the same list
        dsp_setup_presets_changed ();
    }
}

static gtkScriptableSelectViewControllerDelegate_t encoder_selector_delegate = {
    .selection_did_change = encoder_selection_did_change,
    .scriptable_did_change = encoder_presets_did_change,
};

static gtkScriptableSelectViewControllerDelegate_t dsp_selector_delegate = {
    .scriptable_did_change = dsp_presets_did_change,
};

static gboolean
converter_show_cb (void *data) {
    int ctx = (int)(intptr_t)data;
    converter_ctx_t *conv = malloc (sizeof (converter_ctx_t));
    current_ctx = conv;
    memset (conv, 0, sizeof (converter_ctx_t));

    ddb_playItem_t *playing_track = NULL;
    if (ctx == DDB_ACTION_CTX_NOWPLAYING) {
        playing_track = deadbeef->streamer_get_playing_track_safe ();
    }

    deadbeef->pl_lock ();
    switch (ctx) {
    case DDB_ACTION_CTX_MAIN:
    case DDB_ACTION_CTX_SELECTION:
        take_playlist_tracks (conv, deadbeef->plt_get_curr (), 1);
        break;
    case DDB_ACTION_CTX_PLAYLIST:
        take_playlist_tracks (conv, deadbeef->action_get_playlist (), 0);
        break;
    case DDB_ACTION_CTX_NOWPLAYING:
        {
            if (playing_track) {
                conv->convert_playlist = deadbeef->pl_get_playlist (playing_track);
                conv->convert_items = malloc (sizeof (DB_playItem_t *));
                if (conv->convert_items) {
                    conv->convert_items[0] = playing_track;
                    conv->convert_items_count = 1;
                    deadbeef->pl_item_ref(playing_track);
                }
            }
        }
        break;
    }
    deadbeef->pl_unlock ();

    if (playing_track != NULL) {
        deadbeef->pl_item_unref (playing_track);
        playing_track = NULL;
    }

    conv->common_folder = tracks_get_common_folder (conv->convert_items, conv->convert_items_count);

    conv->converter = create_converterdlg ();
    gtk_window_set_transient_for (GTK_WINDOW (conv->converter), GTK_WINDOW (mainwin));

    create_preview_treeview (conv);

    // the handlers of the other widgets update the preview, which needs the encoder
    converterui_import_selected_presets ();
    scriptableItem_t *root = deadbeef->get_shared_scriptable_root ();
    preset_selector_init (
        &conv->encoder_selector,
        lookup_widget (conv->converter, "hbox90"),
        scriptableEncoderRoot (root),
        CONVERTER_ENCODER_PRESET_NAME_KEY,
        &encoder_selector_delegate);
    preset_selector_init (
        &conv->dsp_selector,
        lookup_widget (conv->converter, "hbox91"),
        scriptableDspRoot (root),
        CONVERTER_DSP_PRESET_NAME_KEY,
        &dsp_selector_delegate);

    deadbeef->conf_lock ();
    const char *out_folder = deadbeef->conf_get_str_fast ("converter.output_folder", "");
    char home[PLATFORM_PATH_MAX];
    if (!out_folder[0]) {
        platform_home_dir (home, sizeof (home));
        out_folder = home;
    }
    gtk_entry_set_text (GTK_ENTRY (lookup_widget (conv->converter, "output_folder")), out_folder);

    GtkWidget *output_file = lookup_widget (conv->converter, "output_file");
    const char *output_file_text = deadbeef->conf_get_str_fast ("converter.output_file_tf", "");
    gtk_entry_set_text (GTK_ENTRY (output_file), output_file_text);

    g_signal_connect ((gpointer) output_file, "changed",
            G_CALLBACK (on_output_file_changed),
            conv);

    // fill preview on window launch
    g_signal_connect ((gpointer) conv->converter, "realize",
            G_CALLBACK (on_converter_realize),
            (void *)output_file_text);


    gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (lookup_widget (conv->converter, "preserve_folders")), deadbeef->conf_get_int ("converter.preserve_folder_structure", 0));

    int write_to_source_folder = deadbeef->conf_get_int ("converter.write_to_source_folder", 0);
    gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (lookup_widget (conv->converter, "write_to_source_folder")), write_to_source_folder);

    int bypass_same_format = deadbeef->conf_get_int ("converter.bypass_same_format", 0);
    gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (lookup_widget (conv->converter, "bypass_same_format")), bypass_same_format);

    int retag_after_copy = deadbeef->conf_get_int ("converter.retag_after_copy", 0);
    gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (lookup_widget (conv->converter, "retag_after_copy")), retag_after_copy);
    gtk_widget_set_sensitive (lookup_widget (conv->converter, "retag_after_copy"), bypass_same_format);

    g_signal_connect ((gpointer) lookup_widget (conv->converter, "write_to_source_folder"), "toggled",
            G_CALLBACK (on_write_to_source_folder_toggled),
            conv);

    gtk_widget_set_sensitive (lookup_widget (conv->converter, "output_folder"), !write_to_source_folder);
    gtk_widget_set_sensitive (lookup_widget (conv->converter, "preserve_folders"), !write_to_source_folder);
    gtk_combo_box_set_active (GTK_COMBO_BOX (lookup_widget (conv->converter, "overwrite_action")), deadbeef->conf_get_int ("converter.overwrite_action", 0));
    deadbeef->conf_unlock ();

    // select output format
    GtkComboBox *combo =GTK_COMBO_BOX (lookup_widget (conv->converter, "output_format"));
    gtk_combo_box_set_active (combo, deadbeef->conf_get_int ("converter.output_format", 0));

    // overwrite action
    combo = GTK_COMBO_BOX (lookup_widget (conv->converter, "overwrite_action"));
    gtk_combo_box_set_active (combo, deadbeef->conf_get_int ("converter.overwrite_action", 0));


    for (;;) {
        int response = gtk_dialog_run (GTK_DIALOG (conv->converter));
        if (response == GTK_RESPONSE_OK) {
            int err = converter_prepare (conv);
            if (err != 0) {
                continue;
            }
            destroy_converter_window (conv);
            // the last use of the context here: it's freed after the end of the thread
            intptr_t tid = deadbeef->thread_start (converter_worker, conv);
            deadbeef->thread_detach (tid);
        }
        else {
            destroy_converter_window (conv);
            if (conv->convert_items) {
                for (int n = 0; n < conv->convert_items_count; n++) {
                    deadbeef->pl_item_unref (conv->convert_items[n]);
                }
                free (conv->convert_items);
            }
            if (conv->convert_playlist) {
                deadbeef->plt_unref (conv->convert_playlist);
            }
            free (conv->common_folder);
            free (conv->outfolder);
            free (conv->outfile);
            free (conv);
        }
        current_ctx = NULL;
        break;
    }
    converter_active = 0;
    return FALSE;
}

static int
converter_show (DB_plugin_action_t *act, ddb_action_context_t ctx) {
    if (converter_active) {
        return -1;
    }
    converter_active = 1;
    // this can be called from non-gtk thread
    gdk_threads_add_idle (converter_show_cb, (void *)(intptr_t)ctx);
    return 0;
}

void
on_converter_output_browse_clicked     (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *dlg = gtk_file_chooser_dialog_new (_("Select Folder…"), GTK_WINDOW (current_ctx->converter), GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER, GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL, GTK_STOCK_OPEN, GTK_RESPONSE_OK, NULL);
    gtk_window_set_transient_for (GTK_WINDOW (dlg), GTK_WINDOW (current_ctx->converter));

    gtk_file_chooser_set_select_multiple (GTK_FILE_CHOOSER (dlg), FALSE);
    // restore folder
    deadbeef->conf_lock ();
    char dir[2000];
    deadbeef->conf_get_str ("converter.lastdir", "", dir, sizeof (dir));
    if (!dir[0]) {
        const char *out_folder = deadbeef->conf_get_str_fast ("converter.output_folder", "");
        char home[PLATFORM_PATH_MAX];
        if (!out_folder[0]) {
            platform_home_dir (home, sizeof (home));
            out_folder = home;
        }
        snprintf (dir, sizeof (dir), "file://%s", out_folder);
    }

    gtk_file_chooser_set_current_folder_uri (GTK_FILE_CHOOSER (dlg), dir);
    deadbeef->conf_unlock ();
    int response = gtk_dialog_run (GTK_DIALOG (dlg));
    // store folder
    gchar *folder = gtk_file_chooser_get_current_folder_uri (GTK_FILE_CHOOSER (dlg));
    if (folder) {
        deadbeef->conf_set_str ("converter.lastdir", folder);
        g_free (folder);
    }
    if (response == GTK_RESPONSE_OK) {
        folder = gtk_file_chooser_get_filename (GTK_FILE_CHOOSER (dlg));
        gtk_widget_destroy (dlg);
        if (folder) {
            GtkWidget *entry = lookup_widget (current_ctx->converter, "output_folder");
            gtk_entry_set_text (GTK_ENTRY (entry), folder);
            g_free (folder);
        }
    }
    else {
        gtk_widget_destroy (dlg);
    }
}


void
on_output_folder_changed               (GtkEditable     *editable,
                                        gpointer         user_data)
{
    preview_timeout_add ();
    deadbeef->conf_set_str ("converter.output_folder", gtk_entry_get_text (GTK_ENTRY (editable)));
    deadbeef->conf_save ();
}


void
on_numthreads_changed                  (GtkEditable     *editable,
                                        gpointer         user_data)
{
    deadbeef->conf_set_int ("converter.threads", gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (editable)));
    deadbeef->conf_save ();
}

void
on_overwrite_action_changed            (GtkComboBox     *combobox,
                                        gpointer         user_data)
{
    deadbeef->conf_set_int ("converter.overwrite_action", gtk_combo_box_get_active (combobox));
    deadbeef->conf_save ();
}

static void
on_converter_realize                 (GtkWidget        *widget,
                                        gpointer         user_data)
{
    preview_timeout_add ();
}

void
on_output_file_changed                 (GtkEditable     *editable,
                                        gpointer         user_data)
{
    preview_timeout_add ();
    deadbeef->conf_set_str ("converter.output_file_tf", gtk_entry_get_text (GTK_ENTRY (editable)));
    deadbeef->conf_save ();
}

void
on_preserve_folders_toggled            (GtkToggleButton *togglebutton,
                                        gpointer         user_data)
{
    preview_update (NULL);
    deadbeef->conf_set_int ("converter.preserve_folder_structure", gtk_toggle_button_get_active (togglebutton));
    deadbeef->conf_save ();
}

void
on_write_to_source_folder_toggled      (GtkToggleButton *togglebutton,
                                        gpointer         user_data)
{
    preview_update (NULL);
    int active = gtk_toggle_button_get_active (togglebutton);
    converter_ctx_t *conv = user_data;
    deadbeef->conf_set_int ("converter.write_to_source_folder", active);
    gtk_widget_set_sensitive (lookup_widget (conv->converter, "output_folder"), !active);
    gtk_widget_set_sensitive (lookup_widget (conv->converter, "preserve_folders"), !active);
    deadbeef->conf_save ();
}

void
on_bypass_same_format_toggled          (GtkToggleButton *togglebutton,
                                        gpointer         user_data)
{
    int active = gtk_toggle_button_get_active (togglebutton);
    deadbeef->conf_set_int ("converter.bypass_same_format", active);
    deadbeef->conf_save ();
    GtkWidget *toplevel = gtk_widget_get_toplevel (GTK_WIDGET (togglebutton));
    gtk_widget_set_sensitive (lookup_widget (toplevel, "retag_after_copy"), active);
}

void
on_retag_after_copy_toggled            (GtkToggleButton *togglebutton,
                                        gpointer         user_data)
{
    int active = gtk_toggle_button_get_active (togglebutton);
    deadbeef->conf_set_int ("converter.retag_after_copy", active);
    deadbeef->conf_save ();
}

void
on_converter_output_format_changed     (GtkComboBox     *combobox,
                                        gpointer         user_data)
{
    int idx = gtk_combo_box_get_active (combobox);
    deadbeef->conf_set_int ("converter.output_format", idx);
    deadbeef->conf_save ();
}

static DB_plugin_action_t convert_action = {
    .title = "Convert",
    .name = "convert",
    .flags = DB_ACTION_MULTIPLE_TRACKS | DB_ACTION_SINGLE_TRACK | DB_ACTION_ADD_MENU,
    .callback2 = converter_show,
    .next = NULL
};

static ddb_converter_t *
find_converter_plugin (void) {
    ddb_converter_t *p = (ddb_converter_t *)deadbeef->plug_get_for_id ("converter");
    return p && PLUG_TEST_COMPAT (&p->misc.plugin, 1, 5) ? p : NULL;
}

DB_plugin_action_t *
converterui_get_actions (void) {
    ddb_converter_t *p = find_converter_plugin ();
    if (!p) {
        return NULL;
    }
    converter_plugin = p;
    return &convert_action;
}

void
converterui_import_selected_presets (void) {
    ddb_converter_t *p = find_converter_plugin ();
    if (p) {
        converter_import_selected_presets (deadbeef, p);
    }
}
