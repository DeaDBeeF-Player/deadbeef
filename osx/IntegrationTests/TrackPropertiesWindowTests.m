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
#import "AddNewFieldWindowController.h"
#import "EditMultipleValuesWindowController.h"
#import "MediaLibraryItem.h"
#import "TrackPropertiesListViewController.h"
#import "TrackPropertiesWindowController.h"

extern DB_functions_t *deadbeef;

@interface TrackPropertiesListViewController (WindowTests)

@property (nonatomic) NSTableView *tableView;
@property (nonatomic) AddNewFieldWindowController *addNewFieldWindowController;
@property (nonatomic) EditMultipleValuesWindowController *editMultipleValuesWindowController;

- (IBAction)addNewField:(id)sender;
- (IBAction)editInPlaceAction:(id)sender;
- (IBAction)editValueAction:(id)sender;

@end

@interface AddNewFieldWindowController (WindowTests)

- (IBAction)okAddFieldPanelAction:(id)sender;

@end

@interface EditMultipleValuesWindowController (WindowTests)

- (IBAction)okEditMultipleValuesAction:(id)sender;

@end

@interface TrackPropertiesWindowController (Tests)

@property (nonatomic) TrackPropertiesListViewController *metadataListViewController;
@property (nonatomic) TrackPropertiesListViewController *propertiesListViewController;
@property (nonatomic) NSButton *applyButton;
@property (nonatomic) NSTextField *filename;

- (void)askToSaveChanges:(void (^)(NSModalResponse returnCode))completion;
- (IBAction)reloadTrackPropertiesAction:(id)sender;
- (IBAction)applyTrackPropertiesAction:(id)sender;
- (IBAction)okTrackPropertiesAction:(id)sender;
- (void)reportFilesNotWritten:(NSArray<NSString *> *)paths;

@end

/// Keeps the reports instead of showing them, and counts the questions
@interface TestTrackPropertiesWindowController : TrackPropertiesWindowController

@property (nonatomic) NSArray<NSString *> *notWritten;
@property (nonatomic) int questionCount;

@end

@implementation TestTrackPropertiesWindowController

- (void)reportFilesNotWritten:(NSArray<NSString *> *)paths {
    self.notWritten = paths;
}

- (void)askToSaveChanges:(void (^)(NSModalResponse returnCode))completion {
    self.questionCount++;
    [super askToSaveChanges:completion];
}

@end

/// An item of the media library with a track which is given to it
@interface TestMediaLibraryItem : MediaLibraryItem

@property (nonatomic) ddb_playItem_t *testTrack;

@end

@implementation TestMediaLibraryItem

- (ddb_playItem_t *)playItem {
    return self.testTrack;
}

@end

#pragma mark - Fake decoder

// The paths which were written, and those which can't be
static NSMutableArray<NSString *> *_written;
static NSSet<NSString *> *_failing;

// A track of the playlist, and its title while the file is written
static DB_playItem_t *_watchedTrack;
static NSString *_titleWhileWriting;

static int
_write_metadata (DB_playItem_t *it) {
    deadbeef->pl_lock ();
    NSString *path = @(deadbeef->pl_find_meta_raw (it, ":URI"));
    if (_watchedTrack != NULL) {
        _titleWhileWriting = @(deadbeef->pl_find_meta_raw (_watchedTrack, "title"));
    }
    // the writers of some formats change internal fields and flags
    deadbeef->pl_replace_meta (it, ":TESTFIELD", "written");
    deadbeef->pl_set_item_flags (it, deadbeef->pl_get_item_flags (it) | DDB_TAG_ID3V24);
    deadbeef->pl_unlock ();
    @synchronized (_written) {
        [_written addObject:path];
    }
    return [_failing containsObject:path] ? -1 : 0;
}

// A file which has other tags than those which were written
static int
_read_metadata (DB_playItem_t *it) {
    deadbeef->pl_delete_all_meta (it);
    deadbeef->pl_add_meta (it, "title", "Read");
    deadbeef->pl_add_meta (it, "mood", "Read");
    return 0;
}

static DB_decoder_t _decoder = {
    .plugin.id = "tagtest",
    .write_metadata = _write_metadata,
};

static DB_decoder_t *_decoders[] = { &_decoder, NULL };

static DB_decoder_t **
_plug_get_decoder_list (void) {
    return _decoders;
}

static int
_sendmessage (uint32_t id, uintptr_t ctx, uint32_t p1, uint32_t p2) {
    return 0;
}

static NSMutableArray<NSString *> *_logged;

static void
_log (const char *fmt, ...) {
    va_list args;
    va_start (args, fmt);
    [_logged addObject:[[NSString alloc] initWithFormat:@(fmt) arguments:args]];
    va_end (args);
}

#pragma mark -

/// The window with tracks of a playlist, which have no files
@interface TrackPropertiesWindowTests : XCTestCase <TrackPropertiesWindowControllerDelegate>

@property (nonatomic) TestTrackPropertiesWindowController *controller;
@property (nonatomic, readonly) TrackPropertiesListViewController *list;
@property (nonatomic) DB_functions_t *originalApi;
@property (nonatomic) BOOL updated;
@property (nonatomic) BOOL closed;

@end

@implementation TrackPropertiesWindowTests

