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

#import <XCTest/XCTest.h>
#import "CocoaUIActions.h"
#import "KeyboardShortcutActions.h"
#include "conf.h"
#include "messagepump.h"
#include "playlist.h"

static int _runCount;
static ddb_action_context_t _runContext;

static int
_run (DB_plugin_action_t *action, ddb_action_context_t context) {
    _runCount++;
    _runContext = context;
    return 0;
}

static DB_plugin_action_t _coreActions[] = {
    { .name = "toggle_mute", .title = "Playback/Toggle Mute", .flags = DB_ACTION_COMMON, .callback2 = _run },
    { .name = "play", .title = "Playback/Play", .flags = DB_ACTION_COMMON, .callback2 = _run },
    { .name = "play_pause", .title = "Playback/Play\\/Pause", .flags = DB_ACTION_COMMON, .callback2 = _run },
    { .name = "playlist10", .title = "Switch to Playlist 10", .flags = DB_ACTION_COMMON, .callback2 = _run },
    { .name = "playlist2", .title = "Switch to Playlist 2", .flags = DB_ACTION_COMMON, .callback2 = _run },
    { .name = "duplicate_playlist", .title = "Duplicate Playlist", .flags = DB_ACTION_PLAYLIST | DB_ACTION_ADD_MENU, .callback2 = _run },
    { .name = "reload_metadata", .title = "Reload Metadata", .flags = DB_ACTION_MULTIPLE_TRACKS, .callback2 = _run },
    { .name = "move_tracks_up", .title = "Move/Move Tracks Up", .flags = DB_ACTION_MULTIPLE_TRACKS | DB_ACTION_EXCLUDE_FROM_CTX_PLAYLIST, .callback2 = _run },
    { .name = "skip_to_next_album", .title = "Playback/Skip to/Next Album", .flags = DB_ACTION_COMMON | DB_ACTION_ADD_MENU, .callback2 = _run },
};

static DB_plugin_action_t _shellActions[] = {
    { .name = "shell_phone", .title = "Send to phone", .flags = DB_ACTION_SINGLE_TRACK | DB_ACTION_MULTIPLE_TRACKS, .callback2 = _run },
    { .name = "shell_common", .title = "Sync\\/All", .flags = DB_ACTION_COMMON, .callback2 = _run },
};

static DB_plugin_action_t _otherActions[] = {
    { .name = "other_single", .title = "Tools/Look Up", .flags = DB_ACTION_SINGLE_TRACK, .callback2 = _run },
    { .name = "other_disabled", .title = "Disabled", .flags = DB_ACTION_COMMON | DB_ACTION_DISABLED, .callback2 = _run },
    { .name = "other_no_callback", .title = "No callback", .flags = DB_ACTION_COMMON },
};

#define LINK_ACTIONS(actions)                                                                      \
    for (size_t i = 0; i + 1 < sizeof (actions) / sizeof (actions[0]); i++) {                      \
        actions[i].next = &actions[i + 1];                                                         \
    }

static DB_plugin_action_t *
_get_core_actions (DB_playItem_t *it) {
    return _coreActions;
}

static DB_plugin_action_t *
_get_shell_actions (DB_playItem_t *it) {
    return _shellActions;
}

static DB_plugin_action_t *
_get_other_actions (DB_playItem_t *it) {
    return _otherActions;
}

static DB_plugin_t _core = { .id = "deadbeef", .name = "DeaDBeeF", .get_actions = _get_core_actions };
static DB_plugin_t _shell = { .id = "shellexec", .name = "Shell commands", .get_actions = _get_shell_actions };
static DB_plugin_t _other = { .id = "other", .name = "Other Plugin", .get_actions = _get_other_actions };
static DB_plugin_t _none = { .id = "none", .name = "Without actions" };

static DB_plugin_t *_plugins[] = { &_none, &_other, &_shell, &_core, NULL };

@interface KeyboardShortcutActionsTests : XCTestCase

@property (nonatomic) KeyboardShortcutActions *actions;
@property (nonatomic) playlist_t *playlist;

@end

@implementation KeyboardShortcutActionsTests

- (void)setUp {
    LINK_ACTIONS (_coreActions);
    LINK_ACTIONS (_shellActions);
    LINK_ACTIONS (_otherActions);
    self.actions = [[KeyboardShortcutActions alloc] initWithPlugins:_plugins];
    _runCount = 0;
    conf_init (); // plt_set_curr uses the settings
    conf_enable_saving (0);
    messagepump_init ();
}

