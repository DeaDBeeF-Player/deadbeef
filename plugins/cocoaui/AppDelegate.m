/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2014 Oleksiy Yakovenko and other contributors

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

#include <sys/time.h>
#include <deadbeef/common.h>
#include <deadbeef/deadbeef.h>
#include "../../plugins/artwork/artwork.h"
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import "AppDelegate.h"
#import "conf.h"
#import "CoverManager.h"
#import "DdbShared.h"
#import "DdbUndoBufferRetainer.h"
#import "DesignModeDefs.h"
#import "DesignModeState.h"
#import "EqualizerWindowController.h"
#import "HelpWindowController.h"
#import "junklib.h"
#import "KeyboardShortcuts/KeyboardShortcutManager.h"
#import "KeyboardShortcuts/KeyboardShortcutManager+ViewController.h"
#import "KeyboardShortcuts/KeyboardShortcutEditorViewController.h"
#import "KeyboardShortcuts/KeyboardShortcutEditorWindowController.h"
#import "LayoutManager.h"
#import "LogWindowController.h"
#import "NowPlayable.h"
#import "NSMenu+ActionItems.h"
#import "RelocateWindowController.h"
#import "ReplayGainScannerController.h"
#include "relocate.h"
#import "TrackPropertiesManager.h"
#import "streamer.h"
#import "UndoIntegration.h"

extern DB_functions_t *deadbeef;

@interface AppDelegate () <NSMenuDelegate> {
    char *_titleScript;
    char *_artistAlbumScript;
    int _listenerFileAddBeginAddIdentifier;
    int _listenerFileAddedIdentifier;
}

@property (unsafe_unretained) IBOutlet NSMenuItem *mainWindowToggleMenuItem;
@property (unsafe_unretained) IBOutlet NSMenuItem *logWindowToggleMenuItem;
@property (weak) IBOutlet NSMenuItem *equalizerWindowToggleMenuItem;


@property (unsafe_unretained) IBOutlet NSMenu *mainMenu;
@property (unsafe_unretained) IBOutlet NSMenu *dockMenu;


@property (unsafe_unretained) IBOutlet NSWindow *addFilesWindow;
@property (unsafe_unretained) IBOutlet NSTextField *addFilesLabel;
- (IBAction)addFilesCancel:(id)sender;

@property (unsafe_unretained) IBOutlet NSPanel *customSortPanel;
@property (unsafe_unretained) IBOutlet NSTextField *customSortEntry;
@property (unsafe_unretained) IBOutlet NSButton *customSortDescending;


- (IBAction)customSortCancelAction:(id)sender;
- (IBAction)customSortOKAction:(id)sender;

- (IBAction)toggleDescendingSortOrderAction:(id)sender;
@property (unsafe_unretained) IBOutlet NSMenuItem *descendingSortMode;

- (IBAction)openPrefWindow:(id)sender;
- (IBAction)showAboutPanel:(id)sender;

// file menu
- (IBAction)openFilesAction:(id)sender;
- (IBAction)addFilesAction:(id)sender;
- (IBAction)addFoldersAction:(id)sender;
- (IBAction)addLocationAction:(id)sender;
- (IBAction)addAppleMusicTapAction:(id)sender;
@property (unsafe_unretained) IBOutlet NSMenuItem *appleMusicTapMenuItem;
@property (unsafe_unretained) IBOutlet NSPanel *addLocationPanel;
- (IBAction)addLocationOKAction:(id)sender;
- (IBAction)addLocationCancelAction:(id)sender;
@property (unsafe_unretained) IBOutlet NSTextField *addLocationTextField;

- (IBAction)newPlaylistAction:(id)sender;
- (IBAction)loadPlaylistAction:(id)sender;
- (IBAction)savePlaylistAction:(id)sender;
- (IBAction)relocateAction:(id)sender;


// edit menu
- (IBAction)clearAction:(id)sender;

- (IBAction)sortPlaylistByTitle:(id)sender;
- (IBAction)sortPlaylistByTrackNumber:(id)sender;
- (IBAction)sortPlaylistByAlbum:(id)sender;
- (IBAction)sortPlaylistByArtist:(id)sender;
- (IBAction)sortPlaylistByDate:(id)sender;
- (IBAction)sortPlaylistRandom:(id)sender;
- (IBAction)sortPlaylistCustom:(id)sender;

// playback menu
- (IBAction)previousAction:(id)sender;
- (IBAction)playAction:(id)sender;
- (IBAction)pauseAction:(id)sender;
- (IBAction)stopAction:(id)sender;
- (IBAction)nextAction:(id)sender;

@property (unsafe_unretained) IBOutlet NSMenuItem *orderLinear;
@property (unsafe_unretained) IBOutlet NSMenuItem *orderRandom;
@property (unsafe_unretained) IBOutlet NSMenuItem *orderShuffle;
@property (unsafe_unretained) IBOutlet NSMenuItem *orderShuffleAlbums;
- (IBAction)orderLinearAction:(id)sender;
- (IBAction)orderRandomAction:(id)sender;
- (IBAction)orderShuffleAction:(id)sender;
- (IBAction)orderShuffleAlbumsAction:(id)sender;

@property (unsafe_unretained) IBOutlet NSMenuItem *loopNone;
@property (unsafe_unretained) IBOutlet NSMenuItem *loopAll;
@property (unsafe_unretained) IBOutlet NSMenuItem *loopSingle;
- (IBAction)loopNoneAction:(id)sender;
- (IBAction)loopAllAction:(id)sender;
- (IBAction)loopSingleAction:(id)sender;

// window menu
- (IBAction)showMainWinAction:(id)sender;
- (IBAction)showLogWindowAction:(id)sender;

@property (unsafe_unretained) IBOutlet NSMenuItem *cursorFollowsPlayback;
@property (unsafe_unretained) IBOutlet NSMenuItem *scrollFollowsPlayback;
@property (unsafe_unretained) IBOutlet NSMenuItem *stopAfterCurrentTrack;
@property (unsafe_unretained) IBOutlet NSMenuItem *stopAfterCurrentAlbum;
@property (unsafe_unretained) IBOutlet NSMenuItem *stopAfterPlaybackQueue;

@property (nonatomic) NowPlayable *nowPlayable;
@property (nonatomic) BOOL equalizerAvailable;

@property (nonatomic) PreferencesWindowController *prefWindow;
@property (nonatomic) SearchWindowController *searchWindow;
@property (nonatomic) LogWindowController *logWindow;
@property (nonatomic) HelpWindowController *helpWindow;
@property (nonatomic) EqualizerWindowController *equalizerWindow;
@property (weak) IBOutlet NSMenuItem *equalizerMenuItem;

@property (nonatomic) NSMenuItem *dockMenuNPHeading;
@property (nonatomic) NSMenuItem *dockMenuNPTitle;
@property (nonatomic) NSMenuItem *dockMenuNPArtistAlbum;
@property (nonatomic) NSMenuItem *dockMenuNPSeparator;

@property (nonatomic) NSInteger firstSelected;

@property (nonatomic,readwrite) MediaLibraryManager *mediaLibraryManager;

@property (weak) IBOutlet NSMenuItem *designModeMenuItem;
@property DesignModeState *designModeState;
@property (nonatomic) NSMenu *uiLayoutsMenu;

@property (nonatomic) KeyboardShortcutEditorWindowController *keyboardShortcutEditorWindowController;
@property (nonatomic) KeyboardShortcutEditorViewController *keyboardShortcutEditorViewController;
@property (nonatomic) RelocateWindowController *relocateWindowController;

