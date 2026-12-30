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


#include <stddef.h>
#include "medialibtreestate.h"

typedef struct {
    const ml_tree_view_t *view;
    DB_mediasource_t *plugin;
    ddb_mediasource_source_t *source;
    int is_searching;
} ml_tree_walk_t;

static void
_save_row (void *data, void *row) {
    ml_tree_walk_t *walk = data;
    const ml_tree_view_t *view = walk->view;

    const ddb_medialib_item_t *item = view->row_item (view->ctx, row);
    if (item != NULL) {
        int selected = view->is_row_selected (view->ctx, row);
        walk->plugin->set_tree_item_selected (walk->source, item, selected ? 1 : 0);
        // A search shows everything expanded, that's not the user's choice
        if (!walk->is_searching) {
            int expanded = view->is_row_expanded (view->ctx, row);
            walk->plugin->set_tree_item_expanded (walk->source, item, expanded ? 1 : 0);
        }
    }

    view->foreach_child (view->ctx, row, _save_row, walk);
}

static void
_restore_row (void *data, void *row) {
    ml_tree_walk_t *walk = data;
    const ml_tree_view_t *view = walk->view;

    const ddb_medialib_item_t *item = view->row_item (view->ctx, row);
    int expanded = 1; // the root row has no item, and is always expanded
    if (item != NULL) {
        int selected = walk->plugin->is_tree_item_selected (walk->source, item);

        // The widget has expanded all search results, leave them so
        if (!walk->is_searching) {
            expanded = walk->plugin->is_tree_item_expanded (walk->source, item);
            view->set_row_expanded (view->ctx, row, expanded);
        }

        if (selected) {
            view->select_row (view->ctx, row);
        }
    }

    // Rows below a collapsed row can't be expanded or selected in the view
    if (!expanded) {
        return;
    }

    view->foreach_child (view->ctx, row, _restore_row, walk);
}

void
ml_tree_state_save (
    const ml_tree_view_t *view,
    DB_mediasource_t *plugin,
    ddb_mediasource_source_t *source,
    void *row,
    int is_searching) {
    ml_tree_walk_t walk = { view, plugin, source, is_searching };
    _save_row (&walk, row);
}

void
ml_tree_state_restore (
    const ml_tree_view_t *view,
    DB_mediasource_t *plugin,
    ddb_mediasource_source_t *source,
    void *row,
    int is_searching) {
    ml_tree_walk_t walk = { view, plugin, source, is_searching };
    _restore_row (&walk, row);
}

void
ml_tree_state_reload (
    const ml_tree_view_t *view,
    DB_mediasource_t *plugin,
    ddb_mediasource_source_t *source,
    void *root_row,
    int is_searching,
    int *has_changes,
    void (*replace_rows) (void *ctx)) {
    // Save from the shown items, before they're freed; with another preset the new ones have different paths.
    // Without changes there's nothing to save, and no need to walk the whole tree.
    if (has_changes != NULL && *has_changes) {
        ml_tree_state_save (view, plugin, source, root_row, is_searching);
        *has_changes = 0;
    }
    replace_rows (view->ctx);
    ml_tree_state_restore (view, plugin, source, root_row, is_searching);
}

void
ml_tree_state_search_will_change (
    const ml_tree_view_t *view,
    DB_mediasource_t *plugin,
    ddb_mediasource_source_t *source,
    void *root_row,
    int was_searching,
    int is_searching,
    int *has_changed_selection) {
    // The state is otherwise only saved before a rescan, and the search reloads the tree
    if (!was_searching && is_searching && *has_changed_selection) {
        ml_tree_state_save (view, plugin, source, root_row, 0);
        *has_changed_selection = 0;
    }
}
