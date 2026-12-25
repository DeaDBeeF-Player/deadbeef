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

#import "ActionDisplayName.h"
#import "KeyboardShortcutActions.h"
#import "Localization.h"

extern DB_functions_t *deadbeef;

// The actions of plugins with the older API are supported too
#pragma clang diagnostic ignored "-Wdeprecated-declarations"

static const int kTrackActionFlags = DB_ACTION_SINGLE_TRACK | DB_ACTION_MULTIPLE_TRACKS | DB_ACTION_CAN_MULTIPLE_TRACKS;

/// The actions of the player for which the main menu has an item of its own, which does the same.
/// (Not "play_pause": it starts the playback when stopped, which the item "Pause" doesn't.)
static const struct {
    const char *name;
    const char *selector;
} _menuCounterparts[] = {
    { "play", "playAction:" },
    { "stop", "stopAction:" },
    { "prev", "previousAction:" },
    { "next", "nextAction:" },
    { "toggle_pause", "pauseAction:" },
    { "playback_random", "playRandomAction:" },
    { "toggle_stop_after_current", "stopAfterCurrentTrackAction:" },
    { "toggle_stop_after_album", "stopAfterCurrentAlbumAction:" },
    { "toggle_stop_after_queue", "stopAfterPlaybackQueueAction:" },
    { "sort_randomize", "sortPlaylistRandom:" },
    { "sort_date", "sortPlaylistByDate:" },
    { "sort_artist", "sortPlaylistByArtist:" },
    { "sort_album", "sortPlaylistByAlbum:" },
    { "sort_tracknr", "sortPlaylistByTrackNumber:" },
    { "sort_title", "sortPlaylistByTitle:" },
    { "invert_selection", "invertSelectionAction:" },
    { "clear_playlist", "clearAction:" },
};

static BOOL
_plugin_is (DB_plugin_t *plugin, const char *id) {
    return plugin->id != NULL && !strcmp (plugin->id, id);
}

static BOOL
_is_player (DB_plugin_t *plugin) {
    return _plugin_is (plugin, "deadbeef");
}

static BOOL
_is_shell_commands (DB_plugin_t *plugin) {
    return _plugin_is (plugin, "shellexec");
}

static NSString *
_display_text (DB_plugin_t *plugin, const char *title) {
    if (plugin != NULL && _is_shell_commands (plugin)) {
        // The user wrote it: it is not translated
        NSString *text = @(title) ?: @"";
        return [text stringByReplacingOccurrencesOfString:@"\\/" withString:@"/"];
    }
    NSArray<NSString *> *path = DdbActionDisplayPath (title);
    if (path.count > 1 && (plugin == NULL || _is_player (plugin))) {
        path = [path subarrayWithRange:NSMakeRange (1, path.count - 1)]; // the group says it
    }
    return [path componentsJoinedByString:@" ▸ "];
}

static NSArray<NSNumber *> *
_contexts_of_action (DB_plugin_action_t *action) {
    if (action->flags & DB_ACTION_COMMON) {
        return @[@(DDB_ACTION_CTX_MAIN)];
    }
    NSMutableArray<NSNumber *> *contexts = [NSMutableArray new];
    BOOL worksOnTracks = (action->flags & kTrackActionFlags) != 0;
    if (worksOnTracks) {
        [contexts addObject:@(DDB_ACTION_CTX_SELECTION)];
    }
    // The menu of a playlist doesn't have the actions for one track only either
    if ((action->flags & (DB_ACTION_PLAYLIST | DB_ACTION_MULTIPLE_TRACKS))
        && !(action->flags & DB_ACTION_EXCLUDE_FROM_CTX_PLAYLIST)) {
        [contexts addObject:@(DDB_ACTION_CTX_PLAYLIST)];
    }
    if (worksOnTracks) {
        [contexts addObject:@(DDB_ACTION_CTX_NOWPLAYING)];
    }
    return contexts;
}

@interface KeyboardShortcutAction ()

@property (nonatomic, readwrite) NSString *name;
@property (nonatomic, readwrite) NSString *title;
@property (nonatomic, readwrite) NSString *displayText;
@property (nonatomic, readwrite) NSArray<NSNumber *> *contexts;
@property (nonatomic, readwrite) BOOL worksOnTracks;

@end

@implementation KeyboardShortcutAction

@end

@implementation KeyboardShortcutActionGroup

- (instancetype)initWithTitle:(NSString *)title actions:(NSArray<KeyboardShortcutAction *> *)actions {
    self = [super init];
    if (self != nil) {
        _title = title.copy;
        _actions = actions.copy;
    }
    return self;
}

@end

@interface KeyboardShortcutActions ()

@property (nonatomic) DB_plugin_t **testPlugins;

@end

@implementation KeyboardShortcutActions

- (instancetype)init {
    return [super init];
}

- (instancetype)initWithPlugins:(DB_plugin_t **)plugins {
    self = [super init];
    if (self != nil) {
        _testPlugins = plugins;
    }
    return self;
}

- (DB_plugin_t **)plugins {
    return self.testPlugins ?: deadbeef->plug_get_list ();
}