@end

@implementation AppDelegate
- (instancetype)init {
    self = [super init];
    if (self == nil) {
        return nil;
    }

    // initialize design mode, to avoid random background thread calls
    id<DesignModeStateProtocol> state = DesignModeState.sharedInstance;
    [state load];

    NSString *configDir = @(deadbeef->get_system_dir (DDB_SYS_DIR_CONFIG));
    LayoutManager.sharedInstance.userLayoutsDirectoryURL = [NSURL fileURLWithPath:[configDir stringByAppendingPathComponent:@"cocoaui_layouts"] isDirectory:YES];
    [LayoutManager.sharedInstance reloadBuiltInLayouts];

    return self;
}

- (void)volumeChanged {
    [_mainWindow updateVolumeBar];
}

- (void)outputDeviceChanged {
    if (_prefWindow && _prefWindow.window.visible) {
        [_prefWindow outputDeviceChanged];
    }
}

- (void)configChanged {
    [self volumeChanged];

    [_mainWindow updateTitleBarConfig];
    [_mainWindow updateTitleBar];
    [_mainWindow updateSonginfo];
}

static int fileadd_cancelled = 0;

static void fileadd_begin (ddb_fileadd_data_t *data, void *user_data) {
    if (data->visibility != 0) {
        return;
    }
    AppDelegate *appDelegate = (__bridge AppDelegate *)user_data;
    fileadd_cancelled = 0;
    dispatch_async(dispatch_get_main_queue(), ^{
        [appDelegate.mainWindow.window beginSheet:appDelegate.addFilesWindow completionHandler:^(NSModalResponse returnCode) {
        }];
    });
}

static void fileadd_end (ddb_fileadd_data_t *data, void *user_data) {
    if (data->visibility != 0) {
        return;
    }
    AppDelegate *appDelegate = (__bridge AppDelegate *)user_data;
    dispatch_async(dispatch_get_main_queue(), ^{
        [appDelegate.mainWindow.window endSheet:appDelegate.addFilesWindow returnCode:NSModalResponseOK];
        [appDelegate.mainWindow.window makeKeyAndOrderFront:appDelegate];
    });
}

static BOOL _settingLabel = NO;

static int file_added (ddb_fileadd_data_t *data, void *user_data) {
    AppDelegate *appDelegate = (__bridge AppDelegate *)user_data;
    const char *uri = deadbeef->pl_find_meta (data->track, ":URI");
    if (!_settingLabel) {
        // HACK: we want to set the label asynchronously, to minimize delays,
        // but we also want to avoid sending multiple labels, because that's meaningless.
        // So we use a basic flag, to see if the label is being set already.
        NSString *s = @(uri);
        _settingLabel = YES;
        dispatch_async(dispatch_get_main_queue(), ^{
            appDelegate.addFilesLabel.stringValue = s;
            _settingLabel = NO;
        });
    }
    return fileadd_cancelled ? -1 : 0;
}

- (IBAction)addFilesCancel:(id)sender {
    fileadd_cancelled = 1;
}

- (void)awakeFromNib {
    self.designModeState = DesignModeState.sharedInstance;
    self.mediaLibraryManager = [MediaLibraryManager new];
    [self initMainMenu];
    [KeyboardShortcutManager.shared updateWithMenu:self.mainMenu];
    [self initMainWindow];
    [self initSearchWindow];
    [self initLogWindow];
    [self initEqualizerWindow];

    [self bind];

}

- (void)initMainWindow {
    _mainWindow = [[MainWindowController alloc] initWithWindowNibName:@"SplitViewMainWindow"];
    _mainWindow.mediaLibraryManager = self.mediaLibraryManager;
    _mainWindow.shouldCascadeWindows = NO;
    _mainWindow.window.releasedWhenClosed = NO;
    _mainWindow.window.excludedFromWindowsMenu = YES;
    _mainWindow.window.isVisible = YES;
}

- (void)initSearchWindow {
    _searchWindow = [[SearchWindowController alloc] initWithWindowNibName:@"Search"];
    _searchWindow.shouldCascadeWindows = NO;
}

- (void)initLogWindow {
    _logWindow = [[LogWindowController alloc] initWithWindowNibName:@"Log"];
    _logWindow.window.excludedFromWindowsMenu = YES;
}

- (void)initMainMenu {
    [self.mainMenu addPluginActionItemsForSelectedTrack:NULL selectedCount:0 actionContext:DDB_ACTION_CTX_MAIN];

    self.designModeMenuItem.state = self.designModeState.enabled ? NSControlStateValueOn : NSControlStateValueOff;

    [self initUILayoutsMenu];
}

// Adds "UI Layouts" submenu right below "Design Mode" in the View menu.
- (void)initUILayoutsMenu {
    NSMenu *viewMenu = self.designModeMenuItem.menu;
    if (viewMenu == nil) {
        return;
    }

    self.uiLayoutsMenu = [[NSMenu alloc] initWithTitle:@"UI Layouts"];
    self.uiLayoutsMenu.delegate = self;
    self.uiLayoutsMenu.autoenablesItems = NO;

    NSMenuItem *item = [[NSMenuItem alloc] initWithTitle:@"UI Layouts" action:nil keyEquivalent:@""];
    item.submenu = self.uiLayoutsMenu;
    [viewMenu insertItem:item atIndex:[viewMenu indexOfItem:self.designModeMenuItem] + 1];
}

- (NSMenuItem *)disabledMenuItemWithTitle:(NSString *)title {
    NSMenuItem *item = [[NSMenuItem alloc] initWithTitle:title action:nil keyEquivalent:@""];
    item.enabled = NO;
    return item;
}

- (void)addLayoutEntries:(NSArray<LayoutManagerEntry *> *)entries toMenu:(NSMenu *)menu {
    for (LayoutManagerEntry *entry in entries) {
        NSMenuItem *item = [[NSMenuItem alloc] initWithTitle:[@"  " stringByAppendingString:entry.name]
                                                      action:@selector(applyLayoutPresetAction:)
                                               keyEquivalent:@""];
        item.target = self;
        item.representedObject = entry.url;
        [menu addItem:item];
    }
}

- (void)updateUILayoutsMenu {
    NSMenu *menu = self.uiLayoutsMenu;
    [menu removeAllItems];

    NSArray<LayoutManagerEntry *> *builtIn = LayoutManager.sharedInstance.builtInLayouts;
    NSArray<LayoutManagerEntry *> *user = LayoutManager.sharedInstance.userLayouts;

    if (builtIn.count == 0 && user.count == 0) {
        [menu addItem:[self disabledMenuItemWithTitle:@"No layouts found"]];
    }
    if (builtIn.count != 0) {
        [menu addItem:[self disabledMenuItemWithTitle:@"Built-in layouts:"]];
        [self addLayoutEntries:builtIn toMenu:menu];
    }
    if (builtIn.count != 0 && user.count != 0) {
        [menu addItem:NSMenuItem.separatorItem];
    }
    if (user.count != 0) {
        [menu addItem:[self disabledMenuItemWithTitle:@"User layouts:"]];
        [self addLayoutEntries:user toMenu:menu];
    }

    [menu addItem:NSMenuItem.separatorItem];

    NSMenuItem *loadItem = [[NSMenuItem alloc] initWithTitle:@"Load from File…" action:@selector(loadLayoutFromFileAction:) keyEquivalent:@""];
    loadItem.target = self;
    [menu addItem:loadItem];

    NSMenuItem *saveItem = [[NSMenuItem alloc] initWithTitle:@"Save to File…" action:@selector(saveLayoutToFileAction:) keyEquivalent:@""];
    saveItem.target = self;
    [menu addItem:saveItem];

    NSMenuItem *browseItem = [[NSMenuItem alloc] initWithTitle:@"Browse User Layouts in Finder" action:@selector(browseUserLayoutsAction:) keyEquivalent:@""];
    browseItem.target = self;
    [menu addItem:browseItem];
}

