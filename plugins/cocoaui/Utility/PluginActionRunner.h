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

#import <Foundation/Foundation.h>
#include <deadbeef/deadbeef.h>

NS_ASSUME_NONNULL_BEGIN

/// Runs an action of a plugin, also one which only has the callback of the API before 1.5.
/// - Parameters:
///   - playlist: The playlist with the tracks. Not needed for `DDB_ACTION_CTX_MAIN`.
///   - track: The playing track, only needed for `DDB_ACTION_CTX_NOWPLAYING`.
void
DdbRunPluginAction (DB_plugin_action_t *action, ddb_action_context_t context, ddb_playlist_t *_Nullable playlist, ddb_playItem_t *_Nullable track);

NS_ASSUME_NONNULL_END
