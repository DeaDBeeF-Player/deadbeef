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

#import "DdbPlatform.h"
#import "FileManagerOpener.h"
#import "Localization.h"
#include "fileuri.h"

extern DB_functions_t *deadbeef;

/// So many windows are opened without a question
static const NSUInteger _maxWindowsWithoutQuestion = 5;

@interface FileManagerOpener ()

@property (nonatomic) BOOL windowPerFile;
@property (nonatomic, copy) FileManagerOpenerAlertPresenter alertPresenter;
@property (nonatomic, copy) FileManagerOpenerFilePresenter filePresenter;

@end

@implementation FileManagerOpener

- (instancetype)init {
    return [self initWithWindowPerFile:DdbFileManagerOpensWindowPerFile alertPresenter:^(NSAlert *alert, NSWindow *window, void (^completionHandler) (NSModalResponse)) {
        if (window == nil) {
            completionHandler (NSModalResponseCancel);
            return;
        }
        [alert beginSheetModalForWindow:window completionHandler:completionHandler];
    } filePresenter:^(NSArray<NSURL *> *files) {
        [NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:files];
    }];
}

- (instancetype)initWithWindowPerFile:(BOOL)windowPerFile alertPresenter:(FileManagerOpenerAlertPresenter)alertPresenter filePresenter:(FileManagerOpenerFilePresenter)filePresenter {
    self = [super init];
    if (self != nil) {
        _windowPerFile = windowPerFile;
        _alertPresenter = [alertPresenter copy];
        _filePresenter = [filePresenter copy];
    }
    return self;
}

- (NSArray<NSURL *> *)filesOfTracks:(TrackList *)tracks {
    NSMutableOrderedSet<NSString *> *paths = [NSMutableOrderedSet new];
    deadbeef->pl_lock ();
    for (int i = 0; i < tracks.count; i++) {
        const char *path = ddb_file_uri_path (deadbeef->pl_find_meta (tracks.tracks[i], ":URI"));
        NSString *string = path != NULL ? @(path) : nil; // (nil if it isn't UTF-8)
        if (string != nil) {
            [paths addObject:string];
        }
    }
    deadbeef->pl_unlock ();

    NSMutableArray<NSURL *> *files = [NSMutableArray arrayWithCapacity:paths.count];
    for (NSString *path in paths) {
        [files addObject:[NSURL fileURLWithPath:path isDirectory:NO]];
    }
    return files;
}

- (NSUInteger)windowCountForFiles:(NSArray<NSURL *> *)files {
    if (self.windowPerFile) {
        return files.count;
    }
    NSMutableSet<NSString *> *folders = [NSMutableSet new];
    for (NSURL *file in files) {
        [folders addObject:file.path.stringByDeletingLastPathComponent];
    }
    return folders.count;
}

- (NSAlert *)alertForWindowCount:(NSUInteger)windowCount {
    unsigned count = (unsigned)windowCount;
    NSAlert *alert = [NSAlert new];
    alert.alertStyle = NSAlertStyleWarning;
    alert.messageText = [NSString stringWithFormat:_(@"Show in %@"), _(DdbFileManagerName)];
    if (self.windowPerFile) {
        alert.informativeText = [NSString stringWithFormat:P_(@"Do you really want to show %u file? Each file opens a window of its own.", @"Do you really want to show %u files? Each file opens a window of its own.", count), count];
    }
    else {
        alert.informativeText = [NSString stringWithFormat:P_(@"Do you really want to show %u folder? Each folder opens a window of its own.", @"Do you really want to show %u folders? Each folder opens a window of its own.", count), count];
    }
    // Escape is set explicitly: AppKit gives it only to a button with the English title "Cancel"
    [alert addButtonWithTitle:_(@"Cancel")].keyEquivalent = @"\033";
    [alert addButtonWithTitle:_(@"Show")];
    return alert;
}

- (void)showFilesOfTracks:(TrackList *)tracks window:(NSWindow *)window {
    NSArray<NSURL *> *files = [self filesOfTracks:tracks];
    if (files.count == 0) {
        return;
    }
    NSUInteger windowCount = [self windowCountForFiles:files];
    if (windowCount <= _maxWindowsWithoutQuestion) {
        self.filePresenter (files);
        return;
    }
    self.alertPresenter ([self alertForWindowCount:windowCount], window, ^(NSModalResponse response) {
        if (response == NSAlertSecondButtonReturn) {
            // On the next tick, when the question is gone: opening the windows can take a while
            dispatch_async (dispatch_get_main_queue (), ^{
                self.filePresenter (files);
            });
        }
    });
}

@end