- (BOOL)equalizerAvailable {
    ddb_dsp_context_t *dsp = deadbeef->streamer_get_dsp_chain ();
    while (dsp) {
        if (!strcmp (dsp->plugin->plugin.id, "supereq")) {
            return YES;
        }
        dsp = dsp->next;
    }
    return NO;
}

- (void)initEqualizerWindow {
    if (!_equalizerWindow) {
        _equalizerWindow = [[EqualizerWindowController alloc] initWithWindowNibName:@"EqualizerWindowController"];
        _equalizerWindow.window.excludedFromWindowsMenu = YES;
    }
}

- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)sender {
    if (deadbeef->have_background_jobs ()) {
        NSAlert *alert = [NSAlert new];
        alert.messageText = @"Do you really want to quit now?";
        alert.informativeText = @"DeaDBeeF is currently running background tasks. If you quit now, the tasks will be cancelled or interrupted. This may result in data loss.";
        [alert addButtonWithTitle:@"No"];
        [alert addButtonWithTitle:@"Yes"];
        NSModalResponse res = [alert runModal];
        if (res == NSAlertFirstButtonReturn) {
            return NSTerminateCancel;
        }
    }

    CoverManager.shared.isTerminating = YES;
    deadbeef->sendmessage(DB_EV_TERMINATE, 0, 0, 0);
    return NSTerminateLater;
}

extern void
main_cleanup_and_quit (void);

- (void)applicationWillTerminate:(NSNotification *)notification {
    @autoreleasepool {
        [DdbUndoBufferRetainer cleanupShared];
        [ConverterWindowController cleanup];
        [ReplayGainScannerController cleanup];
        [_searchWindow close];
        _searchWindow = nil;
        self.nowPlayable = nil;
        [self.logWindow close];
        self.logWindow = nil;

        [self unbind];
        [_mainWindow cleanup];
        [self.mainWindow.window close];
        self.mainWindow = nil;
        [TrackPropertiesManager deinitializeSharedInstance];
        [self.mediaLibraryManager cleanup];
        self.mediaLibraryManager = nil;

        self.designModeState = nil;
        [DesignModeState freeSharedInstance];
        [LayoutManager freeSharedInstance];

        deadbeef->unlisten_file_add_beginend(_listenerFileAddBeginAddIdentifier);
        deadbeef->unlisten_file_added(_listenerFileAddedIdentifier);
    }
    main_cleanup_and_quit();
    // main_cleanup_and_quit will call "exit" after async jobs finish, which may occur on another thread.
    // Therefore inifinite wait here.
    for (;;) {
        usleep(10000000);
    }
}

- (void)bind {
    [_mainWindowToggleMenuItem bind:@"state" toObject:_mainWindow.window withKeyPath:@"visible" options:nil];
    [_logWindowToggleMenuItem bind:@"state" toObject:_logWindow.window withKeyPath:@"visible" options:nil];
    [_equalizerWindowToggleMenuItem bind:@"state" toObject:_equalizerWindow.window withKeyPath:@"visible" options:nil];
    [_equalizerMenuItem bind:@"hidden" toObject:self withKeyPath:@"equalizerAvailable" options:@{
        NSValueTransformerNameBindingOption:NSNegateBooleanTransformerName
    }];
}

- (void)unbind {
    [_mainWindowToggleMenuItem unbind:@"state"];
    [_logWindowToggleMenuItem unbind:@"state"];
    [_equalizerWindowToggleMenuItem unbind:@"state"];
    [_equalizerMenuItem unbind:@"hidden"];
}

- (void)applicationDidFinishLaunching:(NSNotification *)aNotification {
    // high sierra would terminate the app on SIGPIPE by default, which breaks converter error handling
    signal(SIGPIPE, SIG_IGN);

    _firstSelected = -1;

    if (@available(macOS 14.2, *)) {
    }
    else {
        _appleMusicTapMenuItem.hidden = YES;
    }

    // initialize gui from settings
    [self configChanged];

    _listenerFileAddBeginAddIdentifier = deadbeef->listen_file_add_beginend (fileadd_begin, fileadd_end, (__bridge void *)(self));
    _listenerFileAddedIdentifier = deadbeef->listen_file_added (file_added, (__bridge void *)(self));

#if !DISABLE_MM_KEY_GRABBER
    self.nowPlayable = [NowPlayable new];
#endif

    [self updateDockNowPlaying];

    id<DesignModeStateProtocol> state = DesignModeState.sharedInstance;
    // Make sure all nested splitters have their final sizes before applying the persisted divider positions
    [self.mainWindow.window.contentView layoutSubtreeIfNeeded];
    [state.rootWidget configure];

    [self.mainWindow.window recalculateKeyViewLoop];
    [self.mainWindow setupInitialFirstResponder:state.rootWidget];
}



- (BOOL)applicationShouldHandleReopen:(NSApplication *)sender hasVisibleWindows:(BOOL)flag{
    _mainWindow.window.isVisible = YES;
    return YES;
}

- (void)addIncomingFiles:(NSArray<NSString *> *)filenames {
    // either replace the current playlist contents and start playback, or append to it
    int queue = deadbeef->conf_get_int ("cli_enqueue_incoming_files", 0);
    dispatch_queue_t aQueue = dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0);
    dispatch_async(aQueue, ^{
        char str[100];
        NSArray *sortedFilenames = [filenames sortedArrayUsingSelector:@selector(localizedCaseInsensitiveCompare:)];
        // building single paths string for the deadbeef function, paths must be separated by '\0'
        NSString *paths =[sortedFilenames componentsJoinedByString:@"\0"];
        add_paths(paths.UTF8String, (int)[paths lengthOfBytesUsingEncoding:NSUTF8StringEncoding], queue, str, 100);
    });
}

- (BOOL)application:(NSApplication *)theApplication openFile:(NSString *)filename {
    [self addIncomingFiles:@[filename]];
    return YES; // assume that everything went ok
}


- (void)application:(NSApplication *)sender openFiles:(NSArray *)filenames {
    [self addIncomingFiles:filenames];
}


- (IBAction)showMainWinAction:(id)sender {
    BOOL vis = !(_mainWindow.window).visible;
    _mainWindow.window.isVisible = vis;
    if (vis) {
        [_mainWindow.window makeKeyWindow];
    }
}

- (IBAction)showLogWindowAction:(id)sender {
    BOOL vis = !(_logWindow.window).visible;
    _logWindow.window.isVisible = vis;
    if (vis) {
        [_logWindow.window makeKeyWindow];
    }
}

- (IBAction)showEqualizerWindowAction:(id)sender {
    BOOL vis = !(_equalizerWindow.window).visible;
    _equalizerWindow.window.isVisible = vis;
    if (vis) {
        [_equalizerWindow.window makeKeyWindow];
    }
}

