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
#import "LyricsViewController.h"
#import "LyricsWidget.h"
#include "conf.h"
#include "messagepump.h"
#include "playlist.h"
#include "plmeta.h"

#pragma clang diagnostic ignored "-Wdeprecated-declarations"

/// What the lyrics service answers
@interface LyricsStubResponse : NSObject
@property (nonatomic) NSInteger statusCode;
@property (nonatomic,copy) NSString *MIMEType;
@end

@implementation LyricsStubResponse
@end

@interface LyricsStubRequest : NSObject
@property (nonatomic) NSString *path;
@property (nonatomic) BOOL cancelled;
@property (nonatomic,copy) void (^completionHandler)(NSData *data, NSURLResponse *response, NSError *error);
@end

@implementation LyricsStubRequest
@end

/// Keeps the requests instead of sending them: nothing goes to the real service
@interface LyricsStubViewController : LyricsViewController
@property (nonatomic) NSMutableArray<LyricsStubRequest *> *requests;
@end

@implementation LyricsStubViewController

- (dispatch_block_t)startRequest:(NSURLRequest *)request
               completionHandler:(void (^)(NSData *data, NSURLResponse *response, NSError *error))completionHandler {
    if (self.requests == nil) {
        self.requests = [NSMutableArray new];
    }
    LyricsStubRequest *stub = [LyricsStubRequest new];
    stub.path = request.URL.path;
    stub.completionHandler = completionHandler;
    [self.requests addObject:stub];
    return ^{
        stub.cancelled = YES;
    };
}

@end

@interface LyricsViewController (Tests)
@property (unsafe_unretained) NSTextView *textView;
@end

@interface LyricsWidget (Tests)
@property (nonatomic) LyricsViewController *viewController;
@end

@interface LyricsWidgetTests : XCTestCase

@property (nonatomic) playlist_t *playlist;
@property (nonatomic) LyricsWidget *widget;
@property (nonatomic) LyricsStubViewController *controller;

@end

@implementation LyricsWidgetTests

- (void)setUp {
    conf_init (); // plt_set_curr uses the settings
    conf_enable_saving (0);
    messagepump_init ();
    self.playlist = plt_alloc ("Test"); // (not in the list of the playlists, which is saved to disk)
    plt_set_curr (self.playlist);
    self.widget = [[LyricsWidget alloc] initWithDeps:(id<DesignModeDepsProtocol> _Nonnull)nil];
    self.controller = [LyricsStubViewController new];
    (void)self.controller.view;
    self.widget.viewController = self.controller;
}

- (void)tearDown {
    self.controller.track = NULL;
    plt_set_curr (NULL);
    plt_unref (self.playlist);
    messagepump_free ();
    conf_free ();
}

#pragma mark - Helpers

- (playItem_t *)addTrack:(NSString *)title lyrics:(NSString *)lyrics {
    playItem_t *it = pl_item_alloc_init ("/nonexistent-deadbeef-test/a.fake", "stdmpg");
    pl_add_meta (it, "artist", "Artist");
    pl_add_meta (it, "title", title.UTF8String);
    if (lyrics != nil) {
        pl_add_meta (it, "lyrics", lyrics.UTF8String);
    }
    plt_insert_item (self.playlist, self.playlist->tail[PL_MAIN], it);
    pl_item_unref (it); // (the playlist keeps it)
    return it;
}

/// Runs what the widget has put on the main queue
- (void)waitForMainQueue {
    XCTestExpectation *done = [self expectationWithDescription:@"main queue"];
    dispatch_async (dispatch_get_main_queue (), ^{
        [done fulfill];
    });
    [self waitForExpectations:@[done] timeout:5];
}

- (void)send:(uint32_t)message p1:(uint32_t)p1 {
    [self.widget message:message ctx:0 p1:p1 p2:0];
    [self waitForMainQueue];
}

- (void)trackInfoChanged:(playItem_t *)track {
    ddb_event_track_t event = { .track = (ddb_playItem_t *)track };
    [self.widget message:DB_EV_TRACKINFOCHANGED ctx:(uintptr_t)&event p1:0 p2:0];
    [self waitForMainQueue];
}