- (void)tearDown {
    if (self.playlist != NULL) {
        plt_set_curr (NULL);
        plt_unref (self.playlist);
        self.playlist = NULL;
    }
    messagepump_free ();
    conf_free ();
}

- (NSArray<KeyboardShortcutActionGroup *> *)groupsWithSelectors:(NSArray<NSString *> *)selectors pluginActions:(NSArray<NSString *> *)pluginActions added:(NSArray<NSString *> *)added {
    return [self.actions groupsWithoutMenuSelectors:[NSSet setWithArray:selectors] menuPluginActions:[NSSet setWithArray:pluginActions] isAdded:^BOOL(NSString *name, ddb_action_context_t context) {
        return [added containsObject:[NSString stringWithFormat:@"%@ %d", name, (int)context]];
    }];
}

- (NSArray<NSString *> *)textsOfGroup:(NSString *)title in:(NSArray<KeyboardShortcutActionGroup *> *)groups {
    for (KeyboardShortcutActionGroup *group in groups) {
        if ([group.title isEqualToString:title]) {
            return [group.actions valueForKey:@"displayText"];
        }
    }
    return nil;
}

- (KeyboardShortcutAction *)actionWithName:(NSString *)name in:(NSArray<KeyboardShortcutActionGroup *> *)groups {
    for (KeyboardShortcutActionGroup *group in groups) {
        for (KeyboardShortcutAction *action in group.actions) {
            if ([action.name isEqualToString:name]) {
                return action;
            }
        }
    }
    return nil;
}

- (void)test_groups_allActions_areInTheirGroupsByName {
    NSArray<KeyboardShortcutActionGroup *> *groups = [self groupsWithSelectors:@[] pluginActions:@[] added:@[]];
    NSArray *titles = @[@"Playback", @"Playlists", @"Tracks", @"Shell Commands", @"Other Plugin"];
    XCTAssertEqualObjects([groups valueForKey:@"title"], titles);
    NSArray *playback = @[@"Play", @"Play/Pause", @"Skip to ▸ Next Album", @"Toggle Mute"];
    XCTAssertEqualObjects([self textsOfGroup:@"Playback" in:groups], playback);
    NSArray *playlists = @[@"Duplicate Playlist", @"Switch to Playlist 2", @"Switch to Playlist 10"];
    XCTAssertEqualObjects([self textsOfGroup:@"Playlists" in:groups], playlists);
    NSArray *tracks = @[@"Move Tracks Up", @"Reload Metadata"];
    XCTAssertEqualObjects([self textsOfGroup:@"Tracks" in:groups], tracks);
    NSArray *shellCommands = @[@"Send to phone", @"Sync/All"];
    XCTAssertEqualObjects([self textsOfGroup:@"Shell Commands" in:groups], shellCommands);
}

- (void)test_groups_actionsOfTheUserInterface_areInTheCommonGroups {
    DB_plugin_t userInterface = { .id = "cocoaui_test", .name = "User Interface", .get_actions = CocoaUIGetActions };
    DB_plugin_t *plugins[] = { &userInterface, &_other, &_shell, &_core, NULL };
    self.actions = [[KeyboardShortcutActions alloc] initWithPlugins:plugins];

    NSArray<KeyboardShortcutActionGroup *> *groups = [self groupsWithSelectors:@[] pluginActions:@[] added:@[]];
    NSArray *titles = @[@"Playback", @"Playlists", @"Tracks", @"General", @"Shell Commands", @"Other Plugin"];
    XCTAssertEqualObjects([groups valueForKey:@"title"], titles);
    NSArray *playback = @[@"Cycle Repeat Mode", @"Cycle Shuffle Mode", @"Play", @"Play/Pause", @"Skip to ▸ Next Album", @"Toggle Mute"];
    XCTAssertEqualObjects([self textsOfGroup:@"Playback" in:groups], playback);
    NSArray *playlists = @[
        @"Crop Selected", @"Duplicate Playlist", @"Remove Current Playlist", @"Rename Current Playlist", @"Switch to Playlist 2", @"Switch to Playlist 10",
    ];
    XCTAssertEqualObjects([self textsOfGroup:@"Playlists" in:groups], playlists);
    NSArray *tracks = @[
        @"Convert", @"Delete from Disk", @"Move Tracks Up", @"Reload Metadata",
        @"ReplayGain ▸ Remove ReplayGain Information", @"ReplayGain ▸ Scan Per-File Track Gain", @"ReplayGain ▸ Scan Per-File Track Gain If Not Scanned",
        @"ReplayGain ▸ Scan Selection as Albums (By Tags)", @"ReplayGain ▸ Scan Selection as Single Album",
    ];
    XCTAssertEqualObjects([self textsOfGroup:@"Tracks" in:groups], tracks);
    NSArray *general = @[@"Hide Equalizer", @"Hide Player Window", @"Refresh Media Library", @"Show Equalizer", @"Show Player Window"];
    XCTAssertEqualObjects([self textsOfGroup:@"General" in:groups], general);

    // The same text for an action which has a hotkey
    XCTAssertEqualObjects([self.actions displayTextOfActionWithName:@"show_eq" savedTitle:nil], @"Show Equalizer");
    XCTAssertEqualObjects([self.actions displayTextOfActionWithName:@"rg_remove_info" savedTitle:nil], @"ReplayGain ▸ Remove ReplayGain Information");
}