/// Calls the block for the actions which have a name and a title, until it returns NO
- (void)enumerateActionsForTrack:(nullable ddb_playItem_t *)track usingBlock:(BOOL (^)(DB_plugin_t *plugin, DB_plugin_action_t *action))block {
    DB_plugin_t **plugins = self.plugins;
    for (int i = 0; plugins[i] != NULL; i++) {
        if (plugins[i]->get_actions == NULL) {
            continue;
        }
        DB_plugin_action_t *action = plugins[i]->get_actions (track);
        for (; action != NULL; action = action->next) {
            if (action->name != NULL && action->title != NULL && !block (plugins[i], action)) {
                return;
            }
        }
    }
}

- (nullable DB_plugin_action_t *)findActionWithName:(NSString *)name track:(nullable ddb_playItem_t *)track plugin:(DB_plugin_t **)foundPlugin {
    const char *actionName = name.UTF8String;
    __block DB_plugin_action_t *result = NULL;
    [self enumerateActionsForTrack:track usingBlock:^BOOL(DB_plugin_t *plugin, DB_plugin_action_t *action) {
        if (strcmp (action->name, actionName)) {
            return YES;
        }
        result = action;
        if (foundPlugin != NULL) {
            *foundPlugin = plugin;
        }
        return NO;
    }];
    return result;
}

#pragma mark - Actions to add

- (NSArray<KeyboardShortcutActionGroup *> *)groupsWithoutMenuSelectors:(NSSet<NSString *> *)menuSelectors menuPluginActions:(NSSet<NSString *> *)menuPluginActions isAdded:(BOOL (^)(NSString *name, ddb_action_context_t context))isAdded {
    NSMutableSet<NSString *> *skipped = menuPluginActions.mutableCopy;
    for (size_t i = 0; i < sizeof (_menuCounterparts) / sizeof (_menuCounterparts[0]); i++) {
        if ([menuSelectors containsObject:@(_menuCounterparts[i].selector)]) {
            [skipped addObject:@(_menuCounterparts[i].name)];
        }
    }

    NSMutableArray<KeyboardShortcutAction *> *playback = [NSMutableArray new];
    NSMutableArray<KeyboardShortcutAction *> *playlists = [NSMutableArray new];
    NSMutableArray<KeyboardShortcutAction *> *tracks = [NSMutableArray new];
    NSMutableArray<KeyboardShortcutAction *> *shellCommands = [NSMutableArray new];
    NSMutableDictionary<NSString *, NSMutableArray<KeyboardShortcutAction *> *> *others = [NSMutableDictionary new];

    [self enumerateActionsForTrack:NULL usingBlock:^BOOL(DB_plugin_t *plugin, DB_plugin_action_t *pluginAction) {
        NSString *name = @(pluginAction->name);
        if (name == nil || (pluginAction->flags & DB_ACTION_DISABLED)
            || (pluginAction->callback2 == NULL && pluginAction->callback == NULL) || [skipped containsObject:name]) {
            return YES;
        }

        NSMutableArray<NSNumber *> *contexts = [NSMutableArray new];
        for (NSNumber *context in _contexts_of_action (pluginAction)) {
            if (!isAdded (name, (ddb_action_context_t)context.intValue)) {
                [contexts addObject:context];
            }
        }
        if (contexts.count == 0) {
            return YES;
        }

        KeyboardShortcutAction *action = [KeyboardShortcutAction new];
        action.name = name;
        action.title = @(pluginAction->title) ?: name;
        action.displayText = _display_text (plugin, pluginAction->title);
        action.contexts = contexts;
        action.worksOnTracks = !(pluginAction->flags & DB_ACTION_COMMON) && (pluginAction->flags & kTrackActionFlags) != 0;

        if (_is_shell_commands (plugin)) {
            [shellCommands addObject:action];
        }
        else if (!_is_player (plugin)) {
            NSString *pluginName = @(plugin->name ?: plugin->id ?: "") ?: @"";
            if (others[pluginName] == nil) {
                others[pluginName] = [NSMutableArray new];
            }
            [others[pluginName] addObject:action];
        }
        else if (action.worksOnTracks) {
            [tracks addObject:action];
        }
        else if (!strncmp (pluginAction->title, "Playback/", 9)) {
            [playback addObject:action];
        }
        else {
            [playlists addObject:action];
        }
        return YES;
    }];

    NSMutableArray<KeyboardShortcutActionGroup *> *groups = [NSMutableArray new];
    void (^addGroup) (NSString *, NSArray<KeyboardShortcutAction *> *) = ^(NSString *title, NSArray<KeyboardShortcutAction *> *actions) {
        if (actions.count != 0) {
            // By name, with the numbers in their order: Switch to Playlist 2 comes before 10
            actions = [actions sortedArrayUsingComparator:^NSComparisonResult(KeyboardShortcutAction *a, KeyboardShortcutAction *b) {
                return [a.displayText localizedStandardCompare:b.displayText];
            }];
            [groups addObject:[[KeyboardShortcutActionGroup alloc] initWithTitle:title actions:actions]];
        }
    };
    addGroup (_(@"Playback"), playback);
    addGroup (_(@"Playlists"), playlists);
    addGroup (_(@"Tracks"), tracks);
    addGroup (_(@"Shell Commands"), shellCommands);
    for (NSString *pluginName in [others.allKeys sortedArrayUsingSelector:@selector(localizedStandardCompare:)]) {
        addGroup (pluginName, others[pluginName]);
    }
    return groups;
}

