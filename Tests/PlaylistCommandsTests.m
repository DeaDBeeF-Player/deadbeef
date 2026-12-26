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
#import "PlaylistCommands.h"
#include <deadbeef/common.h>
#include "conf.h"
#include "messagepump.h"
#include "playlist.h"

@interface PlaylistCommandsTests : XCTestCase

@property (nonatomic) NSData *savedConfigDir;
@property (nonatomic) NSString *configDir;
@property (nonatomic) PlaylistCommands *commands;
@property (nonatomic) NSMutableArray<NSString *> *questions;
@property (nonatomic, copy) void (^answer) (BOOL confirmed);

@end

@implementation PlaylistCommandsTests

- (void)setUp {
    // The files of the playlists are renamed when one is removed: they are in a folder of the test
    self.savedConfigDir = [NSData dataWithBytes:dbconfdir length:sizeof (dbconfdir)];
    self.configDir = [NSTemporaryDirectory () stringByAppendingPathComponent:NSUUID.UUID.UUIDString];
    [NSFileManager.defaultManager createDirectoryAtPath:self.configDir withIntermediateDirectories:YES attributes:nil error:nil];
    snprintf (dbconfdir, sizeof (dbconfdir), "%s", self.configDir.fileSystemRepresentation);

    conf_init ();
    conf_enable_saving (0);
    messagepump_init ();
    // What other tests have left is not touched: these come after it. The last playlist can't be removed, so one stays.
    if (plt_get_count () == 0) {
        plt_add (0, "stays");
    }
    for (int i = 0; i < 4; i++) {
        char title[20];
        snprintf (title, sizeof (title), "command test %d", i);
        plt_add (plt_get_count (), title);
    }

    self.questions = [NSMutableArray new];
    self.commands = [PlaylistCommands new];
    __weak PlaylistCommandsTests *weakSelf = self;
    self.commands.confirmRemoval = ^(NSString *title, NSWindow *window, void (^completion) (BOOL confirmed)) {
        [weakSelf.questions addObject:title];
        weakSelf.answer = completion;
    };
}

- (void)tearDown {
    for (NSString *title in self.titles) {
        plt_remove ([self indexOf:title]);
    }
    messagepump_free ();
    conf_free ();
    memcpy (dbconfdir, self.savedConfigDir.bytes, sizeof (dbconfdir));
    [NSFileManager.defaultManager removeItemAtPath:self.configDir error:nil];
}

- (NSArray<NSString *> *)titles {
    NSMutableArray<NSString *> *titles = [NSMutableArray new];
    for (int i = 0; i < plt_get_count (); i++) {
        playlist_t *plt = plt_get_for_idx (i);
        if (!strncmp (plt->title, "command test", 12)) {
            [titles addObject:@(plt->title)];
        }
        plt_unref (plt);
    }
    return titles;
}

- (int)indexOf:(NSString *)title {
    for (int i = 0; i < plt_get_count (); i++) {
        playlist_t *plt = plt_get_for_idx (i);
        BOOL found = !strcmp (plt->title, title.UTF8String);
        plt_unref (plt);
        if (found) {
            return i;
        }
    }
    return -1;
}

- (void)removePlaylist:(NSString *)title completion:(void (^)(void))completion {
    playlist_t *plt = plt_get_for_idx ([self indexOf:title]);
    [self.commands removePlaylist:(ddb_playlist_t *)plt window:nil completion:completion];
    plt_unref (plt);
}

- (void)test_remove_confirmed_removesIt {
    __block int completed = 0;
    [self removePlaylist:@"command test 1" completion:^{
        completed++;
    }];
    XCTAssertEqualObjects(self.questions, @[@"command test 1"]);
    XCTAssertEqual(self.titles.count, 4, @"before the answer");
    self.answer (YES);
    XCTAssertEqualObjects(self.titles, (@[@"command test 0", @"command test 2", @"command test 3"]));
    XCTAssertEqual(completed, 1);
}

- (void)test_remove_refused_keepsIt {
    [self removePlaylist:@"command test 1" completion:^{
        XCTFail(@"not removed");
    }];
    self.answer (NO);
    XCTAssertEqual(self.titles.count, 4);
}

- (void)test_remove_playlistsChangeWhileAsking_removesTheSameOne {
    [self removePlaylist:@"command test 2" completion:nil];
    plt_remove ([self indexOf:@"command test 0"]);
    self.answer (YES);
    XCTAssertEqualObjects(self.titles, (@[@"command test 1", @"command test 3"]));
}

- (void)test_remove_goneWhileAsking_removesNothingElse {
    [self removePlaylist:@"command test 2" completion:^{
        XCTFail(@"not removed");
    }];
    plt_remove ([self indexOf:@"command test 2"]);
    self.answer (YES);
    XCTAssertEqualObjects(self.titles, (@[@"command test 0", @"command test 1", @"command test 3"]));
}

#pragma mark - Crop

- (playlist_t *)playlistWithTracks:(int)count selected:(int)selectedCount {
    playlist_t *plt = plt_alloc ("crop");
    for (int i = 0; i < count; i++) {
        playItem_t *it = pl_item_alloc_init ("/nonexistent-deadbeef-test/a.fake", "stdmpg");
        plt_insert_item (plt, plt->tail[PL_MAIN], it);
        pl_set_selected_in_playlist (plt, it, i < selectedCount);
        pl_item_unref (it);
    }
    return plt;
}

- (void)test_crop_keepsTheSelectedTracks {
    playlist_t *plt = [self playlistWithTracks:4 selected:2];
    [self.commands cropPlaylistToSelection:(ddb_playlist_t *)plt];
    XCTAssertEqual(plt_get_item_count (plt, PL_MAIN), 2);
    XCTAssertEqual(plt_getselcount (plt), 2);
    plt_unref (plt);
}

- (void)test_crop_nothingSelected_keepsAllTracks {
    playlist_t *plt = [self playlistWithTracks:4 selected:0];
    [self.commands cropPlaylistToSelection:(ddb_playlist_t *)plt];
    XCTAssertEqual(plt_get_item_count (plt, PL_MAIN), 4);
    plt_unref (plt);
}

@end