- (void)setUp {
    [NSApplication sharedApplication];

    static DB_functions_t api;
    api = *deadbeef;
    api.plug_get_decoder_list = _plug_get_decoder_list;
    api.sendmessage = _sendmessage;
    api.log = _log;
    _watchedTrack = NULL;
    _titleWhileWriting = nil;
    _decoder.read_metadata = NULL;
    _logged = [NSMutableArray new];
    self.originalApi = deadbeef;
    deadbeef = &api;
    _written = [NSMutableArray new];
    _failing = [NSSet new];

    self.controller = [TestTrackPropertiesWindowController new];
    self.controller.delegate = self;
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector (windowWillClose:) name:NSWindowWillCloseNotification object:self.controller.window];
}

- (void)tearDown {
    [NSNotificationCenter.defaultCenter removeObserver:self];
    NSWindow *window = self.controller.window;
    if (window.attachedSheet != nil) {
        [window endSheet:window.attachedSheet returnCode:NSModalResponseCancel];
        [self waitUntil:^{
            return (BOOL)(window.attachedSheet == nil);
        }];
    }
    [window orderOut:nil];
    [self.list.tableView abortEditing];
    self.list.isModified = NO; // otherwise the window asks
    [self.controller setPlaylist:NULL context:DDB_ACTION_CTX_PLAYLIST];
    self.controller = nil;
    deadbeef = self.originalApi;
}

- (void)windowWillClose:(NSNotification *)notification {
    self.closed = YES;
}

- (void)trackPropertiesWindowControllerDidUpdateTracks:(TrackPropertiesWindowController *)windowController {
    self.updated = YES;
}

- (TrackPropertiesListViewController *)list {
    return self.controller.metadataListViewController;
}

- (BOOL)waitUntil:(BOOL (^)(void))condition {
    NSDate *end = [NSDate dateWithTimeIntervalSinceNow:5];
    while (!condition () && end.timeIntervalSinceNow > 0) {
        [NSRunLoop.currentRunLoop runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.01]];
    }
    return condition ();
}

- (void)waitUntilWritten {
    XCTAssertTrue ([self waitUntil:^{
        return self.updated;
    }]);
    self.updated = NO;
}

- (NSString *)pathForTitle:(NSString *)title {
    return [NSString stringWithFormat:@"/nonexistent/%@.fake", title];
}

/// Shows new tracks with these titles in the window
- (void)showTracksWithTitles:(NSArray<NSString *> *)titles {
    ddb_playlist_t *plt = deadbeef->plt_alloc ("test");
    ddb_playItem_t *after = NULL;
    for (NSString *title in titles) {
        ddb_playItem_t *track = deadbeef->pl_item_alloc_init ([self pathForTitle:title].UTF8String, "tagtest");
        deadbeef->pl_add_meta (track, "title", title.UTF8String);
        deadbeef->plt_insert_item (plt, after, track);
        deadbeef->pl_item_unref (track); // the playlist has a reference
        after = track;
    }
    [self.controller setPlaylist:plt context:DDB_ACTION_CTX_PLAYLIST];
    deadbeef->plt_unref (plt); // the window has a reference
}

- (NSArray<NSString *> *)valuesOfTrack:(int)index key:(const char *)key {
    NSMutableArray *values = [NSMutableArray new];
    deadbeef->pl_lock ();
    DB_metaInfo_t *meta = deadbeef->pl_meta_for_key (self.list.tracks[index], key);
    if (meta != NULL) {
        for (const char *p = meta->value; p < meta->value + meta->valuesize; p += strlen (p) + 1) {
            [values addObject:@(p)];
        }
    }
    deadbeef->pl_unlock ();
    return values;
}

- (TrackPropertiesListItem *)itemForKey:(NSString *)key {
    for (TrackPropertiesListItem *item in self.list.store) {
        if ([item.key isEqualToString:key]) {
            return item;
        }
    }
    return nil;
}

- (void)selectKey:(NSString *)key {
    NSUInteger row = [self.list.store indexOfObject:[self itemForKey:key]];
    [self.list.tableView selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO];
}

/// Starts the edit of the value in the table, and types the text without ending the edit
- (void)typeText:(NSString *)text forKey:(NSString *)key {
    [self selectKey:key];
    [self.list editInPlaceAction:nil];
    [self typeText:text inEditor:self.list.tableView.currentEditor];
}

- (void)typeText:(NSString *)text inEditor:(NSText *)editor {
    XCTAssertNotNil (editor);
    [(NSTextView *)editor insertText:text replacementRange:NSMakeRange (0, editor.string.length)];
}

- (void)setValue:(NSString *)value forKeyInTable:(NSString *)key {
    [self typeText:value forKey:key];
    [self.controller.window makeFirstResponder:self.list.tableView];
}

- (EditMultipleValuesWindowController *)openDialogForKey:(NSString *)key {
    [self selectKey:key];
    [self.list editValueAction:nil];
    return self.list.editMultipleValuesWindowController;
}

/// The field with an individual value in the "Edit" dialog, which is being edited
- (NSTextField *)editFieldInRow:(NSInteger)row ofDialog:(EditMultipleValuesWindowController *)dialog {
    [dialog.multiValueTabView selectTabViewItemWithIdentifier:@"individualValues"];
    [dialog.window layoutIfNeeded];
    NSTableView *table = dialog.multiValueTableView;
    NSTableCellView *view = [table viewAtColumn:[table columnWithIdentifier:@"Field"] row:row makeIfNecessary:YES];
    XCTAssertTrue ([dialog.window makeFirstResponder:view.textField]);
    XCTAssertNotNil (view.textField.currentEditor);
    return view.textField;
}

#pragma mark - Splitting at ";"

