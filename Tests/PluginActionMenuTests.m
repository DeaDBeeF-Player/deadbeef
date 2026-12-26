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
#import "NSMenu+ActionItems.h"
#import "PluginActionMenuItem.h"
#include "conf.h"
#include "messagepump.h"
#include "playlist.h"
#include "plugins.h"

#pragma clang diagnostic ignored "-Wdeprecated-declarations"

static NSMutableArray<NSValue *> *_oldCallbackArguments;
static int _newCallbackCount;

static int
_old_callback (DB_plugin_action_t *action, void *userdata) {
    [_oldCallbackArguments addObject:[NSValue valueWithPointer:userdata]];
    return 0;
}

static int
_new_callback (DB_plugin_action_t *action, ddb_action_context_t context) {
    _newCallbackCount++;
    return 0;
}

@interface NSMenu (Tests)
- (void)pluginAction:(PluginActionMenuItem *)sender;
@end

/// Tests that the items of the menus run actions with either kind of callback.
@interface PluginActionMenuTests : XCTestCase

@property (nonatomic) playlist_t *current;
@property (nonatomic) playlist_t *other;

@end

@implementation PluginActionMenuTests

- (void)setUp {
    conf_init (); // plt_set_curr uses the settings
    conf_enable_saving (0);
    messagepump_init ();
    _oldCallbackArguments = [NSMutableArray new];
    _newCallbackCount = 0;
    self.current = [self playlistWithTracks:3 selected:2];
    self.other = [self playlistWithTracks:2 selected:0];
    plt_set_curr (self.current);
}

- (void)tearDown {
    action_set_playlist (NULL);
    plt_set_curr (NULL);
    plt_unref (self.current);
    plt_unref (self.other);
    messagepump_free ();
    conf_free ();
}

- (playlist_t *)playlistWithTracks:(int)count selected:(int)selectedCount {
    playlist_t *plt = plt_alloc ("Test"); // (not in the list of the playlists, which is saved to disk)
    for (int i = 0; i < count; i++) {
        playItem_t *it = pl_item_alloc_init ("test.fake", "stdmpg");
        plt_insert_item (plt, plt->tail[PL_MAIN], it);
        pl_set_selected_in_playlist (plt, it, i < selectedCount);
        pl_item_unref (it);
    }
    return plt;
}

- (void)runAction:(DB_plugin_action_t *)action context:(ddb_action_context_t)context {
    PluginActionMenuItem *item = [PluginActionMenuItem new];
    item.pluginAction = action;
    item.pluginActionContext = context;
    [[NSMenu new] pluginAction:item]; // (the items of a menu send their action through NSApp, which the tests don't have)
}

- (NSArray<NSValue *> *)firstTracks:(int)count of:(playlist_t *)plt {
    NSMutableArray *tracks = [NSMutableArray new];
    for (playItem_t *it = plt->head[PL_MAIN]; it != NULL && tracks.count < count; it = it->next[PL_MAIN]) {
        [tracks addObject:[NSValue valueWithPointer:it]];
    }
    return tracks;
}

- (void)test_oldCallback_selection_runsForEachSelectedTrack {
    DB_plugin_action_t action = { .name = "old", .title = "Old", .flags = DB_ACTION_MULTIPLE_TRACKS, .callback = _old_callback };
    action_set_playlist ((ddb_playlist_t *)self.other); // still set after the menu of another playlist
    [self runAction:&action context:DDB_ACTION_CTX_SELECTION];
    XCTAssertEqualObjects(_oldCallbackArguments, [self firstTracks:2 of:self.current]);
}

- (void)test_oldCallback_goesThroughTheTracksItself_runsOnce {
    DB_plugin_action_t action = { .name = "old", .title = "Old", .flags = DB_ACTION_CAN_MULTIPLE_TRACKS, .callback = _old_callback };
    [self runAction:&action context:DDB_ACTION_CTX_SELECTION];
    XCTAssertEqualObjects(_oldCallbackArguments, @[[NSValue valueWithPointer:NULL]]);
}

- (void)test_oldCallback_menuOfOtherPlaylist_runsForItsTracks {
    DB_plugin_action_t action = { .name = "old", .title = "Old", .flags = DB_ACTION_MULTIPLE_TRACKS, .callback = _old_callback };
    action_set_playlist ((ddb_playlist_t *)self.other);
    [self runAction:&action context:DDB_ACTION_CTX_PLAYLIST];
    XCTAssertEqualObjects(_oldCallbackArguments, [self firstTracks:2 of:self.other]);
}

- (void)test_oldCallback_playlistAction_runsForThePlaylist {
    DB_plugin_action_t action = { .name = "old", .title = "Old", .flags = DB_ACTION_PLAYLIST, .callback = _old_callback };
    action_set_playlist ((ddb_playlist_t *)self.other);
    [self runAction:&action context:DDB_ACTION_CTX_PLAYLIST];
    XCTAssertEqualObjects(_oldCallbackArguments, @[[NSValue valueWithPointer:self.other]]);
}

- (void)test_oldCallback_mainMenu_runsWithoutTrack {
    DB_plugin_action_t action = { .name = "old", .title = "File/Old", .flags = DB_ACTION_COMMON | DB_ACTION_ADD_MENU, .callback = _old_callback };
    [self runAction:&action context:DDB_ACTION_CTX_MAIN];
    XCTAssertEqualObjects(_oldCallbackArguments, @[[NSValue valueWithPointer:NULL]]);
}

- (void)test_bothCallbacks_runsOnlyTheNewOne {
    DB_plugin_action_t action = { .name = "new", .title = "New", .flags = DB_ACTION_MULTIPLE_TRACKS, .callback = _old_callback, .callback2 = _new_callback };
    [self runAction:&action context:DDB_ACTION_CTX_SELECTION];
    XCTAssertEqual(_newCallbackCount, 1);
    XCTAssertEqual(_oldCallbackArguments.count, 0);
}

@end
