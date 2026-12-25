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

#import "PluginActionRunner.h"

extern DB_functions_t *deadbeef;

// The actions of plugins with the older API are supported too
#pragma clang diagnostic ignored "-Wdeprecated-declarations"

/// The way of the plugins for the API before 1.5: the caller goes through the tracks
static void
_run_old_callback (DB_plugin_action_t *action, ddb_action_context_t context, ddb_playlist_t *plt, ddb_playItem_t *track) {
    if (context == DDB_ACTION_CTX_MAIN || (action->flags & DB_ACTION_CAN_MULTIPLE_TRACKS)) {
        action->callback (action, NULL);
        return;
    }
    if (context == DDB_ACTION_CTX_NOWPLAYING) {
        action->callback (action, track);
        return;
    }
    if (context == DDB_ACTION_CTX_PLAYLIST && (action->flags & DB_ACTION_PLAYLIST)) {
        action->callback (action, plt);
        return;
    }
    ddb_playItem_t *it = deadbeef->plt_get_first (plt, PL_MAIN);
    while (it != NULL) {
        if (context == DDB_ACTION_CTX_PLAYLIST || deadbeef->pl_is_selected (it)) {
            action->callback (action, it);
        }
        ddb_playItem_t *next = deadbeef->pl_get_next (it, PL_MAIN);
        deadbeef->pl_item_unref (it);
        it = next;
    }
}

void
DdbRunPluginAction (DB_plugin_action_t *action, ddb_action_context_t context, ddb_playlist_t *playlist, ddb_playItem_t *track) {
    if (action->callback2 != NULL) {
        action->callback2 (action, context);
    }
    else if (action->callback != NULL) {
        _run_old_callback (action, context, playlist, track);
    }
}