- (NSArray<NSString *> *)storedValuesForText:(NSString *)text {
    [self showTracksWithTitles:@[@"Title"]];
    TrackPropertiesListItem *item = [TrackPropertiesListItem new];
    item.key = @"artist";
    item.values = [@[text] mutableCopy];
    [item storeInTracks:self.list.tracks];
    return [self valuesOfTrack:0 key:"artist"];
}

- (void)test_storeValues_oneCharacterAfterSpace_isKept {
    XCTAssertEqualObjects ([self storedValuesForText:@"A; B; C"], (@[@"A", @"B", @"C"]));
}

- (void)test_storeValues_oneCharacterAfterSeveralSpaces_isKept {
    XCTAssertEqualObjects ([self storedValuesForText:@"  1;   2"], (@[@"1", @"2"]));
}

- (void)test_storeValues_onlySpaces_areLeftOut {
    XCTAssertEqualObjects ([self storedValuesForText:@"First; ;  ;Second"], (@[@"First", @"Second"]));
}

#pragma mark - A value which is still being typed

- (void)test_apply_whileTyping_writesTypedText {
    [self showTracksWithTitles:@[@"One", @"Two"]];
    [self typeText:@"Typed" forKey:@"artist"];
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"artist"], @[@"Typed"]);
    XCTAssertEqualObjects ([self valuesOfTrack:1 key:"artist"], @[@"Typed"]);
    XCTAssertEqual (_written.count, 2);
    XCTAssertFalse (self.closed);
    XCTAssertFalse (self.controller.applyButton.enabled);
}

- (void)test_ok_whileTyping_writesTypedTextAndCloses {
    [self showTracksWithTitles:@[@"One"]];
    [self typeText:@"Typed" forKey:@"title"];
    [self.controller okTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"title"], @[@"Typed"]);
    XCTAssertTrue (self.closed);
}

- (void)test_applyButton_whileTyping_isEnabledUntilEditIsCancelled {
    [self showTracksWithTitles:@[@"One"]];
    XCTAssertFalse (self.controller.applyButton.enabled);
    [self typeText:@"Typed" forKey:@"title"];
    XCTAssertTrue (self.controller.applyButton.enabled);
    [(NSTextView *)self.list.tableView.currentEditor doCommandBySelector:@selector (cancelOperation:)];
    XCTAssertFalse (self.controller.applyButton.enabled);
    XCTAssertEqualObjects ([self itemForKey:@"title"].values, @[@"One"]);
}

- (void)test_applyButton_typedTextIsTheOldValue_isDisabledAfterEdit {
    [self showTracksWithTitles:@[@"One"]];
    [self setValue:@"One" forKeyInTable:@"title"];
    XCTAssertTrue ([self waitUntil:^{
        return (BOOL)!self.controller.applyButton.enabled;
    }]);
}

- (void)test_close_whileTyping_asks {
    [self showTracksWithTitles:@[@"One"]];
    [self typeText:@"Typed" forKey:@"title"];
    XCTAssertFalse ([self.controller windowShouldClose:self.controller.window]);
    XCTAssertTrue (self.list.isModified);
    XCTAssertEqualObjects ([self itemForKey:@"title"].values, @[@"Typed"]);
}

- (void)test_close_editWithoutTyping_doesNotAsk {
    [self showTracksWithTitles:@[@"One"]];
    [self selectKey:@"title"];
    [self.list editInPlaceAction:nil];
    XCTAssertTrue ([self.controller windowShouldClose:self.controller.window]);
}

- (void)test_showOtherTracks_whileTyping_asksAndTypedTextDoesNotGetToThem {
    [self showTracksWithTitles:@[@"One"]];
    [self typeText:@"Typed" forKey:@"title"];
    [self showTracksWithTitles:@[@"Two"]];
    XCTAssertEqual (self.controller.questionCount, 1);
    XCTAssertEqualObjects ([self itemForKey:@"title"].values, @[@"Typed"]);
    if (![self answerQuestion:NSAlertSecondButtonReturn]) {
        return;
    }
    XCTAssertEqual (self.list.tableView.editedRow, -1);
    [self.controller.window makeFirstResponder:nil];
    XCTAssertEqualObjects ([self itemForKey:@"title"].values, @[@"Two"]);
    XCTAssertFalse (self.list.isModified);
    XCTAssertFalse (self.controller.applyButton.enabled);
}

- (void)test_showOtherTracks_dialogIsOpen_closesDialog {
    [self showTracksWithTitles:@[@"One", @"Two"]];
    [self openDialogForKey:@"title"];
    [self showTracksWithTitles:@[@"Three"]];
    XCTAssertTrue ([self waitUntil:^{
        return (BOOL)(self.controller.window.attachedSheet == nil);
    }]);
    XCTAssertEqualObjects ([self itemForKey:@"title"].values, @[@"Three"]);
}

- (void)test_dialogWithIndividualValues_okWhileTyping_storesTypedText {
    [self showTracksWithTitles:@[@"One", @"Two"]];
    EditMultipleValuesWindowController *dialog = [self openDialogForKey:@"title"];
    [self typeText:@"Typed" inEditor:[self editFieldInRow:1 ofDialog:dialog].currentEditor];
    [dialog okEditMultipleValuesAction:nil];
    XCTAssertEqualObjects ([self itemForKey:@"title"].values, (@[@"One", @"Typed"]));
}

#pragma mark - Other tracks while there are unsaved changes