// playlist delegate
- (NSIndexSet *)tableView:(NSTableView *)tableView selectionIndexesForProposedSelection:(NSIndexSet *)proposedSelectionIndexes
{
    self.firstSelected = -1;
    ddb_playlist_t *plt = deadbeef->plt_get_curr ();
    if (plt) {
        //deadbeef->plt_deselect_all (plt);
        NSUInteger __block i = 0;
        DB_playItem_t __block *it = deadbeef->plt_get_first(plt, PL_MAIN);
        [proposedSelectionIndexes enumerateIndexesUsingBlock:^(NSUInteger idx, BOOL *stop) {
            if (self.firstSelected == -1) {
                self.firstSelected = idx;
            }
            while (i < idx && it) {
                deadbeef->pl_set_selected (it, 0);
                DB_playItem_t *prev = it;
                it = deadbeef->pl_get_next(prev, PL_MAIN);
                deadbeef->pl_item_unref(prev);
                i++;
            }
            if (!it) {
                return;
            }
            deadbeef->pl_set_selected (it, 1);
            DB_playItem_t *prev = it;
            it = deadbeef->pl_get_next(prev, PL_MAIN);
            deadbeef->pl_item_unref(prev);
            i++;
        }];
        while (it) {
            deadbeef->pl_set_selected (it, 0);
            DB_playItem_t *prev = it;
            it = deadbeef->pl_get_next(prev, PL_MAIN);
            deadbeef->pl_item_unref(prev);
            i++;
        }
        deadbeef->plt_unref (plt);
    }
    return proposedSelectionIndexes;
}

- (void)openFiles:(BOOL)clear play:(BOOL)play {
    NSOpenPanel* openDlg = [NSOpenPanel openPanel];
    openDlg.canChooseFiles = YES;
    openDlg.allowsMultipleSelection = YES;
    openDlg.canChooseDirectories = NO;
    if ( [openDlg runModal] == NSModalResponseOK )
    {
        NSArray* files = openDlg.URLs;
        ddb_playlist_t *plt = deadbeef->plt_alloc("open-files");
        ddb_playlist_t *plt_curr = deadbeef->plt_get_curr ();
        if (clear) {
            deadbeef->plt_clear(plt_curr);
            deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
        }
        if (!deadbeef->plt_add_files_begin (plt_curr, 0)) {
            dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0), ^{
                for (NSUInteger i = 0; i < files.count; i++) {
                    NSString* fileName = [files[i] path];
                    if (fileName) {
                        deadbeef->plt_add_file2 (0, plt, fileName.UTF8String, NULL, NULL);
                        if (fileadd_cancelled) {
                            break;
                        }
                    }
                }
                if (!fileadd_cancelled) {
                    dispatch_async(dispatch_get_main_queue(), ^{
                        ddb_playItem_t *tail = deadbeef->plt_get_tail_item(plt_curr, PL_MAIN);
                        ddb_undo->set_action_name ("Add Files");
                        deadbeef->plt_move_all_items(plt_curr, plt, tail);
                        if (tail != NULL) {
                            deadbeef->pl_item_unref (tail);
                        }
                        deadbeef->pl_save_current();
                        deadbeef->plt_add_files_end (plt_curr, 0);
                        deadbeef->plt_unref (plt);
                        deadbeef->plt_unref (plt_curr);

                        if (play) {
                            deadbeef->sendmessage (DB_EV_PLAY_NUM, 0, 0, 0);
                        }
                    });
                }
                else {
                    deadbeef->plt_add_files_end (plt_curr, 0);
                    deadbeef->plt_unref (plt);
                    deadbeef->plt_unref (plt_curr);
                }
            });
        }
        else {
            deadbeef->plt_unref (plt);
            deadbeef->plt_unref (plt_curr);
        }
    }
}

- (IBAction)openFilesAction:(id)sender {
    [self openFiles:YES play:YES];
}

- (IBAction)addFilesAction:(id)sender {
    [self openFiles:NO play:NO];
}

- (IBAction)addFoldersAction:(id)sender {
    NSOpenPanel* openDlg = [NSOpenPanel openPanel];
    openDlg.canChooseFiles = NO;
    openDlg.allowsMultipleSelection = YES;
    openDlg.canChooseDirectories = YES;
    if ( [openDlg runModal] == NSModalResponseOK )
    {
        NSArray<NSURL *> *files = openDlg.URLs;

        ddb_playlist_t *plt_curr = deadbeef->plt_get_curr ();

        ddb_playlist_t *plt = deadbeef->plt_alloc ("add-folders");

        BOOL isEmpty = 0 == deadbeef->plt_get_item_count (plt_curr, PL_MAIN);

        if (!deadbeef->plt_add_files_begin (plt_curr, 0)) {
            dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0), ^{
                if (files.count == 1 && deadbeef->conf_get_int("cocoaui.name_playlist_from_folder", 1)) {
                    char *title = calloc(1, 1000);
                    BOOL isDefault = NO;
                    if (!deadbeef->plt_get_title (plt_curr, title, 1000)) {
                        const char *def = "New Playlist";
                        isDefault = !strncmp (title, def, strlen (def));
                    }
                    free (title);
                    title = NULL;

                    if (isEmpty || isDefault) {
                        NSString *folder_name = files.firstObject.lastPathComponent;
                        if (folder_name != nil) {
                            deadbeef->plt_set_title(plt_curr, folder_name.UTF8String);
                        }
                    }
                }

                for (NSUInteger i = 0; i < files.count; i++) {
                    NSString *fileName = [files[i] path];
                    if (fileName) {
                        deadbeef->plt_add_dir2 (0, plt, fileName.UTF8String, NULL, NULL);
                    }
                }
                if (!fileadd_cancelled) {
                    dispatch_async(dispatch_get_main_queue(), ^{
                        ddb_playItem_t *tail = deadbeef->plt_get_tail_item(plt_curr, PL_MAIN);
                        deadbeef->plt_move_all_items(plt_curr, plt, tail);
                        if (tail != NULL) {
                            deadbeef->pl_item_unref (tail);
                        }
                        deadbeef->pl_save_current();
                        ddb_undo->set_action_name ("Add Folders");
                        deadbeef->plt_add_files_end (plt_curr, 0);
                        deadbeef->plt_unref (plt);
                        deadbeef->plt_unref (plt_curr);
                    });
                }
                else {
                    deadbeef->plt_add_files_end (plt_curr, 0);
                    deadbeef->plt_unref (plt);
                    deadbeef->plt_unref (plt_curr);
                }
            });
        }
        else {
            deadbeef->plt_unref (plt);
            deadbeef->plt_unref (plt_curr);
        }
    }
}

- (IBAction)addLocationAction:(id)sender {
    _addLocationTextField.stringValue = @"";
    [_mainWindow.window beginSheet:_addLocationPanel completionHandler:^(NSModalResponse returnCode) {
        if (returnCode == NSModalResponseOK) {
            NSString *text = [self.addLocationTextField.stringValue stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];

            ddb_playlist_t *plt = deadbeef->plt_alloc ("add-location");
            ddb_playlist_t *plt_curr = deadbeef->plt_get_curr ();
            if (deadbeef->plt_add_files_begin (plt_curr, 0) < 0) {
                deadbeef->plt_unref (plt_curr);
                deadbeef->plt_unref (plt);
                return;
            }

            dispatch_queue_t aQueue = dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0);
            dispatch_async(aQueue, ^{
                deadbeef->plt_insert_file2 (0, plt, NULL, text.UTF8String, NULL, NULL, NULL);
                ddb_undo->set_action_name ("Add Location");
                DB_playItem_t *tail = deadbeef->plt_get_tail_item (plt_curr, PL_MAIN);
                deadbeef->plt_move_all_items(plt_curr, plt, tail);
                deadbeef->plt_add_files_end (plt_curr, 0);
                if (tail != NULL) {
                    deadbeef->pl_item_unref (tail);
                }
                deadbeef->pl_save_current ();

                dispatch_async(dispatch_get_main_queue(), ^{
                    deadbeef->plt_unref (plt);
                    deadbeef->plt_unref (plt_curr);
                });
            });
        }
    }];
}

