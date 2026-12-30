/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2016 Oleksiy Yakovenko and other contributors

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

#import "DdbShared.h"
#import "FilesNotWrittenAlert.h"
#import "Localization.h"
#import "ReplayGainScannerController.h"
#import "Weakify.h"

#include "rg_scanner.h"
#include <sys/time.h>

extern DB_functions_t *deadbeef;

static void
_scan_progress (int current, void *user_data);

static char *_title_tf;
static ddb_rg_scanner_t *_rg;

static NSMutableArray *g_rgControllers;

@interface ReplayGainScannerController () {
    ddb_rg_scanner_settings_t _rg_settings;
    struct timeval _rg_start_tv;
}
@property (nonatomic) int abort_flag;
@property (nonatomic) BOOL abortTagWriting;

- (void)progress:(int)current;
@end

@implementation ReplayGainScannerController

+ (BOOL)initPlugin {
    if (_rg) {
        return YES;
    }

    _rg = (ddb_rg_scanner_t *)deadbeef->plug_get_for_id ("rg_scanner");

    if (!_rg) {
        deadbeef->log ("rg_scanner plugin is not found");
        return NO;
    }

    if (_rg && _rg->misc.plugin.version_major != 1) {
        _rg = NULL;
        deadbeef->log ("Invalid version of rg_scanner plugin");
        return NO;
    }

    return YES;
}

/// The tracks belong to the scanner, also when it can't run
+ (BOOL)initPluginOrFreeTracks:(DB_playItem_t **)tracks count:(int)count {
    if ([self initPlugin]) {
        return YES;
    }
    for (int i = 0; i < count; i++) {
        deadbeef->pl_item_unref (tracks[i]);
    }
    free (tracks);
    return NO;
}

+ (ReplayGainScannerController *)runScanner:(int)mode forTracks:(DB_playItem_t **)tracks count:(int)count {
    if (![self initPluginOrFreeTracks:tracks count:count]) {
        return nil;
    }

    deadbeef->background_job_increment ();

    ReplayGainScannerController *ctl = [ReplayGainScannerController new];

    if (!_title_tf) {
        _title_tf = deadbeef->tf_compile ("%title%");
    }

    [ctl runScanner:mode forTracks:tracks count:count];
    if (!g_rgControllers) {
        g_rgControllers = [NSMutableArray new];
    }
    [g_rgControllers addObject:ctl];
    return ctl;
}

+ (ReplayGainScannerController *)removeRgTagsFromTracks:(DB_playItem_t **)tracks count:(int)count {
    if (![self initPluginOrFreeTracks:tracks count:count]) {
        return nil;
    }

    deadbeef->background_job_increment ();

    ReplayGainScannerController *ctl = [ReplayGainScannerController new];

    [ctl removeRgTagsFromTracks:tracks count:count];
    if (!g_rgControllers) {
        g_rgControllers = [NSMutableArray new];
    }
    [g_rgControllers addObject:ctl];
    return ctl;
}

+ (void)cleanup {
    g_rgControllers = nil;
}