/// Shows a playlist with three tracks, of which those of the given titles are selected
- (ddb_playlist_t *)playlistOfThreeTracks {
    ddb_playlist_t *plt = deadbeef->plt_alloc ("test");
    ddb_playItem_t *after = NULL;
    for (NSString *title in @[@"One", @"Two", @"Three"]) {
        ddb_playItem_t *track = deadbeef->pl_item_alloc_init ([self pathForTitle:title].UTF8String, "tagtest");
        deadbeef->pl_add_meta (track, "title", title.UTF8String);
        deadbeef->plt_insert_item (plt, after, track);
        deadbeef->pl_item_unref (track); // the playlist has a reference
        after = track;
    }
    return plt;
}

/// Selects one track of the playlist, and asks the window to show the selection
- (void)showTrack:(int)index ofPlaylist:(ddb_playlist_t *)plt {
    [self selectTrack:index ofPlaylist:plt];
    [self.controller setPlaylist:plt context:DDB_ACTION_CTX_SELECTION];
}

- (void)selectTrack:(int)index ofPlaylist:(ddb_playlist_t *)plt {
    deadbeef->plt_deselect_all (plt);
    DB_playItem_t *track = deadbeef->plt_get_item_for_idx (plt, index, PL_MAIN);
    deadbeef->pl_set_selected (track, 1);
    deadbeef->pl_item_unref (track);
}

/// Answers the question which the window shows, and waits until it is gone
- (BOOL)answerQuestion:(NSModalResponse)response {
    NSWindow *window = self.controller.window;
    NSWindow *question = window.attachedSheet;
    XCTAssertNotNil (question, @"no question");
    if (question == nil) {
        return NO;
    }
    __block BOOL ended = NO;
    id observer = [NSNotificationCenter.defaultCenter addObserverForName:NSWindowDidEndSheetNotification object:window queue:nil usingBlock:^(NSNotification *note) {
        ended = YES;
    }];
    [window endSheet:question returnCode:response];
    XCTAssertTrue ([self waitUntil:^{
        return ended;
    }]);
    [NSNotificationCenter.defaultCenter removeObserver:observer];
    return YES;
}

- (void)assertShowsTitle:(NSString *)title path:(NSString *)path modified:(BOOL)modified {
    XCTAssertEqual (self.list.numtracks, 1);
    XCTAssertEqualObjects ([self itemForKey:@"title"].values, @[title]);
    XCTAssertEqualObjects (self.controller.filename.stringValue, [self pathForTitle:path]);
    XCTAssertEqual (self.list.isModified, modified);
}

/// Shows the first of three tracks, changes its title, and asks to show the second one
- (ddb_playlist_t *)showSecondTrackWithUnsavedChanges {
    ddb_playlist_t *plt = [self playlistOfThreeTracks];
    [self showTrack:0 ofPlaylist:plt];
    [self setValue:@"Edited" forKeyInTable:@"title"];
    [self showTrack:1 ofPlaylist:plt];
    return plt;
}

- (void)test_showOtherTracks_noChanges_doesNotAsk {
    ddb_playlist_t *plt = [self playlistOfThreeTracks];
    [self showTrack:0 ofPlaylist:plt];
    [self showTrack:1 ofPlaylist:plt];
    XCTAssertEqual (self.controller.questionCount, 0);
    [self assertShowsTitle:@"Two" path:@"Two" modified:NO];
    deadbeef->plt_unref (plt);
}

- (void)test_showOtherTracks_unsavedChanges_asksAndKeepsEverything {
    ddb_playlist_t *plt = [self showSecondTrackWithUnsavedChanges];
    XCTAssertEqual (self.controller.questionCount, 1);
    XCTAssertNotNil (self.controller.window.attachedSheet);
    [self assertShowsTitle:@"Edited" path:@"One" modified:YES];
    deadbeef->plt_unref (plt);
}

- (void)test_showOtherTracks_cancel_keepsEverythingAndAsksAgain {
    ddb_playlist_t *plt = [self showSecondTrackWithUnsavedChanges];
    if ([self answerQuestion:NSAlertThirdButtonReturn]) {
        [self assertShowsTitle:@"Edited" path:@"One" modified:YES];
        [self showTrack:2 ofPlaylist:plt];
        XCTAssertEqual (self.controller.questionCount, 2);
        [self assertShowsTitle:@"Edited" path:@"One" modified:YES];
    }
    deadbeef->plt_unref (plt);
}

- (void)test_showOtherTracks_dontSave_showsThemWithoutWriting {
    ddb_playlist_t *plt = [self showSecondTrackWithUnsavedChanges];
    if ([self answerQuestion:NSAlertSecondButtonReturn]) {
        [self assertShowsTitle:@"Two" path:@"Two" modified:NO];
        XCTAssertEqual (_written.count, 0);
    }
    deadbeef->plt_unref (plt);
}

- (void)test_showOtherTracks_save_writesAndThenShowsThem {
    ddb_playlist_t *plt = [self showSecondTrackWithUnsavedChanges];
    if ([self answerQuestion:NSAlertFirstButtonReturn]) {
        [self waitUntilWritten];
        XCTAssertEqualObjects (_written, @[[self pathForTitle:@"One"]]);
        [self assertShowsTitle:@"Two" path:@"Two" modified:NO];
        XCTAssertFalse (self.closed);
    }
    deadbeef->plt_unref (plt);
}