- (void)test_groups_disabledOrWithoutCallback_areLeftOut {
    NSArray<KeyboardShortcutActionGroup *> *groups = [self groupsWithSelectors:@[] pluginActions:@[] added:@[]];
    XCTAssertEqualObjects([self textsOfGroup:@"Other Plugin" in:groups], @[@"Tools ▸ Look Up"]);
}

- (void)test_groups_menuHasTheSame_areLeftOut {
    NSArray<KeyboardShortcutActionGroup *> *groups = [self groupsWithSelectors:@[@"playAction:", @"pauseAction:"] pluginActions:@[@"skip_to_next_album"] added:@[]];
    NSArray *playback = @[@"Play/Pause", @"Toggle Mute"]; // "Pause" of the menu doesn't start the playback
    XCTAssertEqualObjects([self textsOfGroup:@"Playback" in:groups], playback);
}

- (void)test_contexts_followTheFlags {
    NSArray<KeyboardShortcutActionGroup *> *groups = [self groupsWithSelectors:@[] pluginActions:@[] added:@[]];
    NSArray *all = @[@(DDB_ACTION_CTX_SELECTION), @(DDB_ACTION_CTX_PLAYLIST), @(DDB_ACTION_CTX_NOWPLAYING)];
    NSArray *noPlaylist = @[@(DDB_ACTION_CTX_SELECTION), @(DDB_ACTION_CTX_NOWPLAYING)];
    XCTAssertEqualObjects([self actionWithName:@"reload_metadata" in:groups].contexts, all);
    XCTAssertEqualObjects([self actionWithName:@"move_tracks_up" in:groups].contexts, noPlaylist);
    XCTAssertEqualObjects([self actionWithName:@"other_single" in:groups].contexts, noPlaylist);
    XCTAssertEqualObjects([self actionWithName:@"toggle_mute" in:groups].contexts, @[@(DDB_ACTION_CTX_MAIN)]);
    XCTAssertEqualObjects([self actionWithName:@"duplicate_playlist" in:groups].contexts, @[@(DDB_ACTION_CTX_PLAYLIST)]);
    XCTAssertTrue([self actionWithName:@"reload_metadata" in:groups].worksOnTracks);
    XCTAssertFalse([self actionWithName:@"duplicate_playlist" in:groups].worksOnTracks);
    XCTAssertFalse([self actionWithName:@"toggle_mute" in:groups].worksOnTracks);
}

- (void)test_groups_addedContexts_areLeftOut {
    NSArray<KeyboardShortcutActionGroup *> *groups = [self groupsWithSelectors:@[] pluginActions:@[] added:@[
        @"reload_metadata 1", @"move_tracks_up 1", @"move_tracks_up 3", @"toggle_mute 0",
    ]];
    NSArray *contexts = @[@(DDB_ACTION_CTX_PLAYLIST), @(DDB_ACTION_CTX_NOWPLAYING)];
    XCTAssertEqualObjects([self actionWithName:@"reload_metadata" in:groups].contexts, contexts);
    XCTAssertNil([self actionWithName:@"move_tracks_up" in:groups]);
    XCTAssertNil([self actionWithName:@"toggle_mute" in:groups]);
}