- (void)moveCursorToRow:(int)row {
    plt_set_cursor (self.playlist, PL_MAIN, row);
    [self send:DB_EV_CURSOR_MOVED p1:PL_MAIN];
}

- (void)answer:(NSUInteger)index lyrics:(NSString *)lyrics {
    LyricsStubResponse *response = [LyricsStubResponse new];
    response.statusCode = 200;
    response.MIMEType = @"application/json";
    NSData *data = [NSJSONSerialization dataWithJSONObject:@{@"lyrics": lyrics} options:0 error:nil];
    self.controller.requests[index].completionHandler (data, (NSURLResponse *)(id)response, nil);
    [self waitForMainQueue];
}

- (void)failRequest:(NSUInteger)index {
    self.controller.requests[index].completionHandler (nil, nil, [NSError errorWithDomain:NSURLErrorDomain code:NSURLErrorCancelled userInfo:nil]);
    [self waitForMainQueue];
}

- (NSString *)shownText {
    return self.controller.textView.textStorage.string;
}

#pragma mark - Changes of the shown track

- (void)test_trackInfoChanged_lyricsTagChanged_showsNewText {
    playItem_t *it = [self addTrack:@"One" lyrics:@"Old words"];
    [self moveCursorToRow:0];
    XCTAssertEqualObjects(self.shownText, @"Artist - One\n\nOld words\n");
    pl_replace_meta (it, "lyrics", "New words");
    [self trackInfoChanged:it];
    XCTAssertEqualObjects(self.shownText, @"Artist - One\n\nNew words\n");
}

// Track Properties sends this after writing the tags
- (void)test_playlistContentChanged_lyricsTagChanged_showsNewText {
    playItem_t *it = [self addTrack:@"One" lyrics:@"Old words"];
    [self moveCursorToRow:0];
    pl_replace_meta (it, "lyrics", "New words");
    [self send:DB_EV_PLAYLISTCHANGED p1:DDB_PLAYLIST_CHANGE_CONTENT];
    XCTAssertEqualObjects(self.shownText, @"Artist - One\n\nNew words\n");
}

// The action "Reload Metadata" sends this
- (void)test_playlistRefresh_lyricsTagChanged_showsNewText {
    playItem_t *it = [self addTrack:@"One" lyrics:@"Old words"];
    [self moveCursorToRow:0];
    pl_replace_meta (it, "lyrics", "New words");
    [self send:DB_EV_PLAYLIST_REFRESH p1:0];
    XCTAssertEqualObjects(self.shownText, @"Artist - One\n\nNew words\n");
}

- (void)test_trackSelectedAgain_lyricsTagChanged_showsNewText {
    playItem_t *it = [self addTrack:@"One" lyrics:@"Old words"];
    [self addTrack:@"Two" lyrics:@"Other words"];
    [self moveCursorToRow:0];
    [self moveCursorToRow:1];
    pl_replace_meta (it, "lyrics", "New words");
    [self moveCursorToRow:0];
    XCTAssertEqualObjects(self.shownText, @"Artist - One\n\nNew words\n");
}

- (void)test_titleChanged_searchesAgain {
    playItem_t *it = [self addTrack:@"One" lyrics:nil];
    [self moveCursorToRow:0];
    [self answer:0 lyrics:@"Words of One"];
    pl_replace_meta (it, "title", "Two");
    [self send:DB_EV_PLAYLISTCHANGED p1:DDB_PLAYLIST_CHANGE_CONTENT];
    XCTAssertEqual(self.controller.requests.count, 2);
    XCTAssertEqualObjects(self.controller.requests.lastObject.path, @"/v1/Artist/Two");
    [self answer:1 lyrics:@"Words of Two"];
    XCTAssertEqualObjects(self.shownText, @"Artist - Two\n\nWords of Two");
}