- (void)test_showOtherTracks_saveFails_keepsTracksAndChanges {
    ddb_playlist_t *plt = [self showSecondTrackWithUnsavedChanges];
    _failing = [NSSet setWithObject:[self pathForTitle:@"One"]];
    if ([self answerQuestion:NSAlertFirstButtonReturn]) {
        [self waitUntilWritten];
        XCTAssertEqualObjects (self.controller.notWritten, @[[self pathForTitle:@"One"]]);
        [self assertShowsTitle:@"Edited" path:@"One" modified:YES];

        // writing them later doesn't switch to the tracks which were asked for then
        _failing = [NSSet new];
        [self.controller applyTrackPropertiesAction:nil];
        [self waitUntilWritten];
        [self assertShowsTitle:@"Edited" path:@"One" modified:NO];
    }
    deadbeef->plt_unref (plt);
}

- (void)test_showOtherTracks_selectionChangesWhileAsked_showsTheRequestedOnes {
    ddb_playlist_t *plt = [self showSecondTrackWithUnsavedChanges];
    [self selectTrack:2 ofPlaylist:plt];
    if ([self answerQuestion:NSAlertSecondButtonReturn]) {
        [self assertShowsTitle:@"Two" path:@"Two" modified:NO];
    }
    deadbeef->plt_unref (plt);
}

- (void)test_showOtherTracks_requestedAgainWhileAsked_oneQuestionAndTheLatestAreShown {
    ddb_playlist_t *plt = [self showSecondTrackWithUnsavedChanges];
    [self showTrack:2 ofPlaylist:plt];
    XCTAssertEqual (self.controller.questionCount, 1);
    if ([self answerQuestion:NSAlertSecondButtonReturn]) {
        [self assertShowsTitle:@"Three" path:@"Three" modified:NO];
    }
    deadbeef->plt_unref (plt);
}

- (void)test_showSameTracks_unsavedChanges_keepsThemWithoutQuestion {
    ddb_playlist_t *plt = [self playlistOfThreeTracks];
    [self showTrack:0 ofPlaylist:plt];
    [self setValue:@"Edited" forKeyInTable:@"title"];
    [self showTrack:0 ofPlaylist:plt];
    XCTAssertEqual (self.controller.questionCount, 0);
    XCTAssertNil (self.controller.window.attachedSheet);
    [self assertShowsTitle:@"Edited" path:@"One" modified:YES];
    deadbeef->plt_unref (plt);
}

- (void)test_showOtherTracks_unsavedChangesAndDialogIsOpen_keepsEverything {
    ddb_playlist_t *plt = [self playlistOfThreeTracks];
    [self showTrack:0 ofPlaylist:plt];
    [self setValue:@"Edited" forKeyInTable:@"title"];
    [self.list addNewField:nil];
    NSWindow *dialog = self.list.addNewFieldWindowController.window;
    [self showTrack:1 ofPlaylist:plt];
    XCTAssertEqual (self.controller.questionCount, 0);
    XCTAssertEqual (self.controller.window.attachedSheet, dialog);
    [self assertShowsTitle:@"Edited" path:@"One" modified:YES];
    deadbeef->plt_unref (plt);
}

- (TestMediaLibraryItem *)libraryItem:(DB_playItem_t *)track {
    TestMediaLibraryItem *item = [[TestMediaLibraryItem alloc] initWithItem:NULL];
    item.testTrack = track;
    return item;
}

- (void)test_showLibraryItems_unsavedChanges_asksOnlyForOtherTracks {
    ddb_playlist_t *plt = [self playlistOfThreeTracks];
    DB_playItem_t *first = deadbeef->plt_get_item_for_idx (plt, 0, PL_MAIN);
    DB_playItem_t *second = deadbeef->plt_get_item_for_idx (plt, 1, PL_MAIN);

    [self.controller setMediaLibraryItems:@[[self libraryItem:first]]];
    [self setValue:@"Edited" forKeyInTable:@"title"];

    [self.controller setMediaLibraryItems:@[[self libraryItem:first]]];
    XCTAssertEqual (self.controller.questionCount, 0);
    [self assertShowsTitle:@"Edited" path:@"One" modified:YES];

    [self.controller setMediaLibraryItems:@[[self libraryItem:second]]];
    XCTAssertEqual (self.controller.questionCount, 1);
    [self assertShowsTitle:@"Edited" path:@"One" modified:YES];
    if ([self answerQuestion:NSAlertSecondButtonReturn]) {
        [self assertShowsTitle:@"Two" path:@"Two" modified:NO];
    }

    deadbeef->pl_item_unref (first);
    deadbeef->pl_item_unref (second);
    deadbeef->plt_unref (plt);
}

#pragma mark - Reload

- (void)test_reload_afterChangeOfSelection_keepsTheTracksOfTheWindow {
    ddb_playlist_t *plt = [self playlistOfThreeTracks];
    [self showTrack:0 ofPlaylist:plt];
    [self setValue:@"Edited" forKeyInTable:@"title"];
    [self selectTrack:1 ofPlaylist:plt];
    _decoder.read_metadata = _read_metadata; // every file has the title "Read"

    [self.controller reloadTrackPropertiesAction:nil];

    XCTAssertEqual (self.controller.questionCount, 0);
    [self assertShowsTitle:@"Read" path:@"One" modified:NO];
    deadbeef->plt_unref (plt);
}

#pragma mark - Values which are shown shortened

- (NSString *)longText {
    return [@"line 1\nline 2 " stringByPaddingToLength:700 withString:@"0123456789" startingAtIndex:0];
}

