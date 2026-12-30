//
//  medialibwidget.c
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 11/08/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#include <gtk/gtk.h>
#include <stdlib.h>
#include <string.h>
#include <deadbeef/deadbeef.h>
#include "../../../shared/localization.h"
#include "../../artwork/artwork.h"
#include "../../medialib/scriptable_tfquery.h"
#include "../covermanager/covermanager.h"
#include "../prefwin/prefwin.h"
#include "../support.h"
#include "../playlist/ddblistview.h"
#include "medialibwidget.h"
#include "medialibmanager.h"
#include "medialibtreestate.h"
#include "plmenu.h"
#include "../../../shared/scriptable/scriptable.h"
#include "../scriptable/gtkScriptableSelectViewController.h"
#include "mlcellrendererpixbuf.h"
#include "../gtkui.h"
#include "../undointegration.h"

extern DB_functions_t *deadbeef;
static DB_mediasource_t *plugin;

// values of the gtkui.show_medialib_covers setting
enum {
    MEDIALIB_ART_NONE = 0,
    MEDIALIB_ART_FOLDERS = 1,
    MEDIALIB_ART_TRACKS = 2,
    MEDIALIB_ART_FOLDERS_AND_TRACKS = 3,
};

static int
_art_mode_shows_folders (int mode) {
    return mode == MEDIALIB_ART_FOLDERS || mode == MEDIALIB_ART_FOLDERS_AND_TRACKS;
}

static int
_art_mode_shows_tracks (int mode) {
    return mode == MEDIALIB_ART_TRACKS || mode == MEDIALIB_ART_FOLDERS_AND_TRACKS;
}

typedef struct {
    ddb_gtkui_widget_t base;
    gtkScriptableSelectViewController_t *selectViewController;
    gtkScriptableSelectViewControllerDelegate_t scriptableSelectDelegate;
    GtkTreeView *tree;
    GtkEntry *search_entry;
    GtkToggleButton *collapse_button;
    GtkWidget *collapse_image;
    GdkPixbuf *collapse_icon; // the drawing, without the color of the theme
    ddb_mediasource_source_t *source;
    char *search_text;
    int listener_id;
    GtkTreeIter root_iter;
    GtkTreeStore *store;
    ddb_medialib_item_t *item_tree;
    gboolean is_reloading;
    gboolean has_changed_selection;
    MlCellRendererPixbufDelegate pixbuf_cell_delegate;
    GtkTreeViewColumn *column;

    GdkPixbuf *folder_icon;
    int reload_index;
    int64_t artwork_source_id;
    dispatch_queue_t background_queue;

    int art_mode;

    // Rows which already requested artwork since the last reload, including those without any,
    // so redrawing doesn't query the artwork plugin again.
    GHashTable *art_requested;
} w_medialib_viewer_t;

// The data of the tree store which points to the w_medialib_viewer_t, while it exists
static const char _owner_key[] = "medialibviewer";

// The widget which has shown the context menu last. The track properties window can stay open after it's destroyed,
// then this is NULL.
static w_medialib_viewer_t *_context_menu_owner;

enum {
    COL_ICON,
    COL_TITLE,
    COL_TRACK,
    COL_ITEM,
    COL_PATH,
};

static ml_tree_view_t
_tree_view (w_medialib_viewer_t *mlv);
static void
_setup_columns (w_medialib_viewer_t *mlv);
static void
_covermanager_did_reset (void *user_data);

// With fill_later, each group only gets an empty placeholder row, and its rows are added when it's
// expanded, in _treeview_test_expand_row.
static void
_add_items (
    w_medialib_viewer_t *mlv,
    GtkTreeIter *iter,
    const ddb_medialib_item_t *item,
    GtkTreePath *parent_path,
    gboolean fill_later) {
    if (item == NULL) {
        return;
    }
    GtkTreeStore *store = mlv->store;

    const ddb_medialib_item_t *child_item = plugin->tree_item_get_children (item);
    int index = 0;
    while (child_item != NULL) {
        GtkTreeIter child;
        GtkTreePath *path = gtk_tree_path_copy (parent_path);
        gtk_tree_path_append_index (path, index++);

        int child_numchildren = plugin->tree_item_get_children_count (child_item);
        const char *item_text = plugin->tree_item_get_text (child_item);
        char *text = NULL;
        if (child_numchildren > 0) {
            size_t len = strlen (item_text) + 20;
            text = malloc (len);
            snprintf (text, len, "%s (%d)", item_text, child_numchildren);
        }
        gchar *strpath = gtk_tree_path_to_string (path);

        // Set all columns in one call: each change signal makes GtkTreeStore compute the row's path,
        // which walks the preceding siblings of the row and of each of its ancestors.
        gtk_tree_store_insert_with_values (
            store,
            &child,
            iter,
            -1,
            COL_TITLE,
            text != NULL ? text : item_text,
            COL_TRACK,
            plugin->tree_item_get_track (child_item),
            COL_ITEM,
            child_item,
            COL_PATH,
            strpath,
            -1);
        free (text);
        g_free (strpath);

        const ddb_medialib_item_t *child_children = plugin->tree_item_get_children (child_item);
        if (child_children != NULL) {
            if (fill_later) {
                GtkTreeIter placeholder;
                gtk_tree_store_append (store, &placeholder, &child);
            }
            else {
                _add_items (mlv, &child, child_item, path, FALSE);
            }
        }

        gtk_tree_path_free (path);

        child_item = plugin->tree_item_get_next (child_item);
    }
}

static gboolean
_medialib_state_did_change (void *user_data) {
    w_medialib_viewer_t *mlv = user_data;
    ddb_mediasource_state_t state = plugin->scanner_state (mlv->source);
    int enabled = plugin->is_source_enabled (mlv->source);
    GtkTreeStore *store = mlv->store;
    switch (state) {
    case DDB_MEDIASOURCE_STATE_IDLE:
        if (enabled) {
            char text[200];
            int count = 0;
            if (mlv->item_tree != NULL) {
                count = plugin->tree_item_get_children_count (mlv->item_tree);
            }
            snprintf (text, sizeof (text), "%s (%d)", _ ("All Music"), mlv->item_tree ? count : 0);
            gtk_tree_store_set (store, &mlv->root_iter, COL_TITLE, text, -1);
        }
        else {
            gtk_tree_store_set (store, &mlv->root_iter, COL_TITLE, _ ("Media library is disabled"), -1);
        }
        break;
    case DDB_MEDIASOURCE_STATE_LOADING:
        gtk_tree_store_set (store, &mlv->root_iter, COL_TITLE, _ ("Loading…"), -1);
        break;
    case DDB_MEDIASOURCE_STATE_SCANNING:
        gtk_tree_store_set (store, &mlv->root_iter, COL_TITLE, _ ("Scanning…"), -1);
        break;
    case DDB_MEDIASOURCE_STATE_INDEXING:
        gtk_tree_store_set (store, &mlv->root_iter, COL_TITLE, _ ("Indexing…"), -1);
        break;
    case DDB_MEDIASOURCE_STATE_SAVING:
        gtk_tree_store_set (store, &mlv->root_iter, COL_TITLE, _ ("Saving…"), -1);
        break;
    }

    return FALSE;
}

