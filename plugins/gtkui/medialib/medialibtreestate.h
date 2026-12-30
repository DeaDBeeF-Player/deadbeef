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


#ifndef medialibtreestate_h
#define medialibtreestate_h

#include <deadbeef/deadbeef.h>

#ifdef __cplusplus
extern "C" {
#endif

// The selected and expanded state of the media library tree: which rows of the tree get it from the medialib
// plugin, and which give it to the plugin. Separate from the widget, so that it can be tested without GTK.

// The tree as it is shown. A row is opaque: a GtkTreeIter in the widget.
typedef struct {
    void *ctx;
    // NULL for the root row, and for the placeholder of rows which weren't added yet
    const ddb_medialib_item_t *(*row_item) (void *ctx, void *row);
    void (*foreach_child) (void *ctx, void *row, void (*callback) (void *data, void *child), void *data);
    int (*is_row_selected) (void *ctx, void *row);
    int (*is_row_expanded) (void *ctx, void *row);
    void (*select_row) (void *ctx, void *row);
    void (*set_row_expanded) (void *ctx, void *row, int expanded);
    // Expands the row and all rows below it
    void (*expand_all) (void *ctx, void *row);
} ml_tree_view_t;

// Opens the rows of a search's results: all of them, or with collapse only the top groups, closed. A single top group
// is opened, down to the first level which has more than one row. All rows of the results have to be in the tree.
void
ml_tree_state_expand_search_results (const ml_tree_view_t *view, void *root_row, int collapse);

// Call during a search, when the user has changed whether only the top groups of the results are shown. The rows are
// opened and closed without replacing them, and the selection is kept.
void
ml_tree_state_set_collapse_search_results (
    const ml_tree_view_t *view,
    DB_mediasource_t *plugin,
    ddb_mediasource_source_t *source,
    void *root_row,
    int collapse,
    int *has_changes);

// Gives the state of the row and of all rows below it to the plugin.
void
ml_tree_state_save (
    const ml_tree_view_t *view,
    DB_mediasource_t *plugin,
    ddb_mediasource_source_t *source,
    void *row,
    int is_searching);

// Applies the plugin's state to the row and to the rows below it.
void
ml_tree_state_restore (
    const ml_tree_view_t *view,
    DB_mediasource_t *plugin,
    ddb_mediasource_source_t *source,
    void *row,
    int is_searching);

// Reloads the tree: replace_rows frees the shown items and adds the rows of the new ones, then the plugin's state is
// applied to them. has_changes points to the flag of the changes which the user made in the shown tree, they are
// kept across the reload. Pass NULL after a changed search text, see ml_tree_state_search_will_change.
// is_searching is for both the shown tree and the new one. collapse_search_results is for the new one, see
// ml_tree_state_expand_search_results.
void
ml_tree_state_reload (
    const ml_tree_view_t *view,
    DB_mediasource_t *plugin,
    ddb_mediasource_source_t *source,
    void *root_row,
    int is_searching,
    int collapse_search_results,
    int *has_changes,
    void (*replace_rows) (void *ctx));

// Call before the tree is reloaded for a changed search text.
void
ml_tree_state_search_will_change (
    const ml_tree_view_t *view,
    DB_mediasource_t *plugin,
    ddb_mediasource_source_t *source,
    void *root_row,
    int was_searching,
    int is_searching,
    int *has_changed_selection);

#ifdef __cplusplus
}
#endif

#endif /* medialibtreestate_h */