- (NSPanel *)createProgressPanelWithTitle:(NSString *)title
                        frameAutosaveName:(NSString *)frameAutosaveName
                             cancelAction:(SEL)cancelAction
                             progressText:(NSTextField * __autoreleasing *)outProgressText
                        progressIndicator:(NSProgressIndicator * __autoreleasing *)outProgressIndicator
                              statusLabel:(NSTextField * __autoreleasing *)outStatusLabel {
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable | NSWindowStyleMaskUtilityWindow;
    NSPanel *panel = [[NSPanel alloc] initWithContentRect:NSMakeRect (139, 81, 458, 114)
                                                styleMask:styleMask
                                                  backing:NSBackingStoreBuffered
                                                    defer:NO];
    panel.title = title;
    panel.allowsToolTipsWhenApplicationIsInactive = NO;
    panel.autorecalculatesKeyViewLoop = NO;
    panel.hidesOnDeactivate = YES;
    panel.releasedWhenClosed = NO;
    panel.frameAutosaveName = frameAutosaveName;
    DdbOpenWindowCentered (panel);
    panel.contentMinSize = NSMakeSize (458, 84);

    NSView *contentView = panel.contentView;

    NSTextField *currentFileLabel = [NSTextField labelWithString:_(@"Current File:")];
    currentFileLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [currentFileLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *progressText = [NSTextField textFieldWithString:@""];
    progressText.translatesAutoresizingMaskIntoConstraints = NO;
    progressText.editable = NO;
    progressText.usesSingleLineMode = YES;
    progressText.lineBreakMode = NSLineBreakByTruncatingHead;
    progressText.allowsEditingTextAttributes = NO;

    NSProgressIndicator *progressIndicator = [[NSProgressIndicator alloc] initWithFrame:NSZeroRect];
    progressIndicator.translatesAutoresizingMaskIntoConstraints = NO;
    progressIndicator.style = NSProgressIndicatorStyleBar;
    progressIndicator.indeterminate = NO;
    progressIndicator.minValue = 0;
    progressIndicator.maxValue = 100;

    NSTextField *statusLabel = [NSTextField labelWithString:@""];
    statusLabel.translatesAutoresizingMaskIntoConstraints = NO;
    statusLabel.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];
    statusLabel.lineBreakMode = NSLineBreakByTruncatingTail;
    statusLabel.usesSingleLineMode = YES;
    [statusLabel setContentCompressionResistancePriority:250 forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSButton *cancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:cancelAction];
    cancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    cancelButton.keyEquivalent = @"\033";

    [contentView addSubview:currentFileLabel];
    [contentView addSubview:progressText];
    [contentView addSubview:progressIndicator];
    [contentView addSubview:statusLabel];
    [contentView addSubview:cancelButton];

    [NSLayoutConstraint activateConstraints:@[
        [currentFileLabel.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [progressText.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:18],
        [progressText.leadingAnchor constraintEqualToAnchor:currentFileLabel.trailingAnchor constant:8],
        [progressText.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [currentFileLabel.firstBaselineAnchor constraintEqualToAnchor:progressText.firstBaselineAnchor],

        [progressIndicator.topAnchor constraintEqualToAnchor:progressText.bottomAnchor constant:8],
        [progressIndicator.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [progressIndicator.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],

        [cancelButton.topAnchor constraintEqualToAnchor:progressIndicator.bottomAnchor constant:8],
        [cancelButton.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [cancelButton.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-16],

        [statusLabel.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [statusLabel.trailingAnchor constraintLessThanOrEqualToAnchor:cancelButton.leadingAnchor constant:-8],
        [statusLabel.centerYAnchor constraintEqualToAnchor:cancelButton.centerYAnchor],
    ]];

    *outProgressText = progressText;
    *outProgressIndicator = progressIndicator;
    *outStatusLabel = statusLabel;
    return panel;
}

- (NSNibName)windowNibName {
    return @"";
}

- (void)loadWindow {
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
    NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect (196, 240, 514, 270)
                                                   styleMask:styleMask
                                                     backing:NSBackingStoreBuffered
                                                       defer:NO];
    window.title = _(@"ReplayGain Scan Results");
    window.allowsToolTipsWhenApplicationIsInactive = NO;
    window.autorecalculatesKeyViewLoop = NO;
    window.releasedWhenClosed = NO;
    window.frameAutosaveName = @"rgScanResults";
    DdbOpenWindowCentered (window);

    NSView *contentView = window.contentView;
    contentView.wantsLayer = YES;

    NSScrollView *scrollView = [[NSScrollView alloc] initWithFrame:NSMakeRect (20, 55, 474, 195)];
    scrollView.translatesAutoresizingMaskIntoConstraints = NO;
    scrollView.hasVerticalScroller = YES;
    scrollView.hasHorizontalScroller = YES;
    scrollView.autohidesScrollers = YES;
    scrollView.borderType = NSBezelBorder;

    NSTableView *resultsTableView = [[NSTableView alloc] initWithFrame:NSMakeRect (0, 0, 472, 171)];
    resultsTableView.columnAutoresizingStyle = NSTableViewLastColumnOnlyAutoresizingStyle;
    resultsTableView.usesAlternatingRowBackgroundColors = YES;
    resultsTableView.allowsColumnReordering = NO;
    resultsTableView.intercellSpacing = NSMakeSize (3, 2);

    NSArray<NSDictionary *> *columns = @[
        @{ @"id": @"name", @"title": _(@"Name"), @"width": @114, @"min": @40 },
        @{ @"id": @"status", @"title": _(@"Status"), @"width": @72, @"min": @10 },
        @{ @"id": @"albumGain", @"title": _(@"Album Gain"), @"width": @67, @"min": @40 },
        @{ @"id": @"trackGain", @"title": _(@"Track Gain"), @"width": @61, @"min": @10 },
        @{ @"id": @"albumPeak", @"title": _(@"Album Peak"), @"width": @69, @"min": @10 },
        @{ @"id": @"trackPeak", @"title": _(@"Track Peak"), @"width": @68, @"min": @10 },
    ];
    for (NSDictionary *colInfo in columns) {
        NSTableColumn *col = [[NSTableColumn alloc] initWithIdentifier:colInfo[@"id"]];
        col.title = colInfo[@"title"];
        col.width = [colInfo[@"width"] doubleValue];
        col.minWidth = [colInfo[@"min"] doubleValue];
        col.resizingMask = NSTableColumnAutoresizingMask | NSTableColumnUserResizingMask;
        ((NSTextFieldCell *)col.dataCell).font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];
        col.headerCell.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];
        [resultsTableView addTableColumn:col];
    }

    scrollView.documentView = resultsTableView;

    NSTextField *resultStatusLabel = [NSTextField labelWithString:@""];
    resultStatusLabel.translatesAutoresizingMaskIntoConstraints = NO;
    resultStatusLabel.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];
    resultStatusLabel.lineBreakMode = NSLineBreakByTruncatingTail;
    resultStatusLabel.usesSingleLineMode = YES;
    [resultStatusLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [resultStatusLabel setContentCompressionResistancePriority:250 forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSButton *updateTagsButton = [NSButton buttonWithTitle:_(@"Update File Tags") target:self action:@selector(updateFileTagsAction:)];
    updateTagsButton.translatesAutoresizingMaskIntoConstraints = NO;

    NSButton *cancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(resultsCancelAction:)];
    cancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    cancelButton.keyEquivalent = @"\033";

    [contentView addSubview:scrollView];
    [contentView addSubview:resultStatusLabel];
    [contentView addSubview:updateTagsButton];
    [contentView addSubview:cancelButton];

    [NSLayoutConstraint activateConstraints:@[
        [scrollView.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:20],
        [scrollView.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [scrollView.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [scrollView.heightAnchor constraintGreaterThanOrEqualToConstant:100],

        [cancelButton.topAnchor constraintEqualToAnchor:scrollView.bottomAnchor constant:14],
        [cancelButton.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [cancelButton.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-20],
        [cancelButton.leadingAnchor constraintEqualToAnchor:updateTagsButton.trailingAnchor constant:12],

        [updateTagsButton.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-20],
        [updateTagsButton.leadingAnchor constraintGreaterThanOrEqualToAnchor:resultStatusLabel.trailingAnchor constant:8],

        [resultStatusLabel.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [resultStatusLabel.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-20],
        [resultStatusLabel.widthAnchor constraintGreaterThanOrEqualToConstant:50],
    ]];

    NSTextField *scanProgressText = nil;
    NSProgressIndicator *scanProgressIndicator = nil;
    NSTextField *scanStatusLabel = nil;
    self.scanProgressWindow = [self createProgressPanelWithTitle:_(@"ReplayGain Scan Progress")
                                               frameAutosaveName:@"rgScannerProgress"
                                                    cancelAction:@selector(progressCancelAction:)
                                                    progressText:&scanProgressText
                                               progressIndicator:&scanProgressIndicator
                                                     statusLabel:&scanStatusLabel];
    self.progressText = scanProgressText;
    self.progressIndicator = scanProgressIndicator;
    self.statusLabel = scanStatusLabel;

    NSTextField *updateTagsProgressText = nil;
    NSProgressIndicator *updateTagsProgressIndicator = nil;
    NSTextField *updateTagsStatusLabel = nil;
    self.updateTagsProgressWindow = [self createProgressPanelWithTitle:_(@"Updating File Tags Progress")
                                                     frameAutosaveName:@"rgUpdateTagsProgress"
                                                          cancelAction:@selector(updateTagsCancelAction:)
                                                          progressText:&updateTagsProgressText
                                                     progressIndicator:&updateTagsProgressIndicator
                                                           statusLabel:&updateTagsStatusLabel];
    self.updateTagsProgressText = updateTagsProgressText;
    self.updateTagsProgressIndicator = updateTagsProgressIndicator;
    self.updateTagsStatusLabel = updateTagsStatusLabel;

    self.resultsTableView = resultsTableView;
    self.resultStatusLabel = resultStatusLabel;
    self.window = window;
}

- (void)dealloc {
    if (_rg_settings.tracks) {
        for (int i = 0; i < _rg_settings.num_tracks; i++) {
            deadbeef->pl_item_unref (_rg_settings.tracks[i]);
        }
        free (_rg_settings.tracks);
    }
    if (_rg_settings.results) {
        free (_rg_settings.results);
    }
    memset (&_rg_settings, 0, sizeof (_rg_settings));
}

- (void)dismissController:(id)sender {
    [self.window close];
    [super dismissController:sender];
    if (g_rgControllers) {
        [g_rgControllers removeObject:self];
    }
}

- (IBAction)progressCancelAction:(id)sender {
    [self.window endSheet:self.scanProgressWindow returnCode:NSModalResponseCancel];
}

- (void)windowWillClose:(NSNotification *)notification {
    if (g_rgControllers) {
        [g_rgControllers removeObject:self];
    }
}

- (void)runScanner:(int)mode forTracks:(DB_playItem_t **)tracks count:(int)count {
    self.window.delegate = self;
    self.window.isVisible = YES;
    [self.window makeKeyWindow];

    [self.window beginSheet:_scanProgressWindow completionHandler:^(NSModalResponse returnCode) {
        if (returnCode == NSModalResponseCancel) {
            self.abort_flag = 1;
        }
    }];

    memset (&_rg_settings, 0, sizeof (ddb_rg_scanner_settings_t));
    _rg_settings._size = sizeof (ddb_rg_scanner_settings_t);
    _rg_settings.mode = mode;
    _rg_settings.tracks = tracks;
    _rg_settings.num_tracks = count;
    _rg_settings.ref_loudness = deadbeef->conf_get_float ("rg_scanner.target_db", DDB_RG_SCAN_DEFAULT_LOUDNESS);
    _rg_settings.results = calloc (count, sizeof (ddb_rg_scanner_result_t));
    _rg_settings.pabort = &_abort_flag;
    _rg_settings.progress_callback = _scan_progress;
    _rg_settings.progress_cb_user_data = (__bridge void *)self;

    gettimeofday (&_rg_start_tv, NULL);
    [self progress:0];

    dispatch_queue_t aQueue = dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0);
    weakify(self);
    dispatch_async(aQueue, ^{
        strongify(self);
        if (self == nil) {
            return;
        }
        _rg->scan (&self->_rg_settings);
        deadbeef->background_job_decrement ();
        dispatch_async(dispatch_get_main_queue(), ^{
            if (self.abort_flag) {
                [self dismissController:self];
                return;
            }
            [self scanFinished];
        });
    });
}

- (NSString *)pathOfTrack:(DB_playItem_t *)track {
    deadbeef->pl_lock ();
    NSString *path = @(deadbeef->pl_find_meta_raw (track, ":URI") ?: "");
    deadbeef->pl_unlock ();
    return path;
}

/// One message for all files of the run which couldn't be written, after the windows of the run are gone
- (void)reportFilesNotWritten:(NSArray<NSString *> *)paths {
    if (paths.count == 0) {
        return;
    }

    // the list may show the values which were being written
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);

    NSAlert *alert = DdbAlertForFilesNotWritten (paths);
    NSWindow *window = NSApp.mainWindow;
    if (window != nil && window != self.window && window.isVisible) {
        [alert beginSheetModalForWindow:window completionHandler:^(NSModalResponse returnCode) {
        }];
    }
    else {
        [alert runModal];
    }
}

- (void)removeRgTagsFromTracks:(DB_playItem_t **)tracks count:(int)count {
    memset (&_rg_settings, 0, sizeof (ddb_rg_scanner_settings_t));
    _rg_settings._size = sizeof (ddb_rg_scanner_settings_t);
    _rg_settings.tracks = tracks;
    _rg_settings.num_tracks = count;

    (void)self.window; // access main window to make sure the NIB is loaded
    _updateTagsProgressWindow.isVisible = YES;
    _abortTagWriting = NO;

    weakify(self);
    dispatch_queue_t aQueue = dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0);
    dispatch_async(aQueue, ^{
        strongify(self);
        if (self == nil) {
            return;
        }
        NSMutableOrderedSet<NSString *> *failedFiles = [NSMutableOrderedSet new];
        for (int i = 0; i < self->_rg_settings.num_tracks; i++) {
            if (_rg->remove (self->_rg_settings.tracks[i]) != 0) {
                [failedFiles addObject:[self pathOfTrack:self->_rg_settings.tracks[i]]];
            }
            if (self.abortTagWriting) {
                break;
            }
            dispatch_async(dispatch_get_main_queue(), ^{
                // progress
                deadbeef->pl_lock ();
                NSString *path = @(deadbeef->pl_find_meta_raw (self->_rg_settings.tracks[i], ":URI"));
                deadbeef->pl_unlock ();
                self.updateTagsProgressText.stringValue = path;
                self.updateTagsProgressIndicator.doubleValue = (double)i/self->_rg_settings.num_tracks*100;
            });
        }
        deadbeef->pl_save_all ();
        deadbeef->background_job_decrement ();
        dispatch_async(dispatch_get_main_queue(), ^{
            [self.updateTagsProgressWindow close];
            [self dismissController:self];
            [self reportFilesNotWritten:failedFiles.array];
        });
    });
}


- (NSString *)formatTime:(float)sec extraPrecise:(BOOL)extraPrecise {
    int hr;
    int min;
    hr = (int)floor (sec / 3600);
    sec -= hr * 3600;
    min = (int)floor (sec / 60);
    sec -= min * 60;

    if (extraPrecise) {
        if (hr > 0) {
            return [NSString stringWithFormat:@"%d:%02d:%0.3f", hr, min, sec];
        }
        return [NSString stringWithFormat:@"%02d:%0.3f", min, sec];
    }
    if (hr > 0) {
        return [NSString stringWithFormat:@"%d:%02d:%02d", hr, min, (int)floor(sec)];
    }
    return [NSString stringWithFormat:@"%02d:%02d", min, (int)floor(sec)];
}

- (float)getScanSpeed:(uint64_t)cd_samples_processed overTime:(float)time {
    return cd_samples_processed / 44100.f / time;
}

- (void)progress:(int)current {
    deadbeef->pl_lock ();
    const char *uri = deadbeef->pl_find_meta (_rg_settings.tracks[current], ":URI");

    _progressText.stringValue = @(uri);
    _progressIndicator.doubleValue = (double)current/_rg_settings.num_tracks*100;

    struct timeval tv;
    gettimeofday (&tv, NULL);
    float timePassed = (tv.tv_sec-_rg_start_tv.tv_sec) + (tv.tv_usec - _rg_start_tv.tv_usec) / 1000000.f;
    if (timePassed > 0 && _rg_settings.cd_samples_processed > 0 && current > 0) {
        float speed = [self getScanSpeed:_rg_settings.cd_samples_processed overTime:timePassed];
        float predicted_samples_total = _rg_settings.cd_samples_processed / (float)current * _rg_settings.num_tracks;

        float frac = (float)((double)predicted_samples_total / _rg_settings.cd_samples_processed);
        float est = timePassed * frac;

        NSString *elapsed = [self formatTime:timePassed extraPrecise:NO];
        NSString *estimated = [self formatTime:est extraPrecise:NO];

        _statusLabel.stringValue = [NSString stringWithFormat:P_(@"Time elapsed: %@, estimated: %@, speed: %0.2fx (%i of %i file)", @"Time elapsed: %@, estimated: %@, speed: %0.2fx (%i of %i files)", _rg_settings.num_tracks), elapsed, estimated, speed, current, _rg_settings.num_tracks];
    }
    else {
        _statusLabel.stringValue = @"";
    }

    deadbeef->pl_unlock ();
}

- (void)scanFinished {
    struct timeval tv;
    gettimeofday (&tv, NULL);
    float timePassed = (tv.tv_sec-_rg_start_tv.tv_sec) + (tv.tv_usec - _rg_start_tv.tv_usec) / 1000000.f;
    NSString *elapsed = [self formatTime:timePassed extraPrecise:YES];
    float speed = [self getScanSpeed:_rg_settings.cd_samples_processed overTime:timePassed];
    _resultStatusLabel.stringValue = [NSString stringWithFormat:_(@"Calculated in: %@, speed: %0.2fx"), elapsed, speed];

    [self.window endSheet:_scanProgressWindow returnCode:NSModalResponseOK];
    _resultsTableView.dataSource = self;
    [_resultsTableView reloadData];
}

- (IBAction)updateFileTagsAction:(id)sender {
    [self.window beginSheet:_updateTagsProgressWindow completionHandler:^(NSModalResponse returnCode) {
    }];

    _abortTagWriting = NO;
    dispatch_queue_t aQueue = dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0);

    weakify(self);

    dispatch_async(aQueue, ^{
        strongify(self);
        if (self == nil) {
            return;
        }
        NSMutableOrderedSet<NSString *> *failedFiles = [NSMutableOrderedSet new];
        for (int i = 0; i < self->_rg_settings.num_tracks; i++) {
            if (self.abortTagWriting) {
                break;
            }

            if (self->_rg_settings.results[i].scan_result == DDB_RG_SCAN_RESULT_SUCCESS) {
                NSString *path = [self pathOfTrack:self->_rg_settings.tracks[i]];
                dispatch_async(dispatch_get_main_queue(), ^{
                    self.updateTagsProgressText.stringValue = path;
                    self.updateTagsProgressIndicator.doubleValue = (double)i/self->_rg_settings.num_tracks*100;
                });

                uint32_t flags = (1<<DDB_REPLAYGAIN_TRACKGAIN)|(1<<DDB_REPLAYGAIN_TRACKPEAK);
                if (self->_rg_settings.mode != DDB_RG_SCAN_MODE_TRACK) {
                    flags |= (1<<DDB_REPLAYGAIN_ALBUMGAIN)|(1<<DDB_REPLAYGAIN_ALBUMPEAK);
                }
                if (_rg->apply (self->_rg_settings.tracks[i], flags, self->_rg_settings.results[i].track_gain, self->_rg_settings.results[i].track_peak, self->_rg_settings.results[i].album_gain, self->_rg_settings.results[i].album_peak) != 0) {
                    [failedFiles addObject:path];
                }
            }
        }
        deadbeef->pl_save_all ();

        dispatch_async(dispatch_get_main_queue(), ^{
            [self.window endSheet:self.updateTagsProgressWindow returnCode:NSModalResponseOK];
            [self dismissController:self];
            [self reportFilesNotWritten:failedFiles.array];
        });
    });
}

- (IBAction)resultsCancelAction:(id)sender {
    [self dismissController:self];
}

- (IBAction)updateTagsCancelAction:(id)sender {
    _abortTagWriting = YES;
}

// NSTableViewDataSource
- (NSInteger)numberOfRowsInTableView:(NSTableView *)aTableView
{
    return _rg_settings.num_tracks;
}

- (id)tableView:(NSTableView *)aTableView objectValueForTableColumn:(NSTableColumn *)aTableColumn row:(NSInteger)rowIndex {
    DB_playItem_t *it = _rg_settings.tracks[rowIndex];
    NSUInteger colIdx = [aTableView.tableColumns indexOfObject:aTableColumn];

    NSString *status_str[] = {
        _(@"Success"),
        _(@"File not found"),
        _(@"Invalid file"),
    };

    switch (colIdx) {
    case 0: {
            ddb_tf_context_t ctx;
            memset (&ctx, 0, sizeof(ctx));
            ctx._size = sizeof (ddb_tf_context_t);
            ctx.it = it;

            char buffer[100];
            deadbeef->tf_eval (&ctx, _title_tf, buffer, sizeof (buffer));
            return @(buffer);
        }
        break;
    case 1:
        return -_rg_settings.results[rowIndex].scan_result < 3 ? status_str[-_rg_settings.results[rowIndex].scan_result] : _(@"Unknown error");
    case 2:
        return _rg_settings.mode == DDB_RG_SCAN_MODE_TRACK ? @"" : [NSString stringWithFormat:@"%0.2f dB", _rg_settings.results[rowIndex].album_gain];
    case 3:
        return [NSString stringWithFormat:@"%0.2f dB", _rg_settings.results[rowIndex].track_gain];
    case 4:
        return _rg_settings.mode == DDB_RG_SCAN_MODE_TRACK ? @"" : [NSString stringWithFormat:@"%0.6f", _rg_settings.results[rowIndex].album_peak];
    case 5:
        return [NSString stringWithFormat:@"%0.6f", _rg_settings.results[rowIndex].track_peak];
    }

    return @"Placeholder";
}

@end

static void
_scan_progress (int current, void *user_data) {
    dispatch_async(dispatch_get_main_queue(), ^{
        ReplayGainScannerController *ctl = (__bridge ReplayGainScannerController *)user_data;
        [ctl progress:current];
    });
}
