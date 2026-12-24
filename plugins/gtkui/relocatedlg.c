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

    2. Altered source versions must be plainly marked as such, and must not
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

#ifdef HAVE_CONFIG_H
#    include "../../config.h"
#endif
#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>
#include <deadbeef/deadbeef.h>
#include "gtkui.h"
#include "relocate.h"
#include "relocatedlg.h"
#include "support.h"
#include "undointegration.h"

typedef struct {
    GtkWidget *dialog;
    GtkWidget *entry;
    const char *title;
    gboolean create_folders;
} _browse_ctx_t;

static GtkWidget *
_vbox_new (gint spacing) {
#if GTK_CHECK_VERSION(3, 0, 0)
    return gtk_box_new (GTK_ORIENTATION_VERTICAL, spacing);
#else
    return gtk_vbox_new (FALSE, spacing);
#endif
}

static GtkWidget *
_hbox_new (gint spacing) {
#if GTK_CHECK_VERSION(3, 0, 0)
    return gtk_box_new (GTK_ORIENTATION_HORIZONTAL, spacing);
#else
    return gtk_hbox_new (FALSE, spacing);
#endif
}

static void
_set_label_align_left (GtkWidget *label) {
#if GTK_CHECK_VERSION(3, 16, 0)
    gtk_label_set_xalign (GTK_LABEL (label), 0.0f);
#else
    gtk_misc_set_alignment (GTK_MISC (label), 0.0f, 0.5f);
#endif
}

static void
_on_source_changed (GtkEditable *editable, gpointer user_data) {
    GtkDialog *dlg = GTK_DIALOG (user_data);
    const gchar *text = gtk_entry_get_text (GTK_ENTRY (editable));
    gtk_dialog_set_response_sensitive (dlg, GTK_RESPONSE_OK, text != NULL && text[0] != '\0');
}

static void
_on_browse_clicked (GtkButton *button, gpointer user_data) {
    _browse_ctx_t *ctx = (_browse_ctx_t *)user_data;
    GtkWidget *chooser = gtk_file_chooser_dialog_new (
        ctx->title,
        GTK_WINDOW (ctx->dialog),
        GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
        _("Cancel"),
        GTK_RESPONSE_CANCEL,
        _("Select"),
        GTK_RESPONSE_ACCEPT,
        NULL);

#if GTK_CHECK_VERSION(2, 18, 0)
    gtk_file_chooser_set_create_folders (GTK_FILE_CHOOSER (chooser), ctx->create_folders);
#endif

    const gchar *cur = gtk_entry_get_text (GTK_ENTRY (ctx->entry));
    if (cur != NULL && cur[0] != '\0' && g_file_test (cur, G_FILE_TEST_IS_DIR)) {
        gtk_file_chooser_set_current_folder (GTK_FILE_CHOOSER (chooser), cur);
    }

    if (gtk_dialog_run (GTK_DIALOG (chooser)) == GTK_RESPONSE_ACCEPT) {
        gchar *folder = gtk_file_chooser_get_filename (GTK_FILE_CHOOSER (chooser));
        if (folder != NULL) {
            gtk_entry_set_text (GTK_ENTRY (ctx->entry), folder);
            g_free (folder);
        }
    }

    gtk_widget_destroy (chooser);
}

