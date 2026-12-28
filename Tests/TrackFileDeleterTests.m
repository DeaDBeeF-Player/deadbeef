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
#import "TrackFileDeleter.h"
#include "conf.h"
#include "messagepump.h"
#include "playlist.h"
#include "plmeta.h"

static NSMutableArray<NSString *> *_calls;
static BOOL _trashFails;

static int
_move_to_trash (void *ctx, const char *path) {
    [_calls addObject:[NSString stringWithFormat:@"trash %s", path]];
    return _trashFails ? 0 : 1;
}

static int
_unlink_file (void *ctx, const char *path) {
    [_calls addObject:[NSString stringWithFormat:@"unlink %s", path]];
    return 0;
}

static int
_file_exists (void *ctx, const char *path) {
    return 0;
}

extern DB_functions_t *deadbeef;

// A player which is playing a track of the only playlist
static playlist_t *_playingPlaylist;
static playItem_t *_playingTrack;
static NSMutableArray<NSString *> *_messages;

static ddb_playItem_t *
_get_playing_track (void) {
    pl_item_ref (_playingTrack);
    return (ddb_playItem_t *)_playingTrack;
}

static int
_get_playlist_count (void) {
    return 1;
}

static ddb_playlist_t *
_get_playlist_for_idx (int idx) {
    plt_ref (_playingPlaylist);
    return (ddb_playlist_t *)_playingPlaylist;
}

static int
_get_zero (void) {
    return 0;
}

static ddb_playback_state_t
_get_playing_state (void) {
    return DDB_PLAYBACK_STATE_PLAYING;
}

static DB_output_t _output = { .state = _get_playing_state };

static DB_output_t *
_get_output (void) {
    return &_output;
}

static ddb_shuffle_t
_get_shuffle_off (void) {
    return DDB_SHUFFLE_OFF;
}

static int _saveCount;
static int _contentChangeCount;

static int
_save_all (void) {
    _saveCount++;
    return 0;
}

static int
_send_message (uint32_t id, uintptr_t ctx, uint32_t p1, uint32_t p2) {
    if (id == DB_EV_PLAYLISTCHANGED && p1 == DDB_PLAYLIST_CHANGE_CONTENT) {
        _contentChangeCount++;
        return 0;
    }
    [_messages addObject:id == DB_EV_PLAY_NUM ? [NSString stringWithFormat:@"play %u", p1] : [NSString stringWithFormat:@"message %u", id]];
    return 0;
}

/// Tests the deletion of files with mocks: nothing is deleted, and no playlist is saved. The paths don't exist either.
@interface TrackFileDeleterTests : XCTestCase {
    DB_functions_t *_originalApi;
    DB_functions_t _api;
}

@property (nonatomic) playlist_t *playlist;
@property (nonatomic) TrackFileDeleter *deleter;
@property (nonatomic) NSMutableArray<NSString *> *questions;
@property (nonatomic) NSMutableArray<NSString *> *titles;
@property (nonatomic, copy) void (^answer) (NSModalResponse response);

@end

@implementation TrackFileDeleterTests

- (void)setUp {
    conf_init ();
    conf_enable_saving (0);
    messagepump_init ();
    _saveCount = 0;
    _contentChangeCount = 0;
    _originalApi = deadbeef;
    _api = *deadbeef;
    _api.pl_save_all = _save_all;
    _api.sendmessage = _send_message;
    deadbeef = &_api;
    _calls = [NSMutableArray new];
    _trashFails = NO;
    self.questions = [NSMutableArray new];
    self.titles = [NSMutableArray new];

    self.playlist = plt_alloc ("Test");
    for (int i = 0; i < 3; i++) {
        [self addTrackOfFile:i];
    }
    pl_set_selected_in_playlist (self.playlist, self.playlist->head[PL_MAIN], 1);

    ddb_file_ops_t ops = { .move_to_trash = _move_to_trash, .unlink_file = _unlink_file, .file_exists = _file_exists };
    __weak TrackFileDeleterTests *weakSelf = self;
    self.deleter = [[TrackFileDeleter alloc] initWithFileOps:ops alertPresenter:^(NSAlert *alert, NSWindow *window, void (^completionHandler) (NSModalResponse)) {
        [weakSelf.titles addObject:alert.messageText];
        [weakSelf.questions addObject:alert.informativeText];
        weakSelf.answer = completionHandler;
    }];
}

- (void)addTrackOfFile:(int)number {
    char uri[100];
    snprintf (uri, sizeof (uri), "/nonexistent-deadbeef-test/%d.fake", number);
    playItem_t *it = pl_item_alloc_init (uri, "stdmpg");
    plt_insert_item (self.playlist, self.playlist->tail[PL_MAIN], it);
    pl_item_unref (it);
}

