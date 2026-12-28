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

#include <sys/stat.h>
#include <unistd.h>
#import "DdbShared.h"
#import "Localization.h"
#import "TrackFileDeleter.h"

extern DB_functions_t *deadbeef;

@interface TrackFileDeleter ()

@property (nonatomic) ddb_file_ops_t fileOps;
@property (nonatomic, copy) TrackFileDeleterAlertPresenter alertPresenter;

// The deletion which is running
@property (nonatomic, nullable) TrackList *tracks;
@property (nonatomic, weak) NSWindow *window;
@property (nonatomic, copy, nullable) void (^completion) (BOOL cancelled);

- (void)askForContext:(ddb_action_context_t)ctx trackCount:(unsigned)trackCount answer:(void (^)(BOOL shouldCancel))answer;
- (void)deletionCompleted:(BOOL)cancelled failureAlert:(nullable NSAlert *)failureAlert;

@end

#pragma mark - The real file system

// Moves the file to the trash and waits for the result of the move. The move is started on a global queue, because the
// completion handler is delivered on the main queue when recycleURLs: is called from the main thread, which waits here.
static int
_moveToTrash (void *ctx, const char *path) {
    NSURL *url = [NSURL fileURLWithPath:@(path)];
    __block BOOL ok = NO;
    dispatch_semaphore_t done = dispatch_semaphore_create (0);
    dispatch_async (dispatch_get_global_queue (DISPATCH_QUEUE_PRIORITY_DEFAULT, 0), ^{
        [NSWorkspace.sharedWorkspace recycleURLs:@[url] completionHandler:^(NSDictionary<NSURL *, NSURL *> *newURLs, NSError *error) {
            ok = (error == nil && newURLs[url] != nil);
            dispatch_semaphore_signal (done);
        }];
    });
    dispatch_semaphore_wait (done, DISPATCH_TIME_FOREVER);
    return ok ? 1 : 0;
}

static int
_unlinkFile (void *ctx, const char *path) {
    return unlink (path);
}

static int
_fileExists (void *ctx, const char *path) {
    struct stat buf;
    memset (&buf, 0, sizeof (buf));
    return stat (path, &buf) == 0;
}

#pragma mark - The callbacks of the controller

static void
_warningMessageForCtx (ddbDeleteFromDiskController_t ctl, ddb_action_context_t ctx, unsigned trackcount, ddbDeleteFromDiskControllerWarningCallback_t callback) {
    TrackFileDeleter *deleter = (__bridge TrackFileDeleter *)ddbDeleteFromDiskControllerGetUserData (ctl);
    [deleter askForContext:ctx trackCount:trackcount answer:^(BOOL shouldCancel) {
        callback (ctl, shouldCancel);
    }];
}

static int
_deleteFile (ddbDeleteFromDiskController_t ctl, const char *uri) {
    TrackFileDeleter *deleter = (__bridge TrackFileDeleter *)ddbDeleteFromDiskControllerGetUserData (ctl);
    // 1: the file is gone, the track may leave the playlists; 0: it must stay
    ddb_file_ops_t ops = deleter.fileOps;
    return ddb_delete_file_uri (uri, deadbeef->conf_get_int ("cocoaui.delete_use_bin", 1), &ops);
}

// Returns nil if all files were deleted
static NSAlert *
_alertForFailedFiles (ddbDeleteFromDiskController_t ctl) {
    unsigned count = ddbDeleteFromDiskControllerGetFailedFileCount (ctl);
    if (count == 0) {
        return nil;
    }
    unsigned nameCount = ddbDeleteFromDiskControllerGetFailedFileNameCount (ctl);
    NSMutableArray<NSString *> *lines = [NSMutableArray new];
    for (unsigned i = 0; i < nameCount; i++) {
        NSString *name = @(ddbDeleteFromDiskControllerGetFailedFileName (ctl, i));
        [lines addObject:name ?: @"?"]; // (nil if it isn't UTF-8)
    }
    long more = (long)count - nameCount;
    if (more > 0) {
        [lines addObject:[NSString stringWithFormat:P_(@"+ %ld more item", @"+ %ld more items", more), more]];
    }

    NSAlert *alert = [NSAlert new];
    alert.alertStyle = NSAlertStyleWarning;
    alert.messageText = [NSString stringWithFormat:P_(@"%u file couldn't be deleted.", @"%u files couldn't be deleted.", count), count];
    alert.informativeText = [lines componentsJoinedByString:@"\n"];
    [alert addButtonWithTitle:_(@"OK")];
    return alert;
}

static void
_deleteCompleted (ddbDeleteFromDiskController_t ctl, int cancelled) {
    TrackFileDeleter *deleter = (TrackFileDeleter *)CFBridgingRelease (ddbDeleteFromDiskControllerGetUserData (ctl));
    NSAlert *failureAlert = _alertForFailedFiles (ctl);
    ddbDeleteFromDiskControllerFree (ctl);
    [deleter deletionCompleted:cancelled ? YES : NO failureAlert:failureAlert];
}

@implementation TrackFileDeleter