- (void)test_dialogWithIndividualValues_editWithoutTyping_keepsWholeValue {
    NSString *text = self.longText;
    [self showTracksWithTitles:@[@"One", @"Two"]];
    [self itemForKey:@"title"].values[1] = text;
    EditMultipleValuesWindowController *dialog = [self openDialogForKey:@"title"];
    NSTextField *field = [self editFieldInRow:1 ofDialog:dialog];
    XCTAssertEqualObjects (field.currentEditor.string, text);
    [dialog.window makeFirstResponder:nil];
    [dialog okEditMultipleValuesAction:nil];
    XCTAssertEqualObjects ([self itemForKey:@"title"].values, (@[@"One", text]));
}

- (void)test_table_editWithoutTyping_keepsWholeValue {
    NSString *text = self.longText;
    [self showTracksWithTitles:@[@"One"]];
    [self itemForKey:@"title"].values[0] = text;
    [self.list.tableView reloadData];
    [self selectKey:@"title"];
    [self.list editInPlaceAction:nil];
    XCTAssertEqualObjects (self.list.tableView.currentEditor.string, text);
    [self.controller.window makeFirstResponder:self.list.tableView];
    XCTAssertEqualObjects ([self itemForKey:@"title"].values, @[text]);
    XCTAssertFalse (self.list.isModified);
}

#pragma mark - Names of new fields

/// Adds a field with the dialog, returns NO if the dialog refused the name
- (BOOL)addFieldWithName:(NSString *)name {
    __block BOOL ended = NO;
    id observer = [NSNotificationCenter.defaultCenter addObserverForName:NSWindowDidEndSheetNotification object:self.controller.window queue:nil usingBlock:^(NSNotification *note) {
        ended = YES;
    }];
    [self.list addNewField:nil];
    AddNewFieldWindowController *dialog = self.list.addNewFieldWindowController;
    XCTAssertEqual (self.controller.window.attachedSheet, dialog.window);
    dialog.addFieldName.stringValue = name;
    [dialog okAddFieldPanelAction:nil];

    NSUInteger count = self.list.store.count;
    NSDate *start = [NSDate date];
    [self waitUntil:^{
        return (BOOL)(ended || -start.timeIntervalSinceNow > 0.5);
    }];
    BOOL refused = !ended;
    if (refused) {
        XCTAssertEqual (self.list.store.count, count);
        [self.controller.window endSheet:dialog.window returnCode:NSModalResponseCancel];
        XCTAssertTrue ([self waitUntil:^{
            return ended;
        }]);
    }
    [NSNotificationCenter.defaultCenter removeObserver:observer];
    return !refused;
}

- (void)test_addField_ordinaryName_isAddedWithoutSpacesAroundIt {
    [self showTracksWithTitles:@[@"One"]];
    XCTAssertTrue ([self addFieldWithName:@"  MOOD "]);
    XCTAssertEqualObjects (self.list.store.lastObject.key, @"MOOD");
    XCTAssertTrue (self.list.isModified);
}

- (void)test_addField_existingNameWithSpaces_isRefused {
    [self showTracksWithTitles:@[@"One"]];
    XCTAssertFalse ([self addFieldWithName:@" Title "]);
    XCTAssertFalse (self.list.isModified);
}

- (void)test_addField_nameWhichCannotBeWritten_isRefused {
    [self showTracksWithTitles:@[@"One"]];
    for (NSString *name in @[@"", @"  ", @":URI", @" :URI", @"_x", @"!x", @"a=b", @"a\tb"]) {
        XCTAssertFalse ([self addFieldWithName:name], @"\"%@\"", name);
    }
    XCTAssertFalse (self.list.isModified);
}

- (void)test_apply_internalNameInList_keepsInternalValue {
    [self showTracksWithTitles:@[@"One"]];
    TrackPropertiesListItem *item = [TrackPropertiesListItem new];
    item.key = @":URI";
    item.title = @"<:URI>";
    item.values = [@[@""] mutableCopy];
    [self.list.store addObject:item];
    self.list.isModified = YES;
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:":URI"], @[[self pathForTitle:@"One"]]);
}

- (void)test_apply_oneFieldEdited_otherFieldsStayAsTheyAre {
    [self showTracksWithTitles:@[@"One"]];
    deadbeef->pl_append_meta (self.list.tracks[0], "genre", "Rock; Pop");
    deadbeef->pl_append_meta (self.list.tracks[0], "comment", "First");
    deadbeef->pl_append_meta (self.list.tracks[0], "comment", "Second");
    [self.list reloadData];
    [self setValue:@"New" forKeyInTable:@"artist"];
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"artist"], @[@"New"]);
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"genre"], @[@"Rock; Pop"]);
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"comment"], (@[@"First", @"Second"]));
}

#pragma mark - Files which can't be written