- (void)test_changesWhichDontConcernTheText_dontSearchAgainOrRewrite {
    playItem_t *it = [self addTrack:@"One" lyrics:nil];
    playItem_t *other = [self addTrack:@"Two" lyrics:nil];
    [self moveCursorToRow:0];
    [self trackInfoChanged:it];
    XCTAssertEqual(self.controller.requests.count, 1);
    [self answer:0 lyrics:@"Words of One"];
    self.controller.textView.selectedRange = NSMakeRange (2, 3); // (lost when the text is set again)

    pl_replace_meta (other, "title", "Three");
    [self trackInfoChanged:other];
    [self trackInfoChanged:NULL];
    pl_replace_meta (it, "album", "Album");
    [self trackInfoChanged:it];
    [self send:DB_EV_PLAYLISTCHANGED p1:DDB_PLAYLIST_CHANGE_CONTENT];
    [self send:DB_EV_PLAYLIST_REFRESH p1:0];
    XCTAssertEqual(self.controller.requests.count, 1);
    XCTAssertEqual(self.controller.textView.selectedRange.location, 2);

    pl_replace_meta (it, "title", "Four");
    [self trackInfoChanged:it];
    XCTAssertEqual(self.controller.requests.count, 2);
}

#pragma mark - While the service has not answered

- (void)test_newTrack_beforeTheAnswer_showsItsHeadingWithoutTheOldText {
    [self addTrack:@"One" lyrics:@"Words of One"];
    [self addTrack:@"Two" lyrics:nil];
    [self moveCursorToRow:0];
    [self moveCursorToRow:1];
    XCTAssertEqualObjects(self.shownText, @"Artist - Two\n\n");
}

- (void)test_newTrack_withoutTitle_dropsTheOldText {
    [self addTrack:@"One" lyrics:@"Words of One"];
    playItem_t *it = [self addTrack:@"Two" lyrics:nil];
    pl_delete_meta (it, "title");
    [self moveCursorToRow:0];
    [self moveCursorToRow:1];
    XCTAssertEqualObjects(self.shownText, @"Lyrics Not Available");
    XCTAssertEqual(self.controller.requests.count, 0);
}

- (void)test_quickChangesOfTheTrack_cancelTheEarlierRequest_andIgnoreItsAnswer {
    [self addTrack:@"One" lyrics:nil];
    [self addTrack:@"Two" lyrics:nil];
    [self moveCursorToRow:0];
    [self moveCursorToRow:1];
    XCTAssertEqual(self.controller.requests.count, 2);
    XCTAssertTrue(self.controller.requests[0].cancelled);
    XCTAssertFalse(self.controller.requests[1].cancelled);
    [self failRequest:0];
    XCTAssertEqualObjects(self.shownText, @"Artist - Two\n\n");
    [self answer:1 lyrics:@"Words of Two"];
    XCTAssertEqualObjects(self.shownText, @"Artist - Two\n\nWords of Two");
}

// The cancelled request has nothing to do with the track when it is selected again
- (void)test_backToTheEarlierTrack_cancelledRequestIsNotItsAnswer {
    [self addTrack:@"One" lyrics:nil];
    [self addTrack:@"Two" lyrics:nil];
    [self moveCursorToRow:0];
    [self moveCursorToRow:1];
    [self moveCursorToRow:0];
    [self failRequest:0];
    XCTAssertEqualObjects(self.shownText, @"Artist - One\n\n");
    [self answer:2 lyrics:@"Words of One"];
    XCTAssertEqualObjects(self.shownText, @"Artist - One\n\nWords of One");
}

- (void)test_cursorOnTheSameTrackAgain_keepsTheRequest {
    [self addTrack:@"One" lyrics:nil];
    [self moveCursorToRow:0];
    [self moveCursorToRow:0];
    XCTAssertEqual(self.controller.requests.count, 1);
    XCTAssertFalse(self.controller.requests[0].cancelled);
}

- (void)test_titleChangedBeforeTheAnswer_oldAnswerIsNotShownUnderTheNewTitle {
    playItem_t *it = [self addTrack:@"One" lyrics:nil];
    [self moveCursorToRow:0];
    pl_replace_meta (it, "title", "Two");
    [self trackInfoChanged:it];
    [self answer:0 lyrics:@"Words of One"];
    XCTAssertEqualObjects(self.shownText, @"Artist - Two\n\n");
}

@end