// The selected filter, or the first one
static scriptableItem_t *
_current_preset (w_medialib_viewer_t *mlv) {
    scriptableItem_t *presets = plugin->get_queries_scriptable (mlv->source);
    if (presets == NULL) {
        return NULL;
    }
    scriptableModel_t *model = gtkui_medialib_get_model ();
    scriptableItem_t *preset = NULL;
    char *name = scriptableModelGetAPI (model)->get_active_name (model);
    if (name) {
        preset = scriptableItemSubItemForName (presets, name);
    }
    free (name);
    return preset != NULL ? preset : scriptableItemChildren (presets);
}

static int
_preset_collapses_search_results (scriptableItem_t *preset) {
    return preset != NULL
        && scriptableItemPropertyValueForKey (preset, SCRIPTABLE_TFQUERY_COLLAPSE_SEARCH_RESULTS) != NULL;
}

static void
_collapse_button_did_toggle (GtkToggleButton *button, gpointer user_data);

// Shows the state in the button, which is not a click of the user
static void
_set_collapse_button_state (w_medialib_viewer_t *mlv, gboolean active) {
    g_signal_handlers_block_by_func (mlv->collapse_button, _collapse_button_did_toggle, mlv);
    gtk_toggle_button_set_active (mlv->collapse_button, active);
    g_signal_handlers_unblock_by_func (mlv->collapse_button, _collapse_button_did_toggle, mlv);
}

// Frees the shown items, and adds the rows of the new ones
static void
_replace_rows (void *ctx) {
    w_medialib_viewer_t *mlv = ctx;

    // populate the tree
    mlv->reload_index++;
    g_hash_table_remove_all (mlv->art_requested);

    GtkTreeStore *store = mlv->store;

    if (mlv->item_tree != NULL) {
        plugin->free_item_tree (mlv->source, mlv->item_tree);
        mlv->item_tree = NULL;
    }

    if (plugin->get_queries_scriptable (mlv->source)) {
        mlv->item_tree = plugin->create_item_tree (mlv->source, _current_preset (mlv), mlv->search_text);
    }

    // clear
    GtkTreeIter iter;
    if (gtk_tree_model_iter_children (GTK_TREE_MODEL (store), &iter, &mlv->root_iter)) {
        while (gtk_tree_store_remove (store, &iter))
            ;
    }

    GtkTreePath *root_path = gtk_tree_path_new_from_indices (0, -1);
    // Search results are expanded with open_all, which doesn't emit test-expand-row for the
    // rows it expands, so add all their rows now.
    _add_items (mlv, &mlv->root_iter, mlv->item_tree, root_path, mlv->search_text == NULL);

    gtk_tree_view_expand_row (mlv->tree, root_path, FALSE);
    gtk_tree_path_free (root_path);

    _medialib_state_did_change (mlv);
}

// save_changes: whether to keep what the user has selected and expanded since the last reload, which is not wanted
// after a changed search text
static void
_reload_content (w_medialib_viewer_t *mlv, gboolean save_changes) {
    ml_tree_view_t view = _tree_view (mlv);
    int collapse = _preset_collapses_search_results (_current_preset (mlv));
    _set_collapse_button_state (mlv, collapse);
    // The signals of the tree which come from the reload are not changes of the user
    mlv->is_reloading = TRUE;
    ml_tree_state_reload (
        &view,
        plugin,
        mlv->source,
        &mlv->root_iter,
        mlv->search_text != NULL,
        collapse,
        save_changes ? &mlv->has_changed_selection : NULL,
        _replace_rows);
    mlv->is_reloading = FALSE;
}

// Opens or closes the shown results of a search, without making the tree again
static void
_apply_collapse_search_results (w_medialib_viewer_t *mlv, int collapse) {
    if (mlv->search_text == NULL) {
        return;
    }
    ml_tree_view_t view = _tree_view (mlv);
    int has_changes = mlv->has_changed_selection;
    mlv->is_reloading = TRUE;
    ml_tree_state_set_collapse_search_results (
        &view,
        plugin,
        mlv->source,
        &mlv->root_iter,
        collapse,
        &has_changes);
    mlv->has_changed_selection = has_changes;
    mlv->is_reloading = FALSE;
}