- (instancetype)init {
    ddb_file_ops_t ops = {
        .ctx = NULL,
        .move_to_trash = _moveToTrash,
        .unlink_file = _unlinkFile,
        .file_exists = _fileExists,
    };
    return [self initWithFileOps:ops alertPresenter:^(NSAlert *alert, NSWindow *window, void (^completionHandler) (NSModalResponse)) {
        if (window == nil) {
            completionHandler (NSModalResponseCancel);
            return;
        }
        [alert beginSheetModalForWindow:window completionHandler:completionHandler];
    }];
}

- (instancetype)initWithFileOps:(ddb_file_ops_t)fileOps alertPresenter:(TrackFileDeleterAlertPresenter)alertPresenter {
    self = [super init];
    if (self != nil) {
        _fileOps = fileOps;
        _alertPresenter = [alertPresenter copy];
    }
    return self;
}

- (void)deleteFilesOfTracks:(TrackList *)tracks window:(NSWindow *)window completion:(void (^)(BOOL cancelled))completion {
    if (self.tracks != nil || tracks.count == 0) {
        return;
    }
    self.tracks = tracks;
    self.window = window;
    self.completion = completion;

    ddbDeleteFromDiskControllerDelegate_t delegate = {
        .warningMessageForCtx = _warningMessageForCtx,
        .deleteFile = _deleteFile,
        .completed = _deleteCompleted,
    };
    ddbDeleteFromDiskController_t ctl = ddbDeleteFromDiskControllerInitWithTrackList (ddbDeleteFromDiskControllerAlloc (), tracks.utilTrackList);
    ddbDeleteFromDiskControllerSetShouldSkipDeletedTracks (ctl, deadbeef->conf_get_int ("cocoaui.skip_deleted_tracks", 0));
    ddbDeleteFromDiskControllerSetUserData (ctl, (void *)CFBridgingRetain (self));
    ddbDeleteFromDiskControllerRunWithDelegate (ctl, delegate);
}

- (void)deletionCompleted:(BOOL)cancelled failureAlert:(NSAlert *)failureAlert {
    void (^completion) (BOOL) = self.completion;
    self.completion = nil;
    self.tracks = nil;
    if (completion != nil) {
        completion (cancelled);
    }
    if (failureAlert != nil) {
        self.alertPresenter (failureAlert, self.window, ^(NSModalResponse returnCode) {
        });
    }
}

- (NSAlert *)alertForContext:(ddb_action_context_t)ctx trackCount:(unsigned)trackcount {
    NSString *question;
    if (ctx == DDB_ACTION_CTX_SELECTION) {
        if (trackcount == 1) {
            question = _(@"Do you really want to delete the selected file?");
        }
        else {
            question = [NSString stringWithFormat:P_(@"Do you really want to delete %u selected file?", @"Do you really want to delete all %u selected files?", trackcount), trackcount];
        }
    }
    else if (ctx == DDB_ACTION_CTX_PLAYLIST) {
        question = [NSString stringWithFormat:P_(@"Do you really want to delete %u file from the current playlist?", @"Do you really want to delete all %u files from the current playlist?", trackcount), trackcount];
    }
    else if (ctx == DDB_ACTION_CTX_NOWPLAYING) {
        question = _(@"Do you really want to delete the currently playing file?");
    }

    // Not P_(): without the number in the text, its form for 1 would be wrong for 21 in some languages
    BOOL single = trackcount == 1 || ctx == DDB_ACTION_CTX_NOWPLAYING;
    NSString *consequence;
    if (!deadbeef->conf_get_int ("cocoaui.delete_use_bin", 1)) {
        consequence = single ? _(@"The file will be deleted permanently.") : _(@"The files will be deleted permanently.");
    }
    else {
        consequence = single ? _(DdbFileMovedToTrashText) : _(DdbFilesMovedToTrashText);
    }

    NSAlert *alert = [NSAlert new];
    alert.alertStyle = NSAlertStyleWarning;
    alert.messageText = _(@"Delete Files from Disk");
    if (question != nil) {
        alert.informativeText = [NSString stringWithFormat:@"%@ %@\n\n%@", question, consequence, _(@"(This dialog can be turned off in the Settings)")];
    }
    // Escape is set explicitly: AppKit gives it only to a button with the English title "Cancel"
    [alert addButtonWithTitle:_(@"Cancel")].keyEquivalent = @"\033";
    [alert addButtonWithTitle:_(@"Delete")];
#if defined(__MAC_OS_X_VERSION_MAX_ALLOWED) && __MAC_OS_X_VERSION_MAX_ALLOWED >= 101600
    if (@available(macOS 10.16, *)) {
        alert.buttons[1].hasDestructiveAction = YES;
    }
#endif
    return alert;
}

- (void)askForContext:(ddb_action_context_t)ctx trackCount:(unsigned)trackCount answer:(void (^)(BOOL shouldCancel))answer {
    if (!deadbeef->conf_get_int ("cocoaui.delete_files_confirm", 1)) {
        answer (NO);
        return;
    }
    self.alertPresenter ([self alertForContext:ctx trackCount:trackCount], self.window, ^(NSModalResponse returnCode) {
        BOOL shouldCancel = returnCode != NSAlertSecondButtonReturn;
        // Defer the execution to next tick,
        // to ensure that the alert is dismissed before proceeding.
        dispatch_async (dispatch_get_main_queue (), ^{
            answer (shouldCancel);
        });
    });
}

@end