void
gtkui_relocate_show_dialog (void) {
    GtkWidget *dlg = gtk_dialog_new_with_buttons (
        _("Relocate"),
        GTK_WINDOW (mainwin),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        _("Cancel"),
        GTK_RESPONSE_CANCEL,
        _("OK"),
        GTK_RESPONSE_OK,
        NULL);
    gtk_window_set_default_size (GTK_WINDOW (dlg), 500, -1);
    gtk_dialog_set_default_response (GTK_DIALOG (dlg), GTK_RESPONSE_OK);

    GtkWidget *content = gtk_dialog_get_content_area (GTK_DIALOG (dlg));
    GtkWidget *vbox = _vbox_new (10);
    gtk_container_set_border_width (GTK_CONTAINER (vbox), 12);
    gtk_box_pack_start (GTK_BOX (content), vbox, TRUE, TRUE, 0);

    GtkWidget *desc_label = gtk_label_new (
        _("Performing this operation will replace the source path with the destination path in matching playlist entries."));
    gtk_label_set_line_wrap (GTK_LABEL (desc_label), TRUE);
    _set_label_align_left (desc_label);
    gtk_box_pack_start (GTK_BOX (vbox), desc_label, FALSE, FALSE, 0);

    GtkSizeGroup *label_group = gtk_size_group_new (GTK_SIZE_GROUP_HORIZONTAL);

    char saved_source[4096] = "";
    char saved_dest[4096] = "";
    deadbeef->conf_get_str ("gtkui.relocate.source_path", "", saved_source, sizeof (saved_source));
    deadbeef->conf_get_str ("gtkui.relocate.dest_path", "", saved_dest, sizeof (saved_dest));

    // Source row
    GtkWidget *source_row = _hbox_new (6);
    GtkWidget *source_label = gtk_label_new (_("Source Path:"));
    _set_label_align_left (source_label);
    gtk_size_group_add_widget (label_group, source_label);
    GtkWidget *source_entry = gtk_entry_new ();
    gtk_entry_set_text (GTK_ENTRY (source_entry), saved_source);
    gtk_entry_set_activates_default (GTK_ENTRY (source_entry), TRUE);
    GtkWidget *source_browse = gtk_button_new_with_label (_("Browse…"));
    gtk_box_pack_start (GTK_BOX (source_row), source_label, FALSE, FALSE, 0);
    gtk_box_pack_start (GTK_BOX (source_row), source_entry, TRUE, TRUE, 0);
    gtk_box_pack_start (GTK_BOX (source_row), source_browse, FALSE, FALSE, 0);
    gtk_box_pack_start (GTK_BOX (vbox), source_row, FALSE, FALSE, 0);

    // Destination row
    GtkWidget *dest_row = _hbox_new (6);
    GtkWidget *dest_label = gtk_label_new (_("Destination Path:"));
    _set_label_align_left (dest_label);
    gtk_size_group_add_widget (label_group, dest_label);
    GtkWidget *dest_entry = gtk_entry_new ();
    gtk_entry_set_text (GTK_ENTRY (dest_entry), saved_dest);
    gtk_entry_set_activates_default (GTK_ENTRY (dest_entry), TRUE);
    GtkWidget *dest_browse = gtk_button_new_with_label (_("Browse…"));
    gtk_box_pack_start (GTK_BOX (dest_row), dest_label, FALSE, FALSE, 0);
    gtk_box_pack_start (GTK_BOX (dest_row), dest_entry, TRUE, TRUE, 0);
    gtk_box_pack_start (GTK_BOX (dest_row), dest_browse, FALSE, FALSE, 0);
    gtk_box_pack_start (GTK_BOX (vbox), dest_row, FALSE, FALSE, 0);

    // Scope row
    GtkWidget *scope_row = _hbox_new (6);
    GtkWidget *scope_label = gtk_label_new (_("Scope:"));
    _set_label_align_left (scope_label);
    gtk_size_group_add_widget (label_group, scope_label);
    GtkWidget *scope_combo = gtk_combo_box_text_new ();
    gtk_combo_box_text_append_text (GTK_COMBO_BOX_TEXT (scope_combo), _("Active playlist only"));
    gtk_combo_box_text_append_text (GTK_COMBO_BOX_TEXT (scope_combo), _("All playlists"));
    gtk_combo_box_set_active (GTK_COMBO_BOX (scope_combo), 0);
    gtk_box_pack_start (GTK_BOX (scope_row), scope_label, FALSE, FALSE, 0);
    gtk_box_pack_start (GTK_BOX (scope_row), scope_combo, FALSE, FALSE, 0);
    gtk_box_pack_start (GTK_BOX (vbox), scope_row, FALSE, FALSE, 0);

    g_object_unref (label_group);

    _browse_ctx_t source_ctx = {
        .dialog = dlg,
        .entry = source_entry,
        .title = _("Choose Source Folder"),
        .create_folders = FALSE,
    };
    _browse_ctx_t dest_ctx = {
        .dialog = dlg,
        .entry = dest_entry,
        .title = _("Choose Destination Folder"),
        .create_folders = TRUE,
    };

    g_signal_connect (source_browse, "clicked", G_CALLBACK (_on_browse_clicked), &source_ctx);
    g_signal_connect (dest_browse, "clicked", G_CALLBACK (_on_browse_clicked), &dest_ctx);
    g_signal_connect (source_entry, "changed", G_CALLBACK (_on_source_changed), dlg);
    _on_source_changed (GTK_EDITABLE (source_entry), dlg);

    gtk_widget_show_all (vbox);

    gint response = gtk_dialog_run (GTK_DIALOG (dlg));
    if (response != GTK_RESPONSE_OK) {
        gtk_widget_destroy (dlg);
        return;
    }

    gchar *source_path = g_strdup (gtk_entry_get_text (GTK_ENTRY (source_entry)));
    gchar *dest_path = g_strdup (gtk_entry_get_text (GTK_ENTRY (dest_entry)));
    ddb_relocate_scope_t scope = gtk_combo_box_get_active (GTK_COMBO_BOX (scope_combo)) == 1
        ? DDB_RELOCATE_SCOPE_ALL_PLAYLISTS
        : DDB_RELOCATE_SCOPE_ACTIVE_PLAYLIST;

    gtk_widget_destroy (dlg);

    deadbeef->conf_set_str ("gtkui.relocate.source_path", source_path);
    deadbeef->conf_set_str ("gtkui.relocate.dest_path", dest_path);
    deadbeef->conf_save ();

    ddb_relocate_result_t result = ddb_relocate_playlists (
        deadbeef,
        ddb_undo,
        source_path,
        dest_path,
        scope);

    g_free (source_path);
    g_free (dest_path);

    GtkWidget *msg = NULL;
    if (result.modified_tracks == 0) {
        msg = gtk_message_dialog_new (
            GTK_WINDOW (mainwin),
            GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
            GTK_MESSAGE_INFO,
            GTK_BUTTONS_OK,
            "%s",
            _("No Matching Tracks Found"));
        gtk_message_dialog_format_secondary_text (
            GTK_MESSAGE_DIALOG (msg),
            "%s",
            _("No playlist entries matched the specified source path."));
    }
    else {
        msg = gtk_message_dialog_new (
            GTK_WINDOW (mainwin),
            GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
            GTK_MESSAGE_INFO,
            GTK_BUTTONS_OK,
            "%s",
            _("Relocation Complete"));
        // Two sentences: a text can have the plural forms of one number only
        char tracks[1024];
        char playlists[1024];
        snprintf (
            tracks,
            sizeof (tracks),
            P_("%zu track was updated.", "%zu tracks were updated.", result.modified_tracks),
            result.modified_tracks);
        snprintf (
            playlists,
            sizeof (playlists),
            P_("%zu playlist was changed.", "%zu playlists were changed.", result.modified_playlists),
            result.modified_playlists);
        gtk_message_dialog_format_secondary_text (GTK_MESSAGE_DIALOG (msg), "%s %s", tracks, playlists);
    }
    gtk_dialog_run (GTK_DIALOG (msg));
    gtk_widget_destroy (msg);
}

static void
_on_relocate_activate (GtkMenuItem *menuitem, gpointer user_data) {
    gtkui_relocate_show_dialog ();
}

void
gtkui_relocate_init (void) {
    GtkWidget *save_playlist_item = lookup_widget (mainwin, "playlist_save_as");
    GtkWidget *file_menu = save_playlist_item != NULL ? gtk_widget_get_parent (save_playlist_item) : NULL;
    if (file_menu == NULL) {
        return;
    }

    GList *children = gtk_container_get_children (GTK_CONTAINER (file_menu));
    gint position = g_list_index (children, save_playlist_item) + 1;
    g_list_free (children);

    GtkWidget *sep = gtk_separator_menu_item_new ();
    gtk_menu_shell_insert (GTK_MENU_SHELL (file_menu), sep, position);
    gtk_widget_show (sep);

    GtkWidget *item = gtk_menu_item_new_with_label (_("Relocate…"));
    g_signal_connect (item, "activate", G_CALLBACK (_on_relocate_activate), NULL);
    gtk_menu_shell_insert (GTK_MENU_SHELL (file_menu), item, position + 1);
    gtk_widget_show (item);
}