static void
_collapse_button_did_toggle (GtkToggleButton *button, gpointer user_data) {
    w_medialib_viewer_t *mlv = user_data;
    scriptableItem_t *preset = _current_preset (mlv);
    if (preset == NULL) {
        return;
    }
    int collapse = gtk_toggle_button_get_active (button);
    scriptableItemSetPropertyValueForKey (preset, collapse ? "1" : NULL, SCRIPTABLE_TFQUERY_COLLAPSE_SEARCH_RESULTS);
    scriptableItemSave (scriptableItemParent (preset));

    _apply_collapse_search_results (mlv, collapse);

    // for the other media library widgets
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

static gboolean
_medialib_content_did_change (void *user_data) {
    w_medialib_viewer_t *mlv = user_data;
    if (plugin == NULL) {
        return FALSE;
    }
    _reload_content (mlv, TRUE);
    return FALSE;
}

static void
_medialib_listener (ddb_mediasource_event_type_t event, void *user_data) {
    switch (event) {
    case DDB_MEDIASOURCE_EVENT_CONTENT_DID_CHANGE:
        g_idle_add (_medialib_content_did_change, user_data);
        break;
    case DDB_MEDIASOURCE_EVENT_STATE_DID_CHANGE:
    case DDB_MEDIASOURCE_EVENT_ENABLED_DID_CHANGE:
        g_idle_add (_medialib_state_did_change, user_data);
        break;
    default:
        break;
    }
}

static gboolean
_selection_func (
    GtkTreeSelection *selection,
    GtkTreeModel *model,
    GtkTreePath *path,
    gboolean path_currently_selected,
    gpointer data) {
    gint *indices = gtk_tree_path_get_indices (path);

    int count = gtk_tree_path_get_depth (path);

    // don't select root
    if (count == 1 && indices[0] == 0) {
        return FALSE;
    }

    return TRUE;
}

// The callbacks of ml_tree_view_t; a row is a GtkTreeIter

static const ddb_medialib_item_t *
_row_item (void *ctx, void *row) {
    w_medialib_viewer_t *mlv = ctx;
    GValue value = { 0 };
    gtk_tree_model_get_value (GTK_TREE_MODEL (mlv->store), row, COL_ITEM, &value);
    const ddb_medialib_item_t *item = g_value_get_pointer (&value);
    g_value_unset (&value);
    return item;
}

static void
_foreach_child (void *ctx, void *row, void (*callback) (void *data, void *child), void *data) {
    w_medialib_viewer_t *mlv = ctx;
    GtkTreeModel *model = GTK_TREE_MODEL (mlv->store);
    GtkTreeIter child;
    if (gtk_tree_model_iter_children (model, &child, row)) {
        do {
            callback (data, &child);
        } while (gtk_tree_model_iter_next (model, &child));
    }
}

static int
_is_row_selected (void *ctx, void *row) {
    w_medialib_viewer_t *mlv = ctx;
    return gtk_tree_selection_iter_is_selected (gtk_tree_view_get_selection (mlv->tree), row);
}

static int
_is_row_expanded (void *ctx, void *row) {
    w_medialib_viewer_t *mlv = ctx;
    GtkTreePath *path = gtk_tree_model_get_path (GTK_TREE_MODEL (mlv->store), row);
    int expanded = gtk_tree_view_row_expanded (mlv->tree, path);
    gtk_tree_path_free (path);
    return expanded;
}

static void
_select_row (void *ctx, void *row) {
    w_medialib_viewer_t *mlv = ctx;
    gtk_tree_selection_select_iter (gtk_tree_view_get_selection (mlv->tree), row);
}

static void
_set_row_expanded (void *ctx, void *row, int expanded) {
    w_medialib_viewer_t *mlv = ctx;
    GtkTreePath *path = gtk_tree_model_get_path (GTK_TREE_MODEL (mlv->store), row);
    if (expanded) {
        gtk_tree_view_expand_row (mlv->tree, path, FALSE);
    }
    else {
        gtk_tree_view_collapse_row (mlv->tree, path);
    }
    gtk_tree_path_free (path);
}

static void
_expand_all (void *ctx, void *row) {
    w_medialib_viewer_t *mlv = ctx;
    GtkTreePath *path = gtk_tree_model_get_path (GTK_TREE_MODEL (mlv->store), row);
    gtk_tree_view_expand_row (mlv->tree, path, TRUE);
    gtk_tree_path_free (path);
}

static ml_tree_view_t
_tree_view (w_medialib_viewer_t *mlv) {
    ml_tree_view_t view = {
        .ctx = mlv,
        .row_item = _row_item,
        .foreach_child = _foreach_child,
        .is_row_selected = _is_row_selected,
        .is_row_expanded = _is_row_expanded,
        .select_row = _select_row,
        .set_row_expanded = _set_row_expanded,
        .expand_all = _expand_all,
    };
    return view;
}

static void
_save_tree_state (w_medialib_viewer_t *mlv) {
    if (mlv->is_reloading) {
        return;
    }
    ml_tree_view_t view = _tree_view (mlv);
    ml_tree_state_save (&view, plugin, mlv->source, &mlv->root_iter, mlv->search_text != NULL);
}

static void
_selection_did_change (GtkTreeSelection *self, w_medialib_viewer_t *mlv) {
    if (!mlv->is_reloading) {
        mlv->has_changed_selection = TRUE;
    }
}

static void
_row_did_collapse_expand (GtkTreeView *self, GtkTreeIter *iter, GtkTreePath *path, w_medialib_viewer_t *mlv) {
    if (!mlv->is_reloading) {
        mlv->has_changed_selection = TRUE;
    }
}

static void
_scriptableSelectSelectionDidChange (gtkScriptableSelectViewController_t *vc, scriptableItem_t *item, void *context) {
    w_medialib_viewer_t *mlv = context;

    _reload_content (mlv, TRUE);
}

static void
_scriptableSelectScriptableDidChange (
    gtkScriptableSelectViewController_t *view_controller,
    gtkScriptableChange_t change_type,
    void *context) {
    w_medialib_viewer_t *mlv = context;
    scriptableItem_t *presets = plugin->get_queries_scriptable (mlv->source);
    scriptableItemSave (presets);

    // refresh the tree
    int index = gtkScriptableSelectViewControllerIndexOfSelectedItem (mlv->selectViewController);
    scriptableItem_t *item = scriptableItemChildAtIndex (presets, (unsigned int)index);
    _scriptableSelectSelectionDidChange (mlv->selectViewController, item, context);
}

static void
w_medialib_viewer_init (struct ddb_gtkui_widget_s *w) {
    // observe medialib source
    w_medialib_viewer_t *mlv = (w_medialib_viewer_t *)w;
    if (plugin == NULL) {
        plugin = (DB_mediasource_t *)deadbeef->plug_get_for_id ("medialib");
    }
    if (plugin == NULL) {
        return;
    }

    mlv->source = gtkui_medialib_get_source ();
    mlv->listener_id = plugin->add_listener (mlv->source, _medialib_listener, mlv);

    scriptableItem_t *presets = plugin->get_queries_scriptable (mlv->source);

    mlv->scriptableSelectDelegate.selection_did_change = _scriptableSelectSelectionDidChange;
    mlv->scriptableSelectDelegate.scriptable_did_change = _scriptableSelectScriptableDidChange;
    gtkScriptableSelectViewControllerSetScriptable (mlv->selectViewController, presets);
    gtkScriptableSelectViewControllerSetModel (mlv->selectViewController, gtkui_medialib_get_model ());
    gtkScriptableSelectViewControllerSetDelegate (mlv->selectViewController, &mlv->scriptableSelectDelegate, mlv);

    // Root node
    GtkTreeStore *store = mlv->store;
    gtk_tree_store_append (store, &mlv->root_iter, NULL);

    GtkTreeSelection *selection = gtk_tree_view_get_selection (mlv->tree);
    gtk_tree_selection_set_select_function (selection, _selection_func, mlv, NULL);
    g_signal_connect (selection, "changed", G_CALLBACK (_selection_did_change), w);
    g_signal_connect (mlv->tree, "row-collapsed", G_CALLBACK (_row_did_collapse_expand), w);
    g_signal_connect (mlv->tree, "row-expanded", G_CALLBACK (_row_did_collapse_expand), w);

    _reload_content (mlv, TRUE);
}

static void
w_medialib_viewer_destroy (struct ddb_gtkui_widget_s *w) {
    w_medialib_viewer_t *mlv = (w_medialib_viewer_t *)w;
    covermanager_remove_listener (covermanager_shared (), _covermanager_did_reset, mlv);
    if (mlv->background_queue != NULL) {
        dispatch_release (mlv->background_queue);
        mlv->background_queue = NULL;
    }
    if (mlv->selectViewController != NULL) {
        gtkScriptableSelectViewControllerFree (mlv->selectViewController);
    }
    if (mlv->source != NULL) {
        // Waits for a running notification, so the listener adds no idle callbacks after this
        plugin->remove_listener (mlv->source, mlv->listener_id);
    }
    // The idle callbacks which the listener and the messages added: each call removes one of them
    while (g_source_remove_by_user_data (mlv)) {
    }
    if (mlv->store != NULL) {
        // The blocks which still wait for a cover can keep the store, but they must not find the widget
        g_object_set_data (G_OBJECT (mlv->store), _owner_key, NULL);
        g_object_unref (mlv->store);
        mlv->store = NULL;
    }
    if (_context_menu_owner == mlv) {
        _context_menu_owner = NULL;
    }
    if (mlv->item_tree != NULL) {
        plugin->free_item_tree (mlv->source, mlv->item_tree);
        mlv->item_tree = NULL;
    }
    free (mlv->search_text);
    mlv->search_text = NULL;
    if (mlv->art_requested != NULL) {
        g_hash_table_destroy (mlv->art_requested);
        mlv->art_requested = NULL;
    }
    if (mlv->folder_icon) {
        g_object_unref (mlv->folder_icon);
        mlv->folder_icon = NULL;
    }
    if (mlv->collapse_icon) {
        g_object_unref (mlv->collapse_icon);
        mlv->collapse_icon = NULL;
    }
}

// The setting of the filter can be changed by another media library widget
static void
_update_collapse_search_results (w_medialib_viewer_t *mlv) {
    if (mlv->source == NULL) {
        return;
    }
    int collapse = _preset_collapses_search_results (_current_preset (mlv));
    if (collapse != gtk_toggle_button_get_active (mlv->collapse_button)) {
        _set_collapse_button_state (mlv, collapse);
        _apply_collapse_search_results (mlv, collapse);
    }
}

static gboolean
_config_did_change (void *user_data) {
    w_medialib_viewer_t *mlv = user_data;
    _update_collapse_search_results (mlv);
    int new_value = deadbeef->conf_get_int ("gtkui.show_medialib_covers", MEDIALIB_ART_FOLDERS);
    if (new_value != mlv->art_mode) {
        mlv->art_mode = new_value;
        _setup_columns (mlv);
        // Drop the loaded thumbnails, the visible cells request the ones for the new mode again
        _covermanager_did_reset (mlv);
    }
    return FALSE;
}

static int
w_medialib_viewer_message (ddb_gtkui_widget_t *w, uint32_t id, uintptr_t ctx, uint32_t p1, uint32_t p2) {
    switch (id) {
    case DB_EV_CONFIGCHANGED:
        g_idle_add (_config_did_change, w);
        break;
    }
    return 0;
}

static void
_search_text_did_change (GtkEditable *editable, gpointer user_data) {
    w_medialib_viewer_t *mlv = user_data;

    const gchar *text = gtk_entry_get_text (mlv->search_entry);

    ml_tree_view_t view = _tree_view (mlv);
    ml_tree_state_search_will_change (
        &view,
        plugin,
        mlv->source,
        &mlv->root_iter,
        mlv->search_text != NULL,
        *text != 0,
        &mlv->has_changed_selection);

    free (mlv->search_text);
    mlv->search_text = NULL;
    if (*text) {
        mlv->search_text = strdup (text);
    }

    // show the clear icon only while the entry is non-empty
    gtk_entry_set_icon_from_icon_name (
        mlv->search_entry,
        GTK_ENTRY_ICON_SECONDARY,
        *text ? "edit-clear-symbolic" : NULL);

    _reload_content (mlv, FALSE);
}

static void
_search_icon_pressed (GtkEntry *entry, GtkEntryIconPosition icon_pos, GdkEvent *event, gpointer user_data) {
    if (icon_pos == GTK_ENTRY_ICON_SECONDARY) {
        // triggers "changed", which updates the search and hides the icon
        gtk_entry_set_text (entry, "");
    }
}

// Replaces the placeholder row of a group that is about to be expanded with the group's rows.
// All of the group's rows are added, so expanding it with open_all doesn't show placeholders.
static gboolean
_treeview_test_expand_row (GtkTreeView *tree_view, GtkTreeIter *iter, GtkTreePath *path, gpointer user_data) {
    w_medialib_viewer_t *mlv = user_data;
    GtkTreeModel *model = GTK_TREE_MODEL (mlv->store);

    GtkTreeIter placeholder;
    if (!gtk_tree_model_iter_children (model, &placeholder, iter)) {
        return FALSE;
    }

    GValue value = { 0 };
    gtk_tree_model_get_value (model, &placeholder, COL_ITEM, &value);
    ddb_medialib_item_t *first_child_item = g_value_get_pointer (&value);
    g_value_unset (&value);
    if (first_child_item != NULL) {
        return FALSE; // the rows were already added
    }

    gtk_tree_model_get_value (model, iter, COL_ITEM, &value);
    ddb_medialib_item_t *item = g_value_get_pointer (&value);
    g_value_unset (&value);
    if (item == NULL) {
        return FALSE;
    }

    // The rows are added after the placeholder, so their COL_PATH is right once it's removed
    _add_items (mlv, iter, item, path, FALSE);
    gtk_tree_store_remove (mlv->store, &placeholder);
    return FALSE;
}

static int
_collect_tracks_from_item (const ddb_medialib_item_t *item, ddb_playItem_t **tracks, int append_position) {
    ddb_playItem_t *track = plugin->tree_item_get_track (item);
    if (track) {
        if (tracks != NULL) {
            ddb_playItem_t *it = deadbeef->pl_item_alloc ();
            deadbeef->pl_item_copy (it, track);
            tracks[append_position] = it;
        }
        return 1;
    }

    int count = 0;
    for (const ddb_medialib_item_t *child = plugin->tree_item_get_children (item); child != NULL;
         child = plugin->tree_item_get_next (child)) {
        count += _collect_tracks_from_item (child, tracks, append_position + count);
    }
    return count;
}

static int
_collect_tracks_from_iter (GtkTreeModel *model, GtkTreeIter *iter, ddb_playItem_t **tracks, int append_position) {
    // is it a track?
    GValue value = { 0 };
    gtk_tree_model_get_value (model, iter, COL_TRACK, &value);
    ddb_playItem_t *track = g_value_get_pointer (&value);
    g_value_unset (&value);

    if (track) {
        if (tracks != NULL) {
            ddb_playItem_t *it = deadbeef->pl_item_alloc ();
            deadbeef->pl_item_copy (it, track);
            tracks[append_position] = it;
        }
        return 1;
    }

    // A collapsed group may only have a placeholder row, so take its tracks from the medialib tree
    gtk_tree_model_get_value (model, iter, COL_ITEM, &value);
    ddb_medialib_item_t *item = g_value_get_pointer (&value);
    g_value_unset (&value);
    if (item != NULL) {
        return _collect_tracks_from_item (item, tracks, append_position);
    }

    int count = 0;
    // recurse into children
    GtkTreeIter child;
    if (gtk_tree_model_iter_children (model, &child, iter)) {
        do {
            int appended_count = _collect_tracks_from_iter (model, &child, tracks, append_position);
            count += appended_count;
            append_position += appended_count;
        } while (gtk_tree_model_iter_next (model, &child));
    }

    return count;
}

static int
_collect_selected_tracks (
    GtkTreeModel *model,
    GtkTreeSelection *selection,
    ddb_playItem_t **tracks,
    int append_position) {
    GList *selected_rows = gtk_tree_selection_get_selected_rows (selection, NULL);

    int count = 0;

    for (GList *row = selected_rows; row; row = row->next) {
        GtkTreePath *path = (GtkTreePath *)row->data;
        GtkTreeIter iter;
        if (!gtk_tree_model_get_iter (model, &iter, path)) {
            gtk_tree_path_free (path);
            continue;
        }

        int appended_count = _collect_tracks_from_iter (model, &iter, tracks, append_position);
        count += appended_count;
        append_position += appended_count;
        gtk_tree_path_free (path);
    }

    g_list_free (selected_rows);
    return count;
}

static int
_append_tracks_to_playlist (ddb_playItem_t **tracks, int count, ddb_playlist_t *plt, int replace) {
    if (deadbeef->plt_add_files_begin (plt, -1) < 0) {
        return 0;
    }
    if (replace) {
        deadbeef->plt_clear (plt);
    }
    ddb_undo->group_begin ();

    ddb_playItem_t *prev = deadbeef->plt_get_tail_item (plt, PL_MAIN);
    for (int i = 0; i < count; i++) {
        ddb_playItem_t *it = deadbeef->pl_item_alloc ();
        deadbeef->pl_item_copy (it, tracks[i]);
        deadbeef->plt_insert_item (plt, prev, it);
        if (prev != NULL) {
            deadbeef->pl_item_unref (prev);
        }
        prev = it;
    }

    ddb_undo->group_end ();
    ddb_undo->set_action_name (_("Add Files"));

    if (prev != NULL) {
        deadbeef->pl_item_unref (prev);
    }
    prev = NULL;
    deadbeef->plt_add_files_end (plt, -1);
    return count;
}

static ddb_playlist_t *
_get_target_playlist (void) {
    ddb_playlist_t *plt = NULL;
    if (deadbeef->conf_get_int ("cli_add_to_specific_playlist", 1)) {
        char str[200];
        deadbeef->conf_get_str ("cli_add_playlist_name", _ ("Default"), str, sizeof (str));
        plt = deadbeef->plt_find_by_name (str);
        if (plt == NULL) {
            plt = deadbeef->plt_append (str);
        }
    }
    return plt;
}

static void
_treeview_row_did_activate (GtkTreeView *self, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data) {
    w_medialib_viewer_t *mlv = user_data;

    GtkTreeModel *model = GTK_TREE_MODEL (mlv->store);
    GtkTreeIter iter;
    if (!gtk_tree_model_get_iter (model, &iter, path)) {
        return;
    }

    ddb_playlist_t *curr_plt = _get_target_playlist ();
    if (curr_plt == NULL) {
        return;
    }

    deadbeef->plt_set_curr (curr_plt);

    GtkTreeSelection *selection = gtk_tree_view_get_selection (self);

    // count selected tracks
    int count = _collect_selected_tracks (model, selection, NULL, 0);

    if (count > 0) {
        // create array of tracks
        ddb_playItem_t **tracks = NULL;
        tracks = calloc (count, sizeof (ddb_playItem_t *));
        _collect_selected_tracks (model, selection, tracks, 0);

        int added = _append_tracks_to_playlist (tracks, count, curr_plt, 1);

        for (int i = 0; i < count; i++) {
            deadbeef->pl_item_unref (tracks[i]);
        }

        free (tracks);

        if (added > 0) {
            deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
            deadbeef->sendmessage (DB_EV_PLAY_NUM, 0, 0, 0);
        }
    }
    else {
        _append_tracks_to_playlist (NULL, 0, curr_plt, 1);
    }

    deadbeef->plt_unref (curr_plt);
}

static gboolean
_select_at_position (GtkTreeView *treeview, gint x, gint y) {
    GtkTreeSelection *selection = gtk_tree_view_get_selection (treeview);
    GtkTreeModel *model = gtk_tree_view_get_model (treeview);

    GtkTreePath *path;
    if (!gtk_tree_view_get_path_at_pos (treeview, x, y, &path, NULL, NULL, NULL)) {
        gtk_tree_selection_unselect_all (selection);
        return FALSE;
    }

    GtkTreeIter iter;
    gtk_tree_model_get_iter (model, &iter, path);
    if (!gtk_tree_selection_iter_is_selected (selection, &iter)) {
        gtk_tree_selection_unselect_all (selection);
        gtk_tree_selection_select_path (selection, path);
    }
    gtk_tree_path_free (path);
    return TRUE;
}

static void
_refresh_mediasource(w_medialib_viewer_t *mlv) {
    if (mlv->has_changed_selection) {
        _save_tree_state (mlv);
        mlv->has_changed_selection = FALSE;
    }

    plugin->refresh (mlv->source);
}

static void
_trkproperties_did_change_tracks (void *user_data) {
    if (_context_menu_owner != NULL) {
        _refresh_mediasource (_context_menu_owner);
    }
}

static void
_trkproperties_did_delete_files (void *user_data, int cancelled) {
    if (!cancelled) {
        _trkproperties_did_change_tracks (user_data);
    }
}

static trkproperties_delegate_t _trkproperties_delegate = {
    .trkproperties_did_update_tracks = _trkproperties_did_change_tracks,
    .trkproperties_did_reload_metadata = _trkproperties_did_change_tracks,
    .trkproperties_did_delete_files = _trkproperties_did_delete_files,
};

gboolean
_treeview_row_mousedown (GtkWidget *self, GdkEventButton *event, gpointer user_data) {
    if (w_get_design_mode ()) {
        return FALSE;
    }

    if (event->type != GDK_BUTTON_PRESS || (event->button != 3 && event->button != 2)) {
        return FALSE;
    }

    w_medialib_viewer_t *mlv = user_data;
    GtkTreeModel *model = GTK_TREE_MODEL (mlv->store);
    GtkTreeSelection *selection = gtk_tree_view_get_selection (mlv->tree);

    if (!_select_at_position (mlv->tree, event->x, event->y)) {
        return FALSE;
    }

    // count selected tracks
    int count = _collect_selected_tracks (model, selection, NULL, 0);

    // create array of tracks
    ddb_playItem_t **tracks = NULL;
    if (count == 0) {
        return TRUE;
    }

    tracks = calloc (count, sizeof (ddb_playItem_t *));
    _collect_selected_tracks (model, selection, tracks, 0);

    // context menu
    if (event->button == 3) {
        _context_menu_owner = mlv;

        ddb_playlist_t *plt = deadbeef->plt_alloc ("MediaLib Action Playlist");

        ddb_playItem_t *after = NULL;
        for (int i = 0; i < count; i++) {
            after = deadbeef->plt_insert_item (plt, after, tracks[i]);
        }
        deadbeef->plt_select_all (plt);

        list_context_menu_with_dynamic_track_list (plt, &_trkproperties_delegate);

        deadbeef->plt_unref (plt);
    }

    // append to playlist
    else if (event->button == 2 && count > 0) {
        ddb_playlist_t *curr_plt = _get_target_playlist ();
        if (curr_plt != NULL) {
            deadbeef->plt_set_curr (curr_plt);
            _append_tracks_to_playlist (tracks, count, curr_plt, 0);
            deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
        }
    }
    for (int i = 0; i < count; i++) {
        deadbeef->pl_item_unref (tracks[i]);
    }
    free (tracks);

    return TRUE;
}

static void
_configure_did_activate (GtkButton *self, gpointer user_data) {
    prefwin_run (PREFWIN_TAB_INDEX_MEDIALIB);
}

static void
_drag_data_get (GtkWidget *widget, GdkDragContext *context, GtkSelectionData *selection_data, guint info, guint time) {
    GtkTreeModel *model = GTK_TREE_MODEL (gtk_tree_view_get_model (GTK_TREE_VIEW (widget)));
    GtkTreeSelection *selection = gtk_tree_view_get_selection (GTK_TREE_VIEW (widget));

    int count = _collect_selected_tracks (model, selection, NULL, 0);
    if (count == 0) {
        return;
    }
    ddb_playItem_t **tracks = calloc (count, sizeof (ddb_playItem_t *));
    _collect_selected_tracks (model, selection, tracks, 0);

    GdkAtom type = gtk_selection_data_get_target (selection_data);
    gtk_selection_data_set (
        selection_data,
        type,
        sizeof (void *) * 8,
        (const guchar *)tracks,
        count * sizeof (ddb_playItem_t *));

    free (tracks);
    tracks = NULL;
}

static gboolean
_reset_icon (GtkTreeModel *model, GtkTreePath *path, GtkTreeIter *iter, gpointer data) {
    gtk_tree_store_set (GTK_TREE_STORE (model), iter, COL_ICON, NULL, -1);
    return FALSE;
}

// Called on the main thread, after the covermanager has dropped its cached covers.
static void
_covermanager_did_reset (void *user_data) {
    w_medialib_viewer_t *mlv = user_data;

    // Ignore the covers which are still being loaded or scaled with the old settings
    mlv->reload_index++;
    g_hash_table_remove_all (mlv->art_requested);

    // The cells request the covers again when they become visible
    gtk_tree_model_foreach (GTK_TREE_MODEL (mlv->store), _reset_icon, NULL);
    gtk_widget_queue_draw (GTK_WIDGET (mlv->tree));
}

// The widget can be destroyed while a cover is being loaded or scaled. The blocks keep a reference to the tree store
// instead of using the widget, and find the widget through it, on the main thread only.
static void
_receive_cover (w_medialib_viewer_t *mlv, GtkTreePath *path, GdkPixbuf *img) {
    int reload_index = mlv->reload_index;
    GtkTreeStore *store = g_object_ref (mlv->store);
    g_object_ref (img);
    dispatch_async (mlv->background_queue, ^{
        // scale
        GtkAllocation a;
        a.x = 0;
        a.y = 0;
        a.width = ML_CELL_RENDERER_PIXBUF_SIZE;
        a.height = ML_CELL_RENDERER_PIXBUF_SIZE;
        GdkPixbuf *scaled_img = covermanager_create_scaled_image (covermanager_shared (), img, a);

        gtkui_dispatch_on_main (^{
            GtkTreeIter iter;
            w_medialib_viewer_t *owner = g_object_get_data (G_OBJECT (store), _owner_key);
            // The tree was reloaded, or the covers were reset, while the cover was being scaled
            if (owner != NULL && reload_index == owner->reload_index
                && gtk_tree_model_get_iter (GTK_TREE_MODEL (store), &iter, path)) {
                gtk_tree_store_set (store, &iter, COL_ICON, scaled_img, -1);
            }
            g_object_unref (store);
            g_object_unref (scaled_img);
            gtk_tree_path_free (path);
            g_object_unref (img);
        });
    });
}

// Returns the first track of the album that the given track belongs to, so that all tracks of an album
// request the same cover and the cover manager loads the image once per album instead of once per track.
static ddb_playItem_t *
_first_track_for_any_album_track (GtkTreeModel *model, GtkTreeIter *leaf, ddb_playItem_t *track) {
    GtkTreeIter parent, first;
    if (!gtk_tree_model_iter_parent (model, &parent, leaf) || !gtk_tree_model_iter_children (model, &first, &parent)) {
        return track;
    }
    GValue value = { 0 };
    gtk_tree_model_get_value (model, &first, COL_TRACK, &value);
    ddb_playItem_t *first_track = g_value_get_pointer (&value);
    g_value_unset (&value);
    if (first_track == NULL || first_track == track) {
        return track;
    }
    deadbeef->pl_lock ();
    const char *a = deadbeef->pl_find_meta (track, "album");
    const char *b = deadbeef->pl_find_meta (first_track, "album");
    int same = a != NULL && b != NULL && !strcmp (a, b);
    deadbeef->pl_unlock ();
    return same ? first_track : track;
}

static GdkPixbuf *
_pixbuf_cell_did_become_visible (void *ctx, const char *pathstr) {
    if (pathstr == NULL) {
        return NULL;
    }
    GtkTreePath *path = gtk_tree_path_new_from_string (pathstr);
    if (path == NULL) {
        return NULL;
    }

    w_medialib_viewer_t *mlv = ctx;
    if (mlv->is_reloading) {
        gtk_tree_path_free (path);
        return NULL;
    }
    GtkTreeModel *model = GTK_TREE_MODEL (mlv->store);

    GtkTreeIter iter;
    if (!gtk_tree_model_get_iter (model, &iter, path)) {
        gtk_tree_path_free (path);
        return NULL;
    }
    gboolean is_folder = gtk_tree_model_iter_has_child (model, &iter);
    ddb_playItem_t *folder_track = NULL;
    if (is_folder) {
        if (!_art_mode_shows_folders (mlv->art_mode)) {
            gtk_tree_path_free (path);
            return mlv->folder_icon;
        }
        // The folder's first child row may be a placeholder, so take the first child from the medialib tree
        GValue value = { 0 };
        gtk_tree_model_get_value (model, &iter, COL_ITEM, &value);
        ddb_medialib_item_t *item = g_value_get_pointer (&value);
        g_value_unset (&value);
        const ddb_medialib_item_t *first_child = item != NULL ? plugin->tree_item_get_children (item) : NULL;
        if (first_child != NULL) {
            folder_track = plugin->tree_item_get_track (first_child);
        }
    }
    else if (!_art_mode_shows_tracks (mlv->art_mode)) {
        gtk_tree_path_free (path);
        return NULL; // leaf
    }

    if (g_hash_table_lookup (mlv->art_requested, pathstr) != NULL) {
        gtk_tree_path_free (path);
        return is_folder ? mlv->folder_icon : NULL;
    }
    g_hash_table_insert (mlv->art_requested, g_strdup (pathstr), GINT_TO_POINTER (1));

    ddb_playItem_t *track = folder_track;
    if (!is_folder) {
        GValue value = { 0 };
        gtk_tree_model_get_value (model, &iter, COL_TRACK, &value);
        track = g_value_get_pointer (&value);
        g_value_unset (&value);
        if (track != NULL) {
            track = _first_track_for_any_album_track (model, &iter, track);
        }
    }

    if (track == NULL || mlv->artwork_source_id == 0) {
        gtk_tree_path_free (path);
        return is_folder ? mlv->folder_icon : NULL;
    }

    // The path is owned by the completion block, and is freed by it, or by _receive_cover.
    int64_t reload_index = mlv->reload_index;
    GtkTreeStore *store = g_object_ref (mlv->store);
    GdkPixbuf *cached_cover = covermanager_cover_for_track_no_default (
        covermanager_shared (),
        track,
        mlv->artwork_source_id,
        ^(GdkPixbuf *img) {
            w_medialib_viewer_t *owner = g_object_get_data (G_OBJECT (store), _owner_key);
            if (owner != NULL && reload_index == owner->reload_index && img != NULL) {
                _receive_cover (owner, path, img);
            }
            else {
                gtk_tree_path_free (path);
            }
            g_object_unref (store);
        });

    if (cached_cover != NULL) {
        // The completion block won't be called, and the cover is returned retained
        g_object_unref (store);
        _receive_cover (mlv, path, cached_cover);
        g_object_unref (cached_cover);
    }
    return is_folder ? mlv->folder_icon : NULL;
}

static void
_setup_columns (w_medialib_viewer_t *mlv) {
    if (mlv->column != NULL) {
        gtk_tree_view_remove_column (mlv->tree, mlv->column);
        mlv->column = NULL;
    }

    GtkCellRenderer *rend_text = gtk_cell_renderer_text_new ();

    GtkTreeViewColumn *col = gtk_tree_view_column_new ();
    mlv->column = col;
    gtk_tree_view_append_column (mlv->tree, col);
    gtk_tree_view_column_set_sizing (col, GTK_TREE_VIEW_COLUMN_AUTOSIZE);
    if (mlv->art_mode != MEDIALIB_ART_NONE) {
        GtkCellRenderer *rend_pixbuf = GTK_CELL_RENDERER (ml_cell_renderer_pixbuf_new (&mlv->pixbuf_cell_delegate));
        gtk_tree_view_column_pack_start (col, rend_pixbuf, FALSE);
        gtk_tree_view_column_add_attribute (col, rend_pixbuf, "path", COL_PATH);
        gtk_tree_view_column_add_attribute (col, rend_pixbuf, "pixbuf", COL_ICON);
    }

    gtk_tree_view_column_pack_start (col, rend_text, FALSE);
    gtk_tree_view_column_add_attribute (col, rend_text, "text", COL_TITLE);

}

// Draws the icon in the text color of the button, so that it fits light and dark themes
static void
_tint_collapse_icon (w_medialib_viewer_t *mlv) {
    if (mlv->collapse_icon == NULL) {
        return;
    }
#if GTK_CHECK_VERSION(3, 0, 0)
    GdkRGBA color;
    gtk_style_context_get_color (
        gtk_widget_get_style_context (mlv->collapse_image),
        gtk_widget_get_state_flags (mlv->collapse_image),
        &color);
    guchar red = color.red * 255;
    guchar green = color.green * 255;
    guchar blue = color.blue * 255;
#else
    GdkColor color = gtk_widget_get_style (mlv->collapse_image)->fg[GTK_WIDGET_STATE (mlv->collapse_image)];
    guchar red = color.red >> 8;
    guchar green = color.green >> 8;
    guchar blue = color.blue >> 8;
#endif
    GdkPixbuf *pixbuf = gdk_pixbuf_add_alpha (mlv->collapse_icon, FALSE, 0, 0, 0);
    int width = gdk_pixbuf_get_width (pixbuf);
    int height = gdk_pixbuf_get_height (pixbuf);
    for (int y = 0; y < height; y++) {
        guchar *pixel = gdk_pixbuf_get_pixels (pixbuf) + y * gdk_pixbuf_get_rowstride (pixbuf);
        for (int x = 0; x < width; x++, pixel += 4) {
            pixel[0] = red;
            pixel[1] = green;
            pixel[2] = blue;
        }
    }
    gtk_image_set_from_pixbuf (GTK_IMAGE (mlv->collapse_image), pixbuf);
    g_object_unref (pixbuf);
}

static void
_add_collapse_button (w_medialib_viewer_t *mlv, GtkWidget *box) {
    const char *title = _("Show only top groups in search results");

    mlv->collapse_button = GTK_TOGGLE_BUTTON (gtk_toggle_button_new ());
    GtkWidget *button = GTK_WIDGET (mlv->collapse_button);
    gtk_widget_set_tooltip_text (button, title);
    atk_object_set_name (gtk_widget_get_accessible (button), title);

    mlv->collapse_image = gtk_image_new ();
    mlv->collapse_icon = create_pixbuf ("btnCollapseTemplate.png");
    gtk_widget_show (mlv->collapse_image);
    gtk_container_add (GTK_CONTAINER (button), mlv->collapse_image);
#if GTK_CHECK_VERSION(3, 0, 0)
    g_signal_connect_swapped (mlv->collapse_image, "style-updated", G_CALLBACK (_tint_collapse_icon), mlv);
    g_signal_connect_swapped (mlv->collapse_image, "state-flags-changed", G_CALLBACK (_tint_collapse_icon), mlv);
#else
    g_signal_connect_swapped (mlv->collapse_image, "style-set", G_CALLBACK (_tint_collapse_icon), mlv);
    g_signal_connect_swapped (mlv->collapse_image, "state-changed", G_CALLBACK (_tint_collapse_icon), mlv);
#endif
    _tint_collapse_icon (mlv);

    gtk_widget_show (button);
    gtk_box_pack_start (GTK_BOX (box), button, FALSE, FALSE, 0);
}

ddb_gtkui_widget_t *
w_medialib_viewer_create (void) {
    w_medialib_viewer_t *w = calloc (1, sizeof (w_medialib_viewer_t));

    w->base.widget = gtk_event_box_new ();
    w->base.init = w_medialib_viewer_init;
    w->base.destroy = w_medialib_viewer_destroy;
    w->base.message = w_medialib_viewer_message;

    w->art_mode = deadbeef->conf_get_int ("gtkui.show_medialib_covers", MEDIALIB_ART_FOLDERS);
    w->art_requested = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);

    gtk_widget_set_can_focus (w->base.widget, FALSE);

    DB_mediasource_t *plugin = (DB_mediasource_t *)deadbeef->plug_get_for_id ("medialib");
    if (plugin == NULL) {
        GtkWidget *label = gtk_label_new (_ ("Media Library plugin is unavailable."));
        gtk_widget_show (label);
        gtk_container_add (GTK_CONTAINER (w->base.widget), label);
        return (ddb_gtkui_widget_t *)w;
    }

    GtkWidget *vbox = gtk_vbox_new (FALSE, 0);
    gtk_widget_show (vbox);
    gtk_container_add (GTK_CONTAINER (w->base.widget), vbox);

    GtkWidget *headerbox = gtk_vbox_new (FALSE, 8);
    gtk_widget_show (headerbox);
    gtk_box_pack_start (GTK_BOX (vbox), headerbox, FALSE, FALSE, 8);

    w->selectViewController = gtkScriptableSelectViewControllerNew ();

    GtkWidget *selectViewControllerWidget = gtkScriptableSelectViewControllerGetView (w->selectViewController);

    GtkWidget *buttons_padding_hbox = gtk_hbox_new (FALSE, 0);
    gtk_widget_show (buttons_padding_hbox);
    gtk_box_pack_start (GTK_BOX (headerbox), buttons_padding_hbox, FALSE, TRUE, 0);

    GtkWidget *buttons_container_hbox = gtk_hbox_new (FALSE, 8);
    gtk_widget_show (buttons_container_hbox);
    gtk_box_pack_start (GTK_BOX (buttons_padding_hbox), buttons_container_hbox, TRUE, TRUE, 20);
    gtk_box_pack_start (GTK_BOX (buttons_container_hbox), selectViewControllerWidget, TRUE, TRUE, 0);

    GtkWidget *configure_button = gtk_button_new_with_label (_ ("Configure"));
    gtk_widget_show (configure_button);
    gtk_box_pack_start (GTK_BOX (buttons_container_hbox), configure_button, FALSE, FALSE, 0);

    GtkWidget *search_padding_hbox = gtk_hbox_new (FALSE, 0);
    gtk_widget_show (search_padding_hbox);
    gtk_box_pack_start (GTK_BOX (headerbox), search_padding_hbox, FALSE, TRUE, 0);

    GtkWidget *search_hbox = gtk_hbox_new (FALSE, 8);
    gtk_widget_show (search_hbox);
    gtk_box_pack_start (GTK_BOX (search_padding_hbox), search_hbox, TRUE, TRUE, 20);

    w->search_entry = GTK_ENTRY (gtk_entry_new ());
#if GTK_CHECK_VERSION(3, 2, 0)
    gtk_entry_set_placeholder_text (w->search_entry, _ ("Search"));
#endif
    gtk_widget_show (GTK_WIDGET (w->search_entry));
    gtk_box_pack_start (GTK_BOX (search_hbox), GTK_WIDGET (w->search_entry), TRUE, TRUE, 0);
    _add_collapse_button (w, search_hbox);

    GtkWidget *scroll = gtk_scrolled_window_new (NULL, NULL);
    gtk_widget_set_can_focus (scroll, FALSE);
    gtk_widget_show (scroll);
    gtk_box_pack_start (GTK_BOX (vbox), scroll, TRUE, TRUE, 0);

    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type (GTK_SCROLLED_WINDOW (scroll), GTK_SHADOW_ETCHED_IN);
    w->tree = GTK_TREE_VIEW (gtk_tree_view_new ());
    gtk_tree_view_set_reorderable (GTK_TREE_VIEW (w->tree), FALSE);
    gtk_tree_view_set_enable_search (GTK_TREE_VIEW (w->tree), TRUE);
    GtkTreeSelection *sel = gtk_tree_view_get_selection (GTK_TREE_VIEW (w->tree));
    gtk_tree_selection_set_mode (sel, GTK_SELECTION_BROWSE);
    gtk_widget_show (GTK_WIDGET (w->tree));

    gtk_container_add (GTK_CONTAINER (scroll), GTK_WIDGET (w->tree));

    GtkIconTheme *icon_theme = gtk_icon_theme_get_default ();
    // NOTE: using "folder-music" icon doesn't yield a good result,
    // since it doesn't look like a folder across the icon themes.
    w->folder_icon = gtk_icon_theme_load_icon (icon_theme, "folder", ML_CELL_RENDERER_PIXBUF_SIZE, 0, NULL);
    ddb_artwork_plugin_t *artwork_plugin = (ddb_artwork_plugin_t *)deadbeef->plug_get_for_id ("artwork2");
    if (artwork_plugin != NULL) {
        w->artwork_source_id = artwork_plugin->allocate_source_id ();
    }
    covermanager_add_listener (covermanager_shared (), _covermanager_did_reset, w);
    w->pixbuf_cell_delegate.ctx = w;
    w->pixbuf_cell_delegate.cell_did_became_visible = _pixbuf_cell_did_become_visible;
    w->background_queue = dispatch_queue_create ("MedialibBackgroundQueue", NULL);

    GtkTreeStore *store = gtk_tree_store_new (
        5,
        GDK_TYPE_PIXBUF, // COL_ICON
        G_TYPE_STRING, // COL_TITLE
        G_TYPE_POINTER, // COL_TRACK
        G_TYPE_POINTER, // COL_ITEM
        G_TYPE_STRING // COL_PATH
    );
    w->store = store;
    g_object_set_data (G_OBJECT (store), _owner_key, w);

    gtk_tree_view_set_model (GTK_TREE_VIEW (w->tree), GTK_TREE_MODEL (store));

    gtk_tree_view_set_rules_hint (GTK_TREE_VIEW (w->tree), TRUE);

    _setup_columns (w);

    gtk_tree_view_set_headers_clickable (GTK_TREE_VIEW (w->tree), FALSE);
    gtk_tree_view_set_headers_visible (GTK_TREE_VIEW (w->tree), FALSE);

    GtkTreeSelection *selection = gtk_tree_view_get_selection (w->tree);
    gtk_tree_selection_set_mode (selection, GTK_SELECTION_MULTIPLE);

    g_signal_connect ((gpointer)w->search_entry, "changed", G_CALLBACK (_search_text_did_change), w);
    g_signal_connect ((gpointer)w->search_entry, "icon-press", G_CALLBACK (_search_icon_pressed), w);
    g_signal_connect ((gpointer)w->tree, "row-activated", G_CALLBACK (_treeview_row_did_activate), w);
    g_signal_connect ((gpointer)w->tree, "test-expand-row", G_CALLBACK (_treeview_test_expand_row), w);
    g_signal_connect ((gpointer)w->tree, "button_press_event", G_CALLBACK (_treeview_row_mousedown), w);
    g_signal_connect ((gpointer)configure_button, "clicked", G_CALLBACK (_configure_did_activate), w);
    g_signal_connect ((gpointer)w->collapse_button, "toggled", G_CALLBACK (_collapse_button_did_toggle), w);

    GtkTargetEntry entry = { .target = TARGET_PLAYITEM_POINTERS, .flags = GTK_TARGET_SAME_APP, .info = 0 };
    gtk_drag_source_set (GTK_WIDGET (w->tree), GDK_BUTTON1_MASK, &entry, 1, GDK_ACTION_COPY);

    g_signal_connect ((gpointer)w->tree, "drag_data_get", G_CALLBACK (_drag_data_get), w);

    w_override_signals (w->base.widget, w);

    return (ddb_gtkui_widget_t *)w;
}
