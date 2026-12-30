//
//  LyricsWidget.m
//  deadbeef
//
//  Created by Oleksiy Yakovenko on 21/11/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import "LyricsViewController.h"
#import "LyricsWidget.h"
#import "Weakify.h"

extern DB_functions_t *deadbeef;

@interface LyricsWidget()

@property (nonatomic) LyricsViewController *viewController;

@end

@implementation LyricsWidget

+ (NSString *)widgetType {
    return @"Lyrics";
}

- (instancetype)initWithDeps:(id<DesignModeDepsProtocol>)deps {
    self = [super initWithDeps:deps];
    if (self == nil) {
        return nil;
    }

    self.viewController = [LyricsViewController new]; 
    NSView *view = self.viewController.view;

    [self.topLevelView addSubview:view];

    view.translatesAutoresizingMaskIntoConstraints = NO;
    [view.leadingAnchor constraintEqualToAnchor:self.topLevelView.leadingAnchor].active = YES;
    [view.trailingAnchor constraintEqualToAnchor:self.topLevelView.trailingAnchor].active = YES;
    [view.topAnchor constraintEqualToAnchor:self.topLevelView.topAnchor].active = YES;
    [view.bottomAnchor constraintEqualToAnchor:self.topLevelView.bottomAnchor].active = YES;

    [self update];

    return self;
}

- (void)update {
    [self updateOnlyIfTrackChanged:NO];
}

// Playlist changes are frequent, and showing the lyrics of the same track again would scroll them to the top.
- (void)updateOnlyIfTrackChanged:(BOOL)onlyIfTrackChanged {
    ddb_playItem_t *track = NULL;

    int cursor = deadbeef->pl_get_cursor(PL_MAIN);
    if (cursor != -1) {
        ddb_playlist_t *plt = deadbeef->plt_get_curr();
        if (plt) {
            track = deadbeef->plt_get_item_for_idx(plt, cursor, PL_MAIN);
            deadbeef->plt_unref (plt);
        }
    }

    if (!onlyIfTrackChanged || track != self.viewController.track) {
        self.viewController.track = track;
    }
    else {
        [self.viewController trackInfoDidChange];
    }

    if (track != NULL) {
        deadbeef->pl_item_unref (track);
    }
}

- (void)message:(uint32_t)_id ctx:(uintptr_t)ctx p1:(uint32_t)p1 p2:(uint32_t)p2 {
    BOOL onlyIfTrackChanged = NO;
    weakify(self);

    switch (_id) {
    case DB_EV_CURSOR_MOVED:
        break;
    case DB_EV_PLAYLISTSWITCHED:
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    case DB_EV_PLAYLIST_REFRESH: // deprecated, but the action "Reload Metadata" still sends it
#pragma clang diagnostic pop
        onlyIfTrackChanged = YES;
        break;
    case DB_EV_PLAYLISTCHANGED:
        // Adding, removing or moving tracks may put another track (or none) under the cursor, without moving it
        if (p1 != DDB_PLAYLIST_CHANGE_CONTENT) {
            return;
        }
        onlyIfTrackChanged = YES;
        break;
    case DB_EV_TRACKINFOCHANGED: {
        // Also sent during playback, and for any track: only the shown one matters
        ddb_playItem_t *track = ((ddb_event_track_t *)ctx)->track;
        dispatch_async (dispatch_get_main_queue(), ^{
            strongify(self);
            if (track != NULL && track == self.viewController.track) {
                [self.viewController trackInfoDidChange];
            }
        });
        return;
    }
    default:
        return;
    }

    dispatch_async (dispatch_get_main_queue(), ^{
        strongify(self);
        [self updateOnlyIfTrackChanged:onlyIfTrackChanged];
    });
}

@end