- (void)test_detailText_saysWhatItAppliesTo {
    XCTAssertEqualObjects([self.actions detailTextOfActionWithName:@"toggle_mute" context:DDB_ACTION_CTX_MAIN], @"");
    XCTAssertEqualObjects([self.actions detailTextOfActionWithName:@"duplicate_playlist" context:DDB_ACTION_CTX_PLAYLIST], @"");
    XCTAssertEqualObjects([self.actions detailTextOfActionWithName:@"reload_metadata" context:DDB_ACTION_CTX_NOWPLAYING], @"Playing track");
    XCTAssertEqualObjects([self.actions detailTextOfActionWithName:@"shell_phone" context:DDB_ACTION_CTX_SELECTION], @"Shell command, selected tracks");
    XCTAssertEqualObjects([self.actions detailTextOfActionWithName:@"shell_common" context:DDB_ACTION_CTX_MAIN], @"Shell command");
    XCTAssertEqualObjects([self.actions detailTextOfActionWithName:@"missing" context:DDB_ACTION_CTX_SELECTION], @"Selected tracks");
}

- (void)test_displayText_missingAction_isSavedTitleOrName {
    XCTAssertEqualObjects([self.actions displayTextOfActionWithName:@"missing" savedTitle:@"Playback/Some Action"], @"Some Action");
    XCTAssertEqualObjects([self.actions displayTextOfActionWithName:@"missing" savedTitle:nil], @"missing");
}

- (void)test_actionRepeats_seekAndVolumeOnly {
    XCTAssertTrue([KeyboardShortcutActions actionRepeats:@"seek_5s_fwd"]);
    XCTAssertTrue([KeyboardShortcutActions actionRepeats:@"volume_up"]);
    XCTAssertFalse([KeyboardShortcutActions actionRepeats:@"toggle_mute"]);
}

#pragma mark - Running

- (void)addTracks:(int)count selected:(int)selectedCount {
    self.playlist = plt_alloc ("Test"); // (not in the list of the playlists, which is saved to disk)
    plt_set_curr (self.playlist);
    for (int i = 0; i < count; i++) {
        playItem_t *it = pl_item_alloc_init ("test.fake", "stdmpg");
        plt_insert_item (self.playlist, self.playlist->tail[PL_MAIN], it);
        pl_set_selected_in_playlist (self.playlist, it, i < selectedCount);
        pl_item_unref (it);
    }
}

- (void)test_run_commonAction_runsWithoutTracks {
    XCTAssertTrue([self.actions runActionWithName:@"toggle_mute" context:DDB_ACTION_CTX_MAIN]);
    XCTAssertEqual(_runCount, 1);
    XCTAssertEqual(_runContext, DDB_ACTION_CTX_MAIN);
}

- (void)test_run_selectionIsEmpty_doesNothing {
    [self addTracks:3 selected:0];
    XCTAssertFalse([self.actions runActionWithName:@"reload_metadata" context:DDB_ACTION_CTX_SELECTION]);
    XCTAssertEqual(_runCount, 0);
}

- (void)test_run_selection_runsOnceForSeveralTracks {
    [self addTracks:3 selected:2];
    XCTAssertTrue([self.actions runActionWithName:@"reload_metadata" context:DDB_ACTION_CTX_SELECTION]);
    XCTAssertEqual(_runCount, 1);
    XCTAssertEqual(_runContext, DDB_ACTION_CTX_SELECTION);
}

- (void)test_run_actionForOneTrack_needsOneSelectedTrack {
    [self addTracks:3 selected:2];
    XCTAssertFalse([self.actions runActionWithName:@"other_single" context:DDB_ACTION_CTX_SELECTION]);
    pl_set_selected_in_playlist (self.playlist, self.playlist->head[PL_MAIN], 0);
    XCTAssertTrue([self.actions runActionWithName:@"other_single" context:DDB_ACTION_CTX_SELECTION]);
    XCTAssertEqual(_runCount, 1);
}

- (void)test_run_nothingPlaying_doesNothing {
    [self addTracks:1 selected:1];
    XCTAssertFalse([self.actions runActionWithName:@"reload_metadata" context:DDB_ACTION_CTX_NOWPLAYING]);
    XCTAssertEqual(_runCount, 0);
}

- (void)test_run_disabledOrMissing_doesNothing {
    XCTAssertFalse([self.actions runActionWithName:@"other_disabled" context:DDB_ACTION_CTX_MAIN]);
    XCTAssertFalse([self.actions runActionWithName:@"missing" context:DDB_ACTION_CTX_MAIN]);
    XCTAssertEqual(_runCount, 0);
}

@end