- (IBAction)addAppleMusicTapAction:(id)sender {
    ddb_playlist_t *plt = deadbeef->plt_get_curr ();
    if (!plt) {
        return;
    }
    DB_playItem_t *it = deadbeef->pl_item_alloc_init ("applemusic://tap", "applemusictap");
    deadbeef->pl_add_meta (it, "title", "Apple Music (live)");
    deadbeef->plt_set_item_duration (plt, it, -1);
    DB_playItem_t *tail = deadbeef->plt_get_tail_item (plt, PL_MAIN);
    deadbeef->plt_insert_item (plt, tail, it);
    if (tail != NULL) {
        deadbeef->pl_item_unref (tail);
    }
    deadbeef->pl_item_unref (it);
    ddb_undo->set_action_name ("Add Apple Music Visualization Tap");
    deadbeef->plt_unref (plt);
    deadbeef->pl_save_current ();
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
}

- (IBAction)addLocationOKAction:(id)sender {
    [_mainWindow.window endSheet:_addLocationPanel returnCode:NSModalResponseOK];
}

- (IBAction)addLocationCancelAction:(id)sender {
    [_mainWindow.window endSheet:_addLocationPanel returnCode:NSModalResponseCancel];
}

- (IBAction)clearAction:(id)sender {
    deadbeef->pl_clear();
    deadbeef->pl_save_current();
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
}

- (void)sortPlaylistByTF:(const char *)tf {
    ddb_playlist_t *plt = deadbeef->plt_get_curr ();
    deadbeef->plt_sort_v2 (plt, PL_MAIN, -1, tf, _descendingSortMode.state == NSControlStateValueOff ? DDB_SORT_ASCENDING : DDB_SORT_DESCENDING);
    deadbeef->plt_save_config (plt);
    deadbeef->plt_unref (plt);
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
}

- (IBAction)sortPlaylistByTitle:(id)sender {
    [self sortPlaylistByTF:"%title%"];
}

- (IBAction)sortPlaylistByTrackNumber:(id)sender {
    [self sortPlaylistByTF:"%tracknumber%"];
}

- (IBAction)sortPlaylistByAlbum:(id)sender {
    [self sortPlaylistByTF:"%album%"];
}

- (IBAction)sortPlaylistByArtist:(id)sender {
    [self sortPlaylistByTF:"%artist%"];
}

- (IBAction)sortPlaylistByDate:(id)sender {
    [self sortPlaylistByTF:"%year%"];
}

- (IBAction)sortPlaylistRandom:(id)sender {
    ddb_playlist_t *plt = deadbeef->plt_get_curr ();
    deadbeef->plt_sort_v2 (plt, PL_MAIN, -1, NULL, DDB_SORT_RANDOM);
    deadbeef->plt_save_config (plt);
    deadbeef->plt_unref (plt);
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
}