- (void)test_ok_allFilesWritten_reportsNothingAndCloses {
    [self showTracksWithTitles:@[@"One", @"Two"]];
    [self setValue:@"New" forKeyInTable:@"artist"];
    [self.controller okTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects (_written, (@[[self pathForTitle:@"One"], [self pathForTitle:@"Two"]]));
    XCTAssertNil (self.controller.notWritten);
    XCTAssertFalse (self.list.isModified);
    XCTAssertTrue (self.closed);
}

- (void)test_ok_fileNotWritten_isReportedAndWindowKeepsChanges {
    [self showTracksWithTitles:@[@"One", @"Two", @"Three"]];
    _failing = [NSSet setWithObject:[self pathForTitle:@"Two"]];
    [self setValue:@"New" forKeyInTable:@"artist"];
    [self.controller okTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects (self.controller.notWritten, @[[self pathForTitle:@"Two"]]);
    XCTAssertEqual (_written.count, 3);
    XCTAssertTrue (self.list.isModified);
    XCTAssertTrue (self.controller.applyButton.enabled);
    XCTAssertFalse (self.closed);
    XCTAssertEqualObjects ([self itemForKey:@"artist"].values, (@[@"New", @"New", @"New"]));
}

- (void)test_apply_fileNotWritten_trackGetsItsOldValues {
    [self showTracksWithTitles:@[@"One", @"Two"]];
    deadbeef->pl_append_meta (self.list.tracks[1], "artist", "First");
    deadbeef->pl_append_meta (self.list.tracks[1], "artist", "Second");
    deadbeef->pl_append_meta (self.list.tracks[1], "Custom", "Kept");
    [self.list reloadData];
    [self.list.store removeObject:[self itemForKey:@"custom"]];
    [self.list.tableView reloadData];
    _failing = [NSSet setWithObject:[self pathForTitle:@"Two"]];
    [self setValue:@"New" forKeyInTable:@"artist"];
    [self setValue:@"Added" forKeyInTable:@"album"];
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"artist"], @[@"New"]);
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"album"], @[@"Added"]);
    XCTAssertEqualObjects ([self valuesOfTrack:1 key:"artist"], (@[@"First", @"Second"]));
    XCTAssertEqualObjects ([self valuesOfTrack:1 key:"album"], @[]);
    XCTAssertEqualObjects ([self valuesOfTrack:1 key:"custom"], @[@"Kept"]);
    XCTAssertEqualObjects ([self valuesOfTrack:1 key:":URI"], @[[self pathForTitle:@"Two"]]);
}

- (void)test_apply_againAfterFileCouldNotBeWritten_writesIt {
    [self showTracksWithTitles:@[@"One"]];
    _failing = [NSSet setWithObject:[self pathForTitle:@"One"]];
    [self setValue:@"New" forKeyInTable:@"artist"];
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"artist"], @[]);
    _failing = [NSSet new];
    self.controller.notWritten = nil;
    if (!self.list.isModified) {
        XCTFail (@"the changes are gone");
        return;
    }
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertNil (self.controller.notWritten);
    XCTAssertFalse (self.list.isModified);
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"artist"], @[@"New"]);
}

- (void)test_apply_subtracksOfFileNotWritten_reportsFileOnceAndRestoresAll {
    [self showTracksWithTitles:@[@"One", @"Two"]];
    for (int i = 0; i < 2; i++) {
        deadbeef->pl_replace_meta (self.list.tracks[i], ":URI", "/nonexistent/image.fake");
        deadbeef->pl_set_item_flags (self.list.tracks[i], DDB_IS_SUBTRACK);
    }
    _failing = [NSSet setWithObject:@"/nonexistent/image.fake"];
    [self setValue:@"New" forKeyInTable:@"artist"];
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects (self.controller.notWritten, @[@"/nonexistent/image.fake"]);
    XCTAssertEqualObjects (_written, @[@"/nonexistent/image.fake"]);
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"artist"], @[]);
    XCTAssertEqualObjects ([self valuesOfTrack:1 key:"artist"], @[]);
}

#pragma mark - The tracks of the playlist

- (void)test_apply_whileWriting_playlistStillHasOldValues {
    [self showTracksWithTitles:@[@"One"]];
    _watchedTrack = self.list.tracks[0];
    [self setValue:@"New" forKeyInTable:@"title"];
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects (_titleWhileWriting, @"One");
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"title"], @[@"New"]);
}

- (void)test_apply_fileWritten_playlistGetsWhatTheWriterChanged {
    [self showTracksWithTitles:@[@"One"]];
    deadbeef->pl_replace_meta (self.list.tracks[0], ":TESTFIELD", "old");
    [self setValue:@"New" forKeyInTable:@"title"];
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:":TESTFIELD"], @[@"written"]);
    XCTAssertTrue (deadbeef->pl_get_item_flags (self.list.tracks[0]) & DDB_TAG_ID3V24);
}

- (void)test_apply_fileWritten_playlistAndListShowWhatIsInTheFile {
    [self showTracksWithTitles:@[@"One"]];
    _decoder.read_metadata = _read_metadata;
    [self setValue:@"New" forKeyInTable:@"title"];
    [self setValue:@"New" forKeyInTable:@"artist"];
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"title"], @[@"Read"]);
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"artist"], @[]);
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:":URI"], @[[self pathForTitle:@"One"]]);
    XCTAssertEqualObjects ([self itemForKey:@"title"].values, @[@"Read"]);
    XCTAssertEqualObjects ([self itemForKey:@"artist"].values, @[@""]);
    XCTAssertEqualObjects ([self itemForKey:@"mood"].values, @[@"Read"]);
    XCTAssertFalse (self.list.isModified);
}

#pragma mark - The list of properties

/// The values which the list of properties shows for an internal field
- (NSArray<NSString *> *)shownPropertyForKey:(NSString *)key {
    for (TrackPropertiesListItem *item in self.controller.propertiesListViewController.store) {
        if ([item.key isEqualToString:key]) {
            return item.values;
        }
    }
    return nil;
}

/// Shows new tracks whose internal field has an old value, also in the list of properties
- (void)showTracksWithOldPropertyAndTitles:(NSArray<NSString *> *)titles {
    [self showTracksWithTitles:titles];
    for (int i = 0; i < self.list.numtracks; i++) {
        deadbeef->pl_replace_meta (self.list.tracks[i], ":TESTFIELD", "old");
    }
    [self.controller.propertiesListViewController reloadData];
    XCTAssertEqualObjects ([self shownPropertyForKey:@":TESTFIELD"].firstObject, @"old");
}

