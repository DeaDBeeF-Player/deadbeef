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
_count_row (void *data, void *row) {
    (*(int *)data)++;
}

static int
_count_children (const ml_tree_view_t *view, void *row) {
    int count = 0;
    view->foreach_child (view->ctx, row, _count_row, &count);
    return count;
}

// For the only row of its parent: opens it, and each only row below
static void
_open_single_group (void *data, void *row) {
    const ml_tree_view_t *view = data;
    int count = _count_children (view, row);
    if (count == 0) {
        return;
    }
    view->set_row_expanded (view->ctx, row, 1);
    if (count == 1) {
        view->foreach_child (view->ctx, row, _open_single_group, data);
    }
}

static void
_collapse_row (void *data, void *row) {
    const ml_tree_view_t *view = data;
    view->set_row_expanded (view->ctx, row, 0);
}

static void
_restore_row (void *data, void *row) {
    ml_tree_walk_t *walk = data;
    const ml_tree_view_t *view = walk->view;

    const ddb_medialib_item_t *item = view->row_item (view->ctx, row);
    int expanded = 1; // the root row has no item, and is always expanded
    if (item != NULL) {
        int selected = walk->plugin->is_tree_item_selected (walk->source, item);

        // The rows of search results are opened already, leave them so
        if (walk->is_searching) {
            expanded = view->is_row_expanded (view->ctx, row);
        }
        else {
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
    int collapse_search_results,
    int *has_changes,
    void (*replace_rows) (void *ctx)) {
    // Save from the shown items, before they're freed; with another preset the new ones have different paths.
    // Without changes there's nothing to save, and no need to walk the whole tree.
    if (has_changes != NULL && *has_changes) {
        ml_tree_state_save (view, plugin, source, root_row, is_searching);
        *has_changes = 0;
    }
    replace_rows (view->ctx);
    if (is_searching) {
        ml_tree_state_expand_search_results (view, root_row, collapse_search_results);
    }
    ml_tree_state_restore (view, plugin, source, root_row, is_searching);
}

void
ml_tree_state_expand_search_results (const ml_tree_view_t *view, void *root_row, int collapse) {
    if (!collapse) {
        view->expand_all (view->ctx, root_row);
        return;
    }
    view->set_row_expanded (view->ctx, root_row, 1);
    view->foreach_child (view->ctx, root_row, _collapse_row, (void *)view);
    if (_count_children (view, root_row) == 1) {
        view->foreach_child (view->ctx, root_row, _open_single_group, (void *)view);
    }
}

void
ml_tree_state_set_collapse_search_results (
    const ml_tree_view_t *view,
    DB_mediasource_t *plugin,
    ddb_mediasource_source_t *source,
    void *root_row,
    int collapse,
    int *has_changes) {
    // Closing rows removes the selection below them
    if (*has_changes) {
        ml_tree_state_save (view, plugin, source, root_row, 1);
        *has_changes = 0;
    }
    ml_tree_state_expand_search_results (view, root_row, collapse);
    ml_tree_state_restore (view, plugin, source, root_row, 1);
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