- (IBAction)sortPlaylistCustom:(id)sender {
    deadbeef->pl_lock ();
    _customSortEntry.stringValue = @(deadbeef->conf_get_str_fast ("cocoaui.custom_sort_tf", ""));
    deadbeef->pl_unlock ();
    _customSortDescending.state = deadbeef->conf_get_int ("cocoaui.sort_desc", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    [_mainWindow.window beginSheet:_customSortPanel completionHandler:^(NSModalResponse returnCode) {
        NSInteger state = self.customSortDescending.state;
        self.descendingSortMode.state =  state;
        deadbeef->conf_set_int ("cocoaui.sort_desc", state == NSControlStateValueOn ? 1 : 0);
        deadbeef->conf_set_str ("cocoaui.custom_sort_tf", (self.customSortEntry).stringValue.UTF8String);

        if (returnCode == NSModalResponseOK) {
            [self sortPlaylistByTF:self.customSortEntry.stringValue.UTF8String];
        }
        deadbeef->conf_save ();
    }];

}

- (IBAction)customSortOKAction:(id)sender {
    [_mainWindow.window endSheet:_customSortPanel returnCode:NSModalResponseOK];
}

- (IBAction)customSortCancelAction:(id)sender {
    [_mainWindow.window endSheet:_customSortPanel returnCode:NSModalResponseCancel];
}

- (IBAction)toggleDescendingSortOrderAction:(id)sender {
    int st = !deadbeef->conf_get_int ("cocoaui.sort_desc", 0);
    deadbeef->conf_set_int ("cocoaui.sort_desc", st);
    _descendingSortMode.state = st ? NSControlStateValueOn : NSControlStateValueOff;
    deadbeef->conf_save ();
}

- (IBAction)orderLinearAction:(id)sender {
    deadbeef->streamer_set_shuffle (DDB_SHUFFLE_OFF);
}

- (IBAction)orderRandomAction:(id)sender {
    deadbeef->streamer_set_shuffle (DDB_SHUFFLE_RANDOM);
}

- (IBAction)orderShuffleAction:(id)sender {
    deadbeef->streamer_set_shuffle (DDB_SHUFFLE_TRACKS);
}

- (IBAction)orderShuffleAlbumsAction:(id)sender {
    deadbeef->streamer_set_shuffle (DDB_SHUFFLE_ALBUMS);
}

- (IBAction)loopAllAction:(id)sender {
    deadbeef->streamer_set_repeat (DDB_REPEAT_ALL);
}

- (IBAction)loopNoneAction:(id)sender {
    deadbeef->streamer_set_repeat (DDB_REPEAT_OFF);
}

- (IBAction)loopSingleAction:(id)sender {
    deadbeef->streamer_set_repeat (DDB_REPEAT_SINGLE);
}

- (IBAction)centerSelectionInVisibleArea:(id)sender {
    deadbeef->sendmessage (DB_EV_TRACKFOCUSCURRENT, 0, 0, 0);
}

- (IBAction)previousAction:(id)sender {
    deadbeef->sendmessage(DB_EV_PREV, 0, 0, 0);
}

- (IBAction)playAction:(id)sender {
    deadbeef->sendmessage(DB_EV_PLAY_CURRENT, 0, 0, 0);
}

- (IBAction)pauseAction:(id)sender {
    deadbeef->sendmessage(DB_EV_TOGGLE_PAUSE, 0, 0, 0);
}

- (IBAction)stopAction:(id)sender {
    deadbeef->sendmessage(DB_EV_STOP, 0, 0, 0);
}

- (IBAction)nextAction:(id)sender {
    deadbeef->sendmessage(DB_EV_NEXT, 0, 0, 0);
}

- (IBAction)playRandomAction:(id)sender {
    deadbeef->sendmessage(DB_EV_PLAY_RANDOM, 0, 0, 0);
}

- (IBAction)cursorFollowsPlaybackAction:(id)sender {
    int state = self.cursorFollowsPlayback.state == NSControlStateValueOn;
    deadbeef->conf_set_int ("playlist.scroll.cursorfollowplayback", !state);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)scrollFollowsPlaybackAction:(id)sender {
    int state = self.scrollFollowsPlayback.state == NSControlStateValueOn;
    deadbeef->conf_set_int ("playlist.scroll.followplayback", !state);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)stopAfterCurrentTrackAction:(id)sender {
    int state = deadbeef->conf_get_int ("playlist.stop_after_current", 0);
    deadbeef->conf_set_int ("playlist.stop_after_current", !state);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)stopAfterCurrentAlbumAction:(id)sender {
    int state = deadbeef->conf_get_int ("playlist.stop_after_album", 0);
    deadbeef->conf_set_int ("playlist.stop_after_album", !state);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)stopAfterPlaybackQueueAction:(id)sender {
    int var = deadbeef->conf_get_int ("playlist.stop_after_queue", 0);
    deadbeef->conf_set_int ("playlist.stop_after_queue", !var);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (int)ddb_message:(int)_id ctx:(uint64_t)ctx p1:(uint32_t)p1 p2:(uint32_t)p2 {
    if (_id == DB_EV_PLAYLISTCHANGED) {
        dispatch_async(dispatch_get_main_queue(), ^{
            deadbeef->undo_process();
        });
    }

    [self.mainWindow.sidebarOutlineViewController.mediaLibraryOutlineViewController  widgetMessage:_id ctx:ctx p1:p1 p2:p2];

    [DesignModeState.sharedInstance.rootWidget message:_id ctx:ctx p1:p1 p2:p2];
    [self.searchWindow.viewController sendMessage:_id ctx:ctx p1:p1 p2:p2];

    if (_id == DB_EV_CONFIGCHANGED) {
        [self performSelectorOnMainThread:@selector(configChanged) withObject:nil waitUntilDone:NO];
    }
    else if (_id == DB_EV_SONGSTARTED) {
        [self performSelectorOnMainThread:@selector(updateDockNowPlaying) withObject:nil waitUntilDone:NO];
    }
    else if (_id == DB_EV_SONGFINISHED) {
        [self performSelectorOnMainThread:@selector(clearDockNowPlaying) withObject:nil waitUntilDone:NO];
    }
    else if (_id == DB_EV_SONGCHANGED || _id == DB_EV_TRACKINFOCHANGED || (_id == DB_EV_PLAYLISTCHANGED && p1 == DDB_PLAYLIST_CHANGE_CONTENT)) {
        [self performSelectorOnMainThread:@selector(updateTitleBar) withObject:nil waitUntilDone:NO];
    }
    else if (_id == DB_EV_VOLUMECHANGED) {
        [self performSelectorOnMainThread:@selector(volumeChanged) withObject:nil waitUntilDone:NO];
    }
    else if (_id == DB_EV_OUTPUTCHANGED) {
        [self performSelectorOnMainThread:@selector(outputDeviceChanged) withObject:nil waitUntilDone:NO];
    }
    else if (_id == DB_EV_TERMINATE) {
        [NSNotificationCenter.defaultCenter postNotificationName:@"ApplicationWillQuit" object:nil];
    }

    [self.mainWindow message:_id ctx:ctx p1:p1 p2:p2];

    return 0;
}

- (void)updateTitleBar {
    [_mainWindow updateTitleBar];
}

- (void) clearDockNowPlaying {
    if (_dockMenuNPHeading) {
        [_dockMenu removeItem:_dockMenuNPHeading];
        [_dockMenu removeItem:_dockMenuNPTitle];
        [_dockMenu removeItem:_dockMenuNPArtistAlbum];
        [_dockMenu removeItem:_dockMenuNPSeparator];
        _dockMenuNPHeading = _dockMenuNPTitle = _dockMenuNPArtistAlbum = _dockMenuNPSeparator = nil;
    }
}

- (void) updateDockNowPlaying {
    DB_playItem_t *it = deadbeef->streamer_get_playing_track_safe ();
    if (!it) {
        [self clearDockNowPlaying];
        return;
    }
    if (_dockMenuNPHeading) {
        [_dockMenu removeItem:_dockMenuNPTitle];
        [_dockMenu removeItem:_dockMenuNPArtistAlbum];
    }

    if (!_dockMenuNPHeading) {
        _dockMenuNPHeading = [[NSMenuItem alloc] initWithTitle:@"Now playing:" action:nil keyEquivalent:@""];
        _dockMenuNPHeading.enabled = NO;
        _dockMenuNPSeparator = [NSMenuItem separatorItem];
        [_dockMenu insertItem:_dockMenuNPHeading atIndex:0];
        [_dockMenu insertItem:_dockMenuNPSeparator atIndex:1];
    }

    if (!_titleScript) {
        _titleScript = deadbeef->tf_compile ("   %title%");
    }
    if (!_artistAlbumScript) {
        _artistAlbumScript = deadbeef->tf_compile ("   %artist%[ - %album%]");
    }
    ddb_tf_context_t ctx = {
        ._size = sizeof (ddb_tf_context_t),
        .it = it,
        .plt = deadbeef->plt_get_curr (),
    };

    char title[1024] = "";
    char artistAlbum[1024] = "";
    deadbeef->tf_eval (&ctx, _titleScript, title, sizeof (title));
    deadbeef->tf_eval (&ctx, _artistAlbumScript, artistAlbum, sizeof (artistAlbum));
    if (ctx.plt) {
        deadbeef->plt_unref (ctx.plt);
    }
    if (it) {
        deadbeef->pl_item_unref (it);
    }
    _dockMenuNPTitle = [[NSMenuItem alloc] initWithTitle:@(title) action:nil keyEquivalent:@""];
    _dockMenuNPTitle.enabled = NO;
    _dockMenuNPArtistAlbum = [[NSMenuItem alloc] initWithTitle:@(artistAlbum) action:nil keyEquivalent:@""];
    _dockMenuNPArtistAlbum.enabled = NO;
    [_dockMenu insertItem:_dockMenuNPTitle atIndex:1];
    [_dockMenu insertItem:_dockMenuNPArtistAlbum atIndex:2];
}

- (IBAction)performFindPanelAction:(id)sender {
    _searchWindow.window.isVisible = YES;
    [_searchWindow.window makeKeyWindow];
    [_searchWindow reset];
}

- (IBAction)newPlaylistAction:(id)sender {
    int playlist = cocoaui_add_new_playlist ();
    if (playlist != -1) {
        deadbeef->plt_set_curr_idx (playlist);
    }
}

- (IBAction)loadPlaylistAction:(id)sender {
    NSOpenPanel* openDlg = [NSOpenPanel openPanel];
    openDlg.canChooseFiles = YES;
    openDlg.allowsMultipleSelection = YES;
    openDlg.canChooseDirectories = NO;
    if ([openDlg runModal] == NSModalResponseOK)
    {
        NSArray* files = openDlg.URLs;
        if (files.count < 1) {
            return;
        }
        NSString *fname = [files.firstObject path];
        dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0), ^{
            ddb_playlist_t *plt = deadbeef->plt_alloc ("load-playlist");
            ddb_playlist_t *plt_curr = deadbeef->plt_get_curr ();
            deadbeef->plt_clear (plt_curr);
            deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
            if (!deadbeef->plt_add_files_begin (plt_curr, 0)) {
                int abort = 0;
                ddb_playItem_t *last = deadbeef->plt_load2 (0, plt, NULL, fname.UTF8String, &abort, NULL, NULL);
                if (last != NULL && deadbeef->conf_get_int ("cocoaui.name_playlist_from_folder", 1)) {
                    // Name the playlist after the loaded file, without its extension ("Road Trip.m3u8" -> "Road Trip")
                    NSString *title = fname.lastPathComponent.stringByDeletingPathExtension;
                    if (title.length > 0) {
                        deadbeef->plt_set_title (plt_curr, title.UTF8String);
                    }
                }
                if (!abort) {
                    dispatch_async(dispatch_get_main_queue(), ^{
                        deadbeef->plt_move_all_items(plt_curr, plt, NULL);
                        deadbeef->plt_save_config (plt);
                        deadbeef->plt_add_files_end (plt_curr, 0);
                        deadbeef->plt_unref (plt);
                        deadbeef->plt_unref (plt_curr);
                    });
                }
                else {
                    deadbeef->plt_add_files_end (plt_curr, 0);
                    deadbeef->plt_unref (plt);
                    deadbeef->plt_unref (plt_curr);
                }
            }
            else {
                deadbeef->plt_unref (plt);
                deadbeef->plt_unref (plt_curr);
            }
        });
    }
}