- (void)test_apply_fileWritten_propertiesShowWhatTheWriterChanged {
    [self showTracksWithOldPropertyAndTitles:@[@"One"]];
    [self setValue:@"New" forKeyInTable:@"title"];
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects ([self shownPropertyForKey:@":TESTFIELD"], @[@"written"]);
}

- (void)test_apply_oneFileNotWritten_propertiesShowTheWrittenOneAndEditsAreKept {
    [self showTracksWithOldPropertyAndTitles:@[@"One", @"Two"]];
    _failing = [NSSet setWithObject:[self pathForTitle:@"Two"]];
    [self setValue:@"New" forKeyInTable:@"artist"];
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects ([self shownPropertyForKey:@":TESTFIELD"], (@[@"written", @"old"]));
    XCTAssertEqualObjects ([self itemForKey:@"artist"].values, (@[@"New", @"New"]));
    XCTAssertTrue (self.list.isModified);
}

#pragma mark - Tracks of a CUE sheet

/// Shows two tracks of a CUE sheet with one file
- (void)showCueTracks {
    [self showTracksWithTitles:@[@"One", @"Two"]];
    [self makeCueTracks];
}

/// Makes the first two tracks those of a CUE sheet with one file
- (void)makeCueTracks {
    for (int i = 0; i < 2; i++) {
        deadbeef->pl_replace_meta (self.list.tracks[i], ":URI", "/nonexistent/image.fake");
        deadbeef->pl_set_item_flags (self.list.tracks[i], DDB_TAG_CUESHEET | (i > 0 ? DDB_IS_SUBTRACK : 0));
    }
}

- (void)test_apply_cueTracks_writesNothingAndPutsOldValuesBack {
    [self showCueTracks];
    [self setValue:@"New" forKeyInTable:@"artist"];
    [self setValue:@"New" forKeyInTable:@"title"];
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqual (_written.count, 0);
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"artist"], @[]);
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"title"], @[@"One"]);
    XCTAssertEqualObjects ([self valuesOfTrack:1 key:"title"], @[@"Two"]);
    // the window shows the old values too
    XCTAssertEqualObjects ([self itemForKey:@"title"].values, (@[@"One", @"Two"]));
    XCTAssertFalse (self.list.isModified);
    XCTAssertFalse (self.controller.applyButton.enabled);
    XCTAssertNil (self.controller.notWritten);
    XCTAssertFalse (self.closed);
}

- (void)test_apply_cueTracks_logsFileOnce {
    [self showCueTracks];
    [self setValue:@"New" forKeyInTable:@"artist"];
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqual (_logged.count, 1);
    XCTAssertTrue ([_logged.firstObject containsString:@"/nonexistent/image.fake"]);
}

- (void)test_ok_cueTracks_closes {
    [self showCueTracks];
    [self setValue:@"New" forKeyInTable:@"artist"];
    [self.controller okTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqual (_written.count, 0);
    XCTAssertTrue (self.closed);
}

- (void)test_apply_cueTracksAndOrdinaryFile_writesOnlyOrdinaryFile {
    [self showTracksWithTitles:@[@"One", @"Two", @"Three"]];
    [self makeCueTracks];
    [self setValue:@"New" forKeyInTable:@"artist"];
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects (_written, @[[self pathForTitle:@"Three"]]);
    XCTAssertEqualObjects ([self valuesOfTrack:0 key:"artist"], @[]);
    XCTAssertEqualObjects ([self valuesOfTrack:1 key:"artist"], @[]);
    XCTAssertEqualObjects ([self valuesOfTrack:2 key:"artist"], @[@"New"]);
    XCTAssertEqualObjects ([self itemForKey:@"artist"].values, (@[@"", @"", @"New"]));
    XCTAssertFalse (self.list.isModified);
}

- (void)test_apply_cueTracksAndFailedFile_keepsChangesInWindow {
    [self showTracksWithTitles:@[@"One", @"Two", @"Three"]];
    [self makeCueTracks];
    _failing = [NSSet setWithObject:[self pathForTitle:@"Three"]];
    [self setValue:@"New" forKeyInTable:@"artist"];
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqualObjects (self.controller.notWritten, @[[self pathForTitle:@"Three"]]);
    XCTAssertTrue (self.list.isModified);
    XCTAssertEqualObjects ([self itemForKey:@"artist"].values, (@[@"New", @"New", @"New"]));
    for (int i = 0; i < 3; i++) {
        XCTAssertEqualObjects ([self valuesOfTrack:i key:"artist"], @[]);
    }
}

- (void)test_apply_cueSheetWithOneFilePerTrack_writesAllFiles {
    [self showTracksWithTitles:@[@"One", @"Two"]];
    for (int i = 0; i < 2; i++) {
        deadbeef->pl_set_item_flags (self.list.tracks[i], DDB_TAG_CUESHEET);
    }
    [self setValue:@"New" forKeyInTable:@"artist"];
    [self.controller applyTrackPropertiesAction:nil];
    [self waitUntilWritten];
    XCTAssertEqual (_written.count, 2);
    XCTAssertEqual (_logged.count, 0);
    XCTAssertEqualObjects ([self valuesOfTrack:1 key:"artist"], @[@"New"]);
}

@end
