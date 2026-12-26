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

#import "ConverterWindowController.h"
#import "FileManagerOpener.h"
#import "ReplayGainScannerController.h"
#import "TrackCommands.h"
#import "TrackFileDeleter.h"

extern DB_functions_t *deadbeef;

@interface TrackCommands ()

@property (nonatomic) TrackFileDeleter *fileDeleter;
@property (nonatomic) FileManagerOpener *fileManagerOpener;

@end

@implementation TrackCommands

+ (TrackCommands *)sharedInstance {
    static TrackCommands *instance;
    static dispatch_once_t onceToken;
    dispatch_once (&onceToken, ^{
        instance = [TrackCommands new];
    });
    return instance;
}

- (instancetype)init {
    self = [super init];
    if (self != nil) {
        _fileDeleter = [TrackFileDeleter new];
        _fileManagerOpener = [FileManagerOpener new];
    }
    return self;
}

#pragma mark - ReplayGain

/// The result is allocated, and belongs to the scanner
- (ddb_playItem_t **)copyTracksForReplayGain:(TrackList *)tracks filter:(DdbReplayGainTrackFilter)filter count:(int *)count {
    ddb_playItem_t **result = DdbCopyTracksForReplayGain (tracks.tracks, tracks.count, filter, count);
    if (result != NULL && tracks.playlist != NULL) {
        deadbeef->plt_modified (tracks.playlist);
    }
    return result;
}

- (void)scanReplayGainOfTracks:(TrackList *)tracks mode:(ddb_rg_scan_mode_t)mode filter:(DdbReplayGainTrackFilter)filter {
    BOOL canScan = NO;
    for (int i = 0; i < tracks.count && !canScan; i++) {
        canScan = DdbReplayGainCanScanTrack (tracks.tracks[i]);
    }
    if (!canScan) {
        return;
    }
    int count = 0;
    ddb_playItem_t **result = [self copyTracksForReplayGain:tracks filter:filter count:&count];
    if (result != NULL) {
        [ReplayGainScannerController runScanner:mode forTracks:result count:count];
    }
}

- (void)removeReplayGainOfTracks:(TrackList *)tracks {
    int count = 0;
    ddb_playItem_t **result = [self copyTracksForReplayGain:tracks filter:DdbReplayGainTrackFilterWithGain count:&count];
    if (result != NULL) {
        [ReplayGainScannerController removeRgTagsFromTracks:result count:count];
    }
}

#pragma mark -

- (void)convertTracks:(TrackList *)tracks {
    if (tracks.count != 0) {
        [ConverterWindowController runConverterWithTracks:tracks.tracks count:tracks.count playlist:tracks.playlist];
    }
}

- (void)deleteFilesOfTracks:(TrackList *)tracks window:(NSWindow *)window completion:(void (^)(BOOL cancelled))completion {
    [self.fileDeleter deleteFilesOfTracks:tracks window:window completion:^(BOOL cancelled) {
        if (!cancelled) {
            deadbeef->pl_save_all ();
            deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
        }
        if (completion != nil) {
            completion (cancelled);
        }
    }];
}

- (void)showFilesOfTracks:(TrackList *)tracks window:(NSWindow *)window {
    [self.fileManagerOpener showFilesOfTracks:tracks window:window];
}

@end