- (IBAction)savePlaylistAction:(id)sender {
    NSSavePanel *panel = [NSSavePanel savePanel];
    panel.title = @"Save Playlist";
    panel.canCreateDirectories = YES;
    panel.extensionHidden = NO;

    NSString *message = @"Supported file types: .dbpl";

    NSMutableArray *types = [NSMutableArray new];
    [types addObject:@"dbpl"];

    DB_playlist_t **plug = deadbeef->plug_get_playlist_list ();
    for (int i = 0; plug[i]; i++) {
        if (plug[i]->extensions && plug[i]->load) {
            const char **exts = plug[i]->extensions;
            if (exts && plug[i]->save) {
                for (int e = 0; exts[e]; e++) {
                    NSString *ext = @(exts[e]);
                    [types addObject:ext];

                    message = [message stringByAppendingString:@", "];
                    message = [message stringByAppendingPathExtension:ext];
                }
            }
        }
    }

    panel.message = message;
    panel.allowedFileTypes = types;
    panel.allowsOtherFileTypes = NO;

    if ([panel runModal] == NSModalResponseOK) {
        NSString *fname = panel.URL.path;
        if (fname) {
            ddb_playlist_t *plt = deadbeef->plt_get_curr ();
            if (plt) {
                deadbeef->plt_save (plt, NULL, NULL, fname.UTF8String, NULL, NULL, NULL);
                deadbeef->plt_unref (plt);
            }
        }
    }
}

- (IBAction)relocateAction:(id)sender {
    if (self.relocateWindowController != nil) {
        return;
    }

    deadbeef->pl_lock ();
    NSString *savedSource = @(deadbeef->conf_get_str_fast ("cocoaui.relocate.source_path", ""));
    NSString *savedDest = @(deadbeef->conf_get_str_fast ("cocoaui.relocate.dest_path", ""));
    deadbeef->pl_unlock ();

    RelocateWindowController *controller = [[RelocateWindowController alloc] initWithSourcePath:savedSource
                                                                                destinationPath:savedDest];
    self.relocateWindowController = controller;

    [_mainWindow.window beginSheet:controller.window completionHandler:^(NSModalResponse returnCode) {
        self.relocateWindowController = nil;
        if (returnCode != NSModalResponseOK) {
            return;
        }

        NSString *sourcePath = controller.sourcePath;
        NSString *destPath = controller.destinationPath;
        deadbeef->conf_set_str ("cocoaui.relocate.source_path", sourcePath.UTF8String);
        deadbeef->conf_set_str ("cocoaui.relocate.dest_path", destPath.UTF8String);
        deadbeef->conf_save ();

        ddb_relocate_result_t result = ddb_relocate_playlists (
            deadbeef,
            ddb_undo,
            sourcePath.UTF8String,
            destPath.UTF8String,
            controller.scope);

        NSAlert *alert = [NSAlert new];
        if (result.modified_tracks == 0) {
            alert.messageText = @"No Matching Tracks Found";
            alert.informativeText = @"No playlist entries matched the specified source path.";
        }
        else {
            alert.messageText = @"Relocation Complete";
            NSString *trackWord = result.modified_tracks == 1 ? @"track" : @"tracks";
            NSString *playlistWord = result.modified_playlists == 1 ? @"playlist" : @"playlists";
            NSString *prep = result.modified_playlists == 1 ? @"in" : @"across";
            alert.informativeText = [NSString stringWithFormat:@"Updated %zu %@ %@ %zu %@.",
                result.modified_tracks, trackWord, prep, result.modified_playlists, playlistWord];
        }
        [alert beginSheetModalForWindow:self.mainWindow.window completionHandler:nil];
    }];
}

- (IBAction)showAboutPanel:(id)sender {
    // build year (__DATE__ is "Mmm dd yyyy")
    NSString *yearString = [NSString stringWithFormat:@"%.4s", &__DATE__[7]];

    NSMutableDictionary *options = [NSMutableDictionary new];

    NSString *copyright = [NSBundle.mainBundle objectForInfoDictionaryKey:@"NSHumanReadableCopyright"];
    if (copyright) {
        // Xcode expands ${...} in Info.plist at build time, so the plist uses a different token
        options[@"Copyright"] = [copyright stringByReplacingOccurrencesOfString:@"@COPYRIGHT_DATE@" withString:yearString];
    }

    [NSApp orderFrontStandardAboutPanelWithOptions:options];
}

- (IBAction)openPrefWindow:(id)sender {
    if (!_prefWindow) {
        _prefWindow = [[PreferencesWindowController alloc] initWithWindowNibName:@"Preferences"];
    }
    [_prefWindow showWindow:self];
}

- (IBAction)openDSPSettings:(id)sender {
    if (!_prefWindow) {
        _prefWindow = [[PreferencesWindowController alloc] initWithWindowNibName:@"Preferences"];
    }
    [_prefWindow switchToTab:@"DSP"];
    [_prefWindow showWindow:self];
}

- (IBAction)openMedialibPrefs:(id)sender {
    if (!_prefWindow) {
        _prefWindow = [[PreferencesWindowController alloc] initWithWindowNibName:@"Preferences"];
    }
    [_prefWindow switchToTab:@"Medialib"];
    [_prefWindow showWindow:self];
}

- (IBAction)openHotkeysPrefs:(id)sender {
    if (!_prefWindow) {
        _prefWindow = [[PreferencesWindowController alloc] initWithWindowNibName:@"Preferences"];
    }
    [_prefWindow switchToTab:@"Hotkeys"];
    [_prefWindow showWindow:self];
}

- (NSMenu *)applicationDockMenu:(NSApplication *)sender {
    return _dockMenu;
}

- (IBAction)showHelp:(id)sender {
    if (!_helpWindow) {
        _helpWindow = [[HelpWindowController alloc] initWithWindowNibName:@"HelpViewer"];
    }
    _helpWindow.contentURL = [NSBundle.mainBundle URLForResource:@"help-cocoa" withExtension:@"txt"];

    if (!(_helpWindow.window).visible) {
        [_helpWindow showWindow:self];
    }
}

- (IBAction)showChangelog:(id)sender {
    if (!_helpWindow) {
        _helpWindow = [[HelpWindowController alloc] initWithWindowNibName:@"HelpViewer"];
    }
    _helpWindow.contentURL = [NSBundle.mainBundle URLForResource:@"ChangeLog" withExtension:@""];

    if (!(_helpWindow.window).visible) {
        [_helpWindow showWindow:self];
    }
}

- (IBAction)showGPL:(id)sender {
    if (!_helpWindow) {
        _helpWindow = [[HelpWindowController alloc] initWithWindowNibName:@"HelpViewer"];
    }
    _helpWindow.contentURL = [NSBundle.mainBundle URLForResource:@"COPYING" withExtension:@"GPLv2"];

    if (!(_helpWindow.window).visible) {
        [_helpWindow showWindow:self];
    }
}