- (void)tearDown {
    self.deleter = nil;
    self.answer = nil;
    plt_unref (self.playlist);
    deadbeef = _originalApi;
    messagepump_free ();
    conf_free ();
}

- (TrackList *)tracksWithContext:(ddb_action_context_t)context {
    return [[TrackList alloc] initWithPlaylist:(ddb_playlist_t *)self.playlist context:context];
}

/// Starts the deletion, answers the question, and returns whether it was cancelled
- (BOOL)deleteWithContext:(ddb_action_context_t)context response:(NSModalResponse)response {
    XCTestExpectation *done = [self expectationWithDescription:@"done"];
    __block BOOL result = NO;
    [self.deleter deleteFilesOfTracks:[self tracksWithContext:context] window:nil completion:^(BOOL cancelled) {
        result = cancelled;
        [done fulfill];
    }];
    XCTAssertEqualObjects(_calls, @[], @"before the answer");
    if (self.answer != nil) {
        self.answer (response);
    }
    [self waitForExpectations:@[done] timeout:5];
    return result;
}

- (void)test_delete_confirmed_movesTheSelectedFileToTheTrash {
    XCTAssertFalse([self deleteWithContext:DDB_ACTION_CTX_SELECTION response:NSAlertSecondButtonReturn]);
    XCTAssertEqual(self.questions.count, 1);
    XCTAssertTrue([self.questions.firstObject hasPrefix:@"Do you really want to delete the selected file?"]);
    XCTAssertEqualObjects(_calls, @[@"trash /nonexistent-deadbeef-test/0.fake"]);
    XCTAssertEqual(_saveCount, 1);
    XCTAssertEqual(_contentChangeCount, 1);
}

- (void)test_delete_cancelled_deletesNothing {
    XCTAssertTrue([self deleteWithContext:DDB_ACTION_CTX_SELECTION response:NSAlertFirstButtonReturn]);
    XCTAssertEqual(self.questions.count, 1);
    XCTAssertEqualObjects(_calls, @[]);
    XCTAssertEqual(_saveCount, 0);
    XCTAssertEqual(_contentChangeCount, 0);
}

- (void)test_delete_withoutTrash_removesTheFiles {
    conf_set_int ("cocoaui.delete_use_bin", 0);
    XCTAssertFalse([self deleteWithContext:DDB_ACTION_CTX_PLAYLIST response:NSAlertSecondButtonReturn]);
    XCTAssertEqual(_calls.count, 3);
    XCTAssertEqualObjects(_calls.lastObject, @"unlink /nonexistent-deadbeef-test/2.fake");
}

- (void)test_delete_trashFails_reportsTheFileAndDoesNotUnlinkIt {
    _trashFails = YES;
    XCTAssertFalse([self deleteWithContext:DDB_ACTION_CTX_SELECTION response:NSAlertSecondButtonReturn]);
    XCTAssertEqualObjects(_calls, @[@"trash /nonexistent-deadbeef-test/0.fake"]);
    XCTAssertEqualObjects(self.titles, (@[@"Delete Files from Disk", @"1 file couldn't be deleted."]));
    XCTAssertEqualObjects(self.questions.lastObject, @"0.fake");
}

- (void)test_delete_manyFilesFail_namesTheFirstOnesInOneAlert {
    for (int i = 3; i < 8; i++) {
        [self addTrackOfFile:i];
    }
    _trashFails = YES;
    XCTAssertFalse([self deleteWithContext:DDB_ACTION_CTX_PLAYLIST response:NSAlertSecondButtonReturn]);
    XCTAssertEqual(_calls.count, 8);
    XCTAssertEqualObjects(self.titles, (@[@"Delete Files from Disk", @"8 files couldn't be deleted."]));
    XCTAssertEqualObjects(self.questions.lastObject, @"0.fake\n1.fake\n2.fake\n3.fake\n4.fake\n+ 3 more items");
}

- (void)test_delete_severalTracksOfOneFile_deletesItOnceAndReportsNothing {
    [self addTrackOfFile:0];
    [self addTrackOfFile:0];
    XCTAssertFalse([self deleteWithContext:DDB_ACTION_CTX_PLAYLIST response:NSAlertSecondButtonReturn]);
    XCTAssertEqual(_calls.count, 3);
    XCTAssertEqual(self.titles.count, 1);
}

- (void)test_delete_severalTracksOfOneFileFail_countsItOnce {
    [self addTrackOfFile:0];
    [self addTrackOfFile:0];
    _trashFails = YES;
    XCTAssertFalse([self deleteWithContext:DDB_ACTION_CTX_PLAYLIST response:NSAlertSecondButtonReturn]);
    XCTAssertEqual(_calls.count, 3);
    XCTAssertEqualObjects(self.titles.lastObject, @"3 files couldn't be deleted.");
}

