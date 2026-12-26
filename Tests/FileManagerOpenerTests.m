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
#import "FileManagerOpener.h"
#include "conf.h"
#include "messagepump.h"
#include "playlist.h"

/// Tests what is shown in the file manager and when there is a question before, with mocks: nothing is opened.
@interface FileManagerOpenerTests : XCTestCase

@property (nonatomic) playlist_t *playlist;
/// The paths of the files, for each time the file manager was called
@property (nonatomic) NSMutableArray<NSArray<NSString *> *> *shown;
@property (nonatomic) NSMutableArray<NSAlert *> *questions;
@property (nonatomic, copy) void (^answer) (NSModalResponse response);

@end

@implementation FileManagerOpenerTests

- (void)setUp {
    conf_init ();
    conf_enable_saving (0);
    messagepump_init ();
    self.playlist = plt_alloc ("Test");
    self.shown = [NSMutableArray new];
    self.questions = [NSMutableArray new];
}

- (void)tearDown {
    self.answer = nil;
    plt_unref (self.playlist);
    messagepump_free ();
    conf_free ();
}

- (void)addTrack:(NSString *)uri {
    playItem_t *it = pl_item_alloc_init (uri.UTF8String, "stdmpg");
    plt_insert_item (self.playlist, self.playlist->tail[PL_MAIN], it);
    pl_item_unref (it);
}

- (void)addFolders:(int)folderCount withFiles:(int)fileCount {
    for (int folder = 0; folder < folderCount; folder++) {
        for (int file = 0; file < fileCount; file++) {
            [self addTrack:[NSString stringWithFormat:@"/nonexistent-deadbeef-test/%d/%d.fake", folder, file]];
        }
    }
}

- (void)showWithWindowPerFile:(BOOL)windowPerFile {
    // All tracks: TrackList leaves out the streams of a playlist only when it makes the list itself
    int count = plt_get_item_count (self.playlist, PL_MAIN);
    ddb_playItem_t **items = calloc (count + 1, sizeof (ddb_playItem_t *));
    int n = 0;
    for (playItem_t *it = self.playlist->head[PL_MAIN]; it != NULL; it = it->next[PL_MAIN]) {
        items[n++] = (ddb_playItem_t *)it;
    }
    TrackList *tracks = [[TrackList alloc] initWithTracks:items count:count playlist:(ddb_playlist_t *)self.playlist context:DDB_ACTION_CTX_SELECTION currentTrack:NULL currentTrackIdx:-1];
    free (items);

    __weak FileManagerOpenerTests *weakSelf = self;
    FileManagerOpener *opener = [[FileManagerOpener alloc] initWithWindowPerFile:windowPerFile alertPresenter:^(NSAlert *alert, NSWindow *window, void (^completionHandler) (NSModalResponse)) {
        [weakSelf.questions addObject:alert];
        weakSelf.answer = completionHandler;
    } filePresenter:^(NSArray<NSURL *> *files) {
        [weakSelf.shown addObject:[files valueForKey:@"path"]];
    }];
    [opener showFilesOfTracks:tracks window:nil];
}

/// Answers, and waits until what follows is done
- (void)answerWith:(NSModalResponse)response {
    self.answer (response);
    XCTestExpectation *done = [self expectationWithDescription:@"done"];
    dispatch_async (dispatch_get_main_queue (), ^{
        [done fulfill];
    });
    [self waitForExpectations:@[done] timeout:5];
}

#pragma mark - A window for each folder

- (void)test_folders_fiveWithManyFiles_shownWithoutQuestion {
    [self addFolders:5 withFiles:4];
    [self showWithWindowPerFile:NO];
    XCTAssertEqual(self.questions.count, 0);
    XCTAssertEqual(self.shown.count, 1);
    XCTAssertEqual(self.shown.firstObject.count, 20);
}

- (void)test_folders_six_questionNamesTheFolders {
    [self addFolders:6 withFiles:2];
    [self showWithWindowPerFile:NO];
    XCTAssertEqual(self.questions.count, 1);
    XCTAssertTrue([self.questions.firstObject.informativeText containsString:@" 6 folders"], @"%@", self.questions.firstObject.informativeText);
    XCTAssertEqual(self.shown.count, 0, @"before the answer");
}

- (void)test_folders_folderInFolder_countsAsAnother {
    [self addFolders:5 withFiles:1];
    [self addTrack:@"/nonexistent-deadbeef-test/0/sub/0.fake"];
    [self showWithWindowPerFile:NO];
    XCTAssertEqual(self.questions.count, 1);
}

#pragma mark - A window for each file

- (void)test_files_five_shownWithoutQuestion {
    [self addFolders:1 withFiles:5];
    [self showWithWindowPerFile:YES];
    XCTAssertEqual(self.questions.count, 0);
    XCTAssertEqual(self.shown.firstObject.count, 5);
}

- (void)test_files_sixInOneFolder_questionNamesTheFiles {
    [self addFolders:1 withFiles:6];
    [self showWithWindowPerFile:YES];
    XCTAssertEqual(self.questions.count, 1);
    XCTAssertTrue([self.questions.firstObject.informativeText containsString:@" 6 files"], @"%@", self.questions.firstObject.informativeText);
    XCTAssertEqual(self.shown.count, 0, @"before the answer");
}

- (void)test_files_sixTracksOfOneFile_countOnce {
    for (int i = 0; i < 6; i++) {
        [self addTrack:@"/nonexistent-deadbeef-test/album.fake"];
    }
    [self addTrack:@"file:///nonexistent-deadbeef-test/album.fake"];
    [self showWithWindowPerFile:YES];
    XCTAssertEqual(self.questions.count, 0);
    XCTAssertEqualObjects(self.shown, @[@[@"/nonexistent-deadbeef-test/album.fake"]]);
}

#pragma mark - The answer

- (void)test_question_show_showsAllFiles {
    [self addFolders:6 withFiles:2];
    [self showWithWindowPerFile:NO];
    [self answerWith:NSAlertSecondButtonReturn];
    XCTAssertEqual(self.shown.count, 1);
    XCTAssertEqual(self.shown.firstObject.count, 12);
}

- (void)test_question_cancel_showsNothing {
    [self addFolders:6 withFiles:2];
    [self showWithWindowPerFile:NO];
    XCTAssertEqualObjects(self.questions.firstObject.buttons.firstObject.keyEquivalent, @"\033");
    [self answerWith:NSAlertFirstButtonReturn];
    XCTAssertEqual(self.shown.count, 0);
}

#pragma mark - Streams

- (void)test_streams_areLeftOut {
    for (int i = 0; i < 6; i++) {
        [self addTrack:[NSString stringWithFormat:@"http://example.org/%d/stream", i]];
    }
    [self showWithWindowPerFile:NO];
    XCTAssertEqual(self.questions.count, 0);
    XCTAssertEqual(self.shown.count, 0, @"nothing to show");

    [self addTrack:@"/nonexistent-deadbeef-test/a.fake"];
    [self showWithWindowPerFile:YES];
    XCTAssertEqual(self.questions.count, 0);
    XCTAssertEqualObjects(self.shown, @[@[@"/nonexistent-deadbeef-test/a.fake"]]);
}

@end