- (IBAction)showLGPL:(id)sender {
    if (!_helpWindow) {
        _helpWindow = [[HelpWindowController alloc] initWithWindowNibName:@"HelpViewer"];
    }
    _helpWindow.contentURL = [NSBundle.mainBundle URLForResource:@"COPYING.LGPLv2" withExtension:@"1"];

    if (!(_helpWindow.window).visible) {
        [_helpWindow showWindow:self];
    }
}


- (IBAction)toggleDesignModeAction:(id)sender {
    if (!self.designModeState.enabled && !deadbeef->conf_get_int("cocoaui.suppress_designmode_help", 0)) {
        NSAlert *alert = [NSAlert new];
        alert.messageText = @"Design Mode";
        alert.informativeText = @"Use the right click menu to customize UI elements. Use Splitter and Tabs elements to place multiple elements.";
        alert.showsSuppressionButton = YES;
        alert.suppressionButton.title = @"Do not show this message again";
        alert.alertStyle = NSAlertStyleInformational;

        [alert beginSheetModalForWindow:self.mainWindow.window completionHandler:^(NSModalResponse returnCode) {
            if (alert.suppressionButton.state == NSControlStateValueOn) {
                deadbeef->conf_set_int ("cocoaui.suppress_designmode_help", 1);
                deadbeef->conf_save ();
            }
        }];
    }

    self.designModeState.enabled = !self.designModeState.enabled;
    self.designModeMenuItem.state = self.designModeState.enabled ? NSControlStateValueOn : NSControlStateValueOff;
}

#pragma mark - UI Layouts

- (void)showLayoutError:(NSError *)error messageText:(NSString *)messageText {
    NSAlert *alert = [NSAlert new];
    alert.messageText = messageText;
    alert.informativeText = error.localizedDescription ?: @"";
    alert.alertStyle = NSAlertStyleWarning;
    [alert beginSheetModalForWindow:self.mainWindow.window completionHandler:nil];
}

- (void)applyLayoutFromURL:(NSURL *)url {
    NSError *error;
    NSDictionary *layout = [LayoutManager.sharedInstance layoutFromURL:url error:&error];
    if (layout == nil) {
        [self showLayoutError:error messageText:@"Failed to load the layout"];
        return;
    }
    if (![self.designModeState applyLayoutDictionary:layout]) {
        NSError *applyError = [NSError errorWithDomain:LayoutManagerErrorDomain code:LayoutManagerErrorInvalidFile userInfo:@{NSLocalizedDescriptionKey: @"The layout contains unknown or invalid widgets."}];
        [self showLayoutError:applyError messageText:@"Failed to apply the layout"];
    }
}

- (IBAction)applyLayoutPresetAction:(NSMenuItem *)sender {
    NSURL *url = sender.representedObject;
    if (url != nil) {
        [self applyLayoutFromURL:url];
    }
}

- (IBAction)loadLayoutFromFileAction:(id)sender {
    NSOpenPanel *panel = [NSOpenPanel openPanel];
    panel.allowedContentTypes = @[[UTType typeWithFilenameExtension:LayoutManager.fileExtension]];
    panel.allowsMultipleSelection = NO;
    panel.canChooseDirectories = NO;

    if ([panel runModal] == NSModalResponseOK && panel.URL != nil) {
        [self applyLayoutFromURL:panel.URL];
    }
}

- (IBAction)saveLayoutToFileAction:(id)sender {
    NSDictionary *layout = [self.designModeState currentLayoutDictionary];
    if (layout == nil) {
        return;
    }

    NSSavePanel *panel = [NSSavePanel savePanel];
    panel.allowedContentTypes = @[[UTType typeWithFilenameExtension:LayoutManager.fileExtension]];
    panel.nameFieldStringValue = [@"Layout" stringByAppendingPathExtension:LayoutManager.fileExtension];

    // New user layouts go to the config folder. The folder the user picks is not remembered.
    NSURL *directoryURL = [LayoutManager.sharedInstance ensureUserLayoutsDirectory];
    if (directoryURL != nil) {
        panel.directoryURL = directoryURL;
    }

    if ([panel runModal] != NSModalResponseOK || panel.URL == nil) {
        return;
    }

    NSError *error;
    if (![LayoutManager.sharedInstance writeLayout:layout toURL:panel.URL error:&error]) {
        [self showLayoutError:error messageText:@"Failed to save the layout"];
    }
}

- (IBAction)browseUserLayoutsAction:(id)sender {
    NSURL *directoryURL = [LayoutManager.sharedInstance ensureUserLayoutsDirectory];
    if (directoryURL != nil) {
        [NSWorkspace.sharedWorkspace openURL:directoryURL];
    }
}

- (IBAction)displayTrackProperties:(id)sender {
    [TrackPropertiesManager.shared displayTrackProperties];
}

- (IBAction)editKeybooardShortcutsAction:(id)sender {
    if (self.keyboardShortcutEditorWindowController == nil) {
        self.keyboardShortcutEditorWindowController = [[KeyboardShortcutEditorWindowController alloc] initWithWindowNibName:@"KeyboardShortcutEditorWindowController"];
        self.keyboardShortcutEditorViewController = [KeyboardShortcutEditorViewController new];
        self.keyboardShortcutEditorViewController.model = KeyboardShortcutManager.shared;
        self.keyboardShortcutEditorWindowController.window.contentView = self.keyboardShortcutEditorViewController.view;
    }

    KeyboardShortcutViewItem *viewItem = [KeyboardShortcutManager.shared createViewItems];
    [self.keyboardShortcutEditorViewController updateWithViewItem:viewItem];

    [self.keyboardShortcutEditorWindowController showWindow:nil];
}

#pragma mark - NSMenuDelegate

- (void)menuNeedsUpdate:(NSMenu *)menu {
    if (menu == self.uiLayoutsMenu) {
        [self updateUILayoutsMenu];
        return;
    }

    self.scrollFollowsPlayback.state = deadbeef->conf_get_int ("playlist.scroll.followplayback", 1) ? NSControlStateValueOn : NSControlStateValueOff;
    self.cursorFollowsPlayback.state = deadbeef->conf_get_int ("playlist.scroll.cursorfollowplayback", 1) ? NSControlStateValueOn : NSControlStateValueOff;

    self.stopAfterCurrentTrack.state = deadbeef->conf_get_int ("playlist.stop_after_current", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.stopAfterCurrentAlbum.state = deadbeef->conf_get_int ("playlist.stop_after_album", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.stopAfterPlaybackQueue.state = deadbeef->conf_get_int ("playlist.stop_after_queue", 0) ? NSControlStateValueOn : NSControlStateValueOff;

    self.descendingSortMode.state = deadbeef->conf_get_int ("cocoaui.sort_desc", 0) ? NSControlStateValueOn : NSControlStateValueOff;

    NSMenuItem *shuffle_items[] = {
        _orderLinear,
        _orderShuffle,
        _orderRandom,
        _orderShuffleAlbums,
        nil
    };

    ddb_shuffle_t shuffle = deadbeef->streamer_get_shuffle ();
    for (ddb_shuffle_t i = 0; shuffle_items[i]; i++) {
        shuffle_items[i].state = i==shuffle?NSControlStateValueOn:NSControlStateValueOff;
    }

    NSMenuItem *repeat_items[] = {
        _loopAll,
        _loopNone,
        _loopSingle,
        nil
    };

    ddb_repeat_t repeat = deadbeef->streamer_get_repeat ();
    for (ddb_repeat_t i = 0; repeat_items[i]; i++) {
        repeat_items[i].state = i==repeat?NSControlStateValueOn:NSControlStateValueOff;
    }
}

@end