- (void)test_delete_cancelledWhileTheTrashWouldFail_reportsNothing {
    _trashFails = YES;
    XCTAssertTrue([self deleteWithContext:DDB_ACTION_CTX_PLAYLIST response:NSAlertFirstButtonReturn]);
    XCTAssertEqual(self.titles.count, 1);
}

- (void)test_delete_noTracks_asksNothing {
    pl_set_selected_in_playlist (self.playlist, self.playlist->head[PL_MAIN], 0);
    [self.deleter deleteFilesOfTracks:[self tracksWithContext:DDB_ACTION_CTX_SELECTION] window:nil completion:^(BOOL cancelled) {
        XCTFail(@"nothing to delete");
    }];
    XCTAssertEqual(self.questions.count, 0);
}

- (void)test_delete_whileAsking_secondIsIgnored {
    [self.deleter deleteFilesOfTracks:[self tracksWithContext:DDB_ACTION_CTX_PLAYLIST] window:nil completion:^(BOOL cancelled) {
        XCTFail(@"never answered");
    }];
    [self.deleter deleteFilesOfTracks:[self tracksWithContext:DDB_ACTION_CTX_SELECTION] window:nil completion:^(BOOL cancelled) {
        XCTFail(@"must not start");
    }];
    XCTAssertEqual(self.questions.count, 1);
}

/// Deletes the selected tracks while one of them is playing, and returns what the player is told to do then
- (NSArray<NSString *> *)messagesAfterDeletingTracks:(NSIndexSet *)selected whilePlaying:(int)playing {
    conf_set_int ("cocoaui.skip_deleted_tracks", 1);
    int i = 0;
    for (playItem_t *it = self.playlist->head[PL_MAIN]; it != NULL; it = it->next[PL_MAIN], i++) {
        pl_set_selected_in_playlist (self.playlist, it, [selected containsIndex:i]);
        if (i == playing) {
            _playingTrack = it;
        }
    }
    _playingPlaylist = self.playlist;
    _messages = [NSMutableArray new];
    pl_item_ref (_playingTrack);

    DB_functions_t *originalApi = deadbeef;
    DB_functions_t api = *deadbeef;
    api.streamer_get_playing_track_safe = _get_playing_track;
    api.streamer_get_current_playlist = _get_zero;
    api.streamer_get_shuffle = _get_shuffle_off;
    api.plt_get_count = _get_playlist_count;
    api.plt_get_for_idx = _get_playlist_for_idx;
    api.plt_get_curr_idx = _get_zero;
    api.playqueue_get_count = _get_zero;
    api.get_output = _get_output;
    deadbeef = &api;
    XCTAssertFalse([self deleteWithContext:DDB_ACTION_CTX_SELECTION response:NSAlertSecondButtonReturn]);
    deadbeef = originalApi;

    pl_item_unref (_playingTrack);
    _playingTrack = NULL;
    _playingPlaylist = NULL;
    return _messages;
}

- (void)test_delete_playingTrack_playsTheOneBelowIt {
    NSArray *messages = [self messagesAfterDeletingTracks:[NSIndexSet indexSetWithIndex:1] whilePlaying:1];
    XCTAssertEqualObjects(messages, @[@"play 1"]);
    XCTAssertEqual(plt_get_item_count (self.playlist, PL_MAIN), 2);
}

- (void)test_delete_playingTrackAndOneAboveIt_playsTheOneBelowThem {
    NSArray *messages = [self messagesAfterDeletingTracks:[NSIndexSet indexSetWithIndexesInRange:NSMakeRange(0, 2)] whilePlaying:1];
    XCTAssertEqualObjects(messages, @[@"play 0"]);
    XCTAssertEqual(plt_get_item_count (self.playlist, PL_MAIN), 1);
}

- (void)test_delete_playingTrackAndOneBelowIt_playsTheOneAfterThem {
    NSArray *messages = [self messagesAfterDeletingTracks:[NSIndexSet indexSetWithIndexesInRange:NSMakeRange(0, 2)] whilePlaying:0];
    XCTAssertEqualObjects(messages, @[@"play 0"]);
}

- (void)test_trackList_released_leavesNoReferences {
    int refc[3];
    int i = 0;
    for (playItem_t *it = self.playlist->head[PL_MAIN]; it != NULL; it = it->next[PL_MAIN]) {
        refc[i++] = it->_refc;
    }
    @autoreleasepool {
        XCTAssertEqual([self tracksWithContext:DDB_ACTION_CTX_SELECTION].count, 1);
        XCTAssertEqual([self tracksWithContext:DDB_ACTION_CTX_PLAYLIST].count, 3);
    }
    i = 0;
    for (playItem_t *it = self.playlist->head[PL_MAIN]; it != NULL; it = it->next[PL_MAIN]) {
        XCTAssertEqual(it->_refc, refc[i++]);
    }
}

@end