#pragma mark - Texts

- (NSString *)titleOfActionWithName:(NSString *)name {
    DB_plugin_action_t *action = [self findActionWithName:name track:NULL plugin:NULL];
    return action != NULL ? @(action->title) : nil;
}

- (NSString *)displayTextOfActionWithName:(NSString *)name savedTitle:(NSString *)savedTitle {
    DB_plugin_t *plugin = NULL;
    DB_plugin_action_t *action = [self findActionWithName:name track:NULL plugin:&plugin];
    NSString *text = @"";
    if (action != NULL) {
        text = _display_text (plugin, action->title);
    }
    else if (savedTitle != nil) {
        text = _display_text (NULL, savedTitle.UTF8String);
    }
    return text.length != 0 ? text : name;
}

+ (NSString *)displayTextOfContext:(ddb_action_context_t)context {
    switch (context) {
    case DDB_ACTION_CTX_SELECTION:
        return _(@"Selected tracks");
    case DDB_ACTION_CTX_PLAYLIST:
        return _(@"Current playlist");
    case DDB_ACTION_CTX_NOWPLAYING:
        return _(@"Playing track");
    default:
        return @"";
    }
}

- (NSString *)detailTextOfActionWithName:(NSString *)name context:(ddb_action_context_t)context {
    DB_plugin_t *plugin = NULL;
    DB_plugin_action_t *action = [self findActionWithName:name track:NULL plugin:&plugin];

    // Nothing to choose from, such as for "Duplicate Playlist": the name says it all
    BOOL contextMatters = action == NULL || (action->flags & kTrackActionFlags);

    if (action != NULL && _is_shell_commands (plugin)) {
        switch (contextMatters ? context : DDB_ACTION_CTX_MAIN) {
        case DDB_ACTION_CTX_SELECTION:
            return _(@"Shell command, selected tracks");
        case DDB_ACTION_CTX_PLAYLIST:
            return _(@"Shell command, current playlist");
        case DDB_ACTION_CTX_NOWPLAYING:
            return _(@"Shell command, playing track");
        default:
            return _(@"Shell command");
        }
    }
    return contextMatters ? [KeyboardShortcutActions displayTextOfContext:context] : @"";
}

#pragma mark - Running

+ (BOOL)actionRepeats:(NSString *)name {
    return [name hasPrefix:@"seek_"] || [name hasPrefix:@"volume_"];
}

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

- (BOOL)runActionWithName:(NSString *)name context:(ddb_action_context_t)context {
    ddb_playlist_t *plt = NULL;
    ddb_playItem_t *track = NULL;
    int selectedCount = 0;

    // The track for which the plugin tells whether the action is enabled, as for a context menu
    if (context == DDB_ACTION_CTX_NOWPLAYING) {
        track = deadbeef->streamer_get_playing_track_safe ();
        if (track == NULL) {
            return NO;
        }
        plt = deadbeef->pl_get_playlist (track); // not always the current one
    }
    else if (context != DDB_ACTION_CTX_MAIN) {
        plt = deadbeef->plt_get_curr ();
        if (plt == NULL) {
            return NO;
        }
        track = deadbeef->plt_get_first (plt, PL_MAIN);
        if (context == DDB_ACTION_CTX_SELECTION) {
            selectedCount = deadbeef->plt_getselcount (plt);
            while (track != NULL && !deadbeef->pl_is_selected (track)) {
                ddb_playItem_t *next = deadbeef->pl_get_next (track, PL_MAIN);
                deadbeef->pl_item_unref (track);
                track = next;
            }
        }
    }

    DB_plugin_action_t *action = [self findActionWithName:name track:track plugin:NULL];
    BOOL canRun = action != NULL && !(action->flags & DB_ACTION_DISABLED) && (action->callback2 != NULL || action->callback != NULL);
    if (context == DDB_ACTION_CTX_SELECTION) {
        canRun = canRun && track != NULL
                 && (selectedCount == 1
                     || (action->flags & (DB_ACTION_MULTIPLE_TRACKS | DB_ACTION_CAN_MULTIPLE_TRACKS)));
    }

    if (canRun) {
        // The playlist on whose tab the last context menu was opened may still be set
        if (plt != NULL) {
            deadbeef->action_set_playlist (plt);
        }
        if (action->callback2 != NULL) {
            action->callback2 (action, context);
        }
        else {
            _run_old_callback (action, context, plt, track);
        }
        if (plt != NULL) {
            deadbeef->action_set_playlist (NULL);
        }
        if (context != DDB_ACTION_CTX_MAIN) {
            deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
        }
    }

    if (track != NULL) {
        deadbeef->pl_item_unref (track);
    }
    if (plt != NULL) {
        deadbeef->plt_unref (plt);
    }
    return canRun;
}

@end
