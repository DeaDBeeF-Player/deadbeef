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
#if !defined(__APPLE__) && defined(HAVE_CONFIG_H)
#include <config.h>
#endif
#include <deadbeef/common.h>
#include <deadbeef/deadbeef.h>
#include "../../plugins/artwork/artwork.h"
#import <objc/runtime.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import "AppDelegate.h"
#import "CocoaUIActionHandler.h"
#import "DdbTitleFormattingHelpButton.h"
#import "conf.h"
#import "CoverManager.h"
#import "DdbPlatform.h"
#import "DdbPlatformKeys.h"
#import "DdbShared.h"
#import "DdbUndoBufferRetainer.h"
#import "DesignModeDefs.h"
#import "DesignModeState.h"
#include "eqpreset.h"
#import "EqualizerWindowController.h"
#import "HelpWindowController.h"
#import "junklib.h"
#import "KeyboardShortcuts/KeyboardShortcutDispatcher.h"
#import "KeyboardShortcuts/KeyboardShortcutManager.h"
#import "KeyboardShortcuts/KeyboardShortcutManager+ViewController.h"
#import "KeyboardShortcuts/KeyboardShortcutEditorViewController.h"
#import "KeyboardShortcuts/KeyboardShortcutEditorWindowController.h"
#import "KeyViewLoop.h"
#import "LayoutManager.h"
#import "Localization.h"
#import "LogWindowController.h"
#import "MainStatusBarController.h"
#import "MenuBarVisibility.h"
#import "NowPlayable.h"
#import "NSMenu+ActionItems.h"
#import "RelocateWindowController.h"
#import "ReplayGainScannerController.h"
#import "ShellExecWindowController.h"
#import "StatusItemController.h"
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

@property (weak) IBOutlet NSMenu *windowMenu;
@property (unsafe_unretained) IBOutlet NSMenuItem *mainWindowToggleMenuItem;
@property (unsafe_unretained) IBOutlet NSMenuItem *logWindowToggleMenuItem;
@property (weak) IBOutlet NSMenuItem *equalizerWindowToggleMenuItem;


@property (nonatomic) NSMenu *mainMenu;
@property (nonatomic) NSMenu *dockMenu;


@property (nonatomic) NSWindow *addFilesWindow;
@property (weak) NSTextField *addFilesLabel;
- (IBAction)addFilesCancel:(id)sender;

@property (nonatomic) NSPanel *customSortPanel;
@property (weak) NSTextField *customSortEntry;
@property (weak) NSButton *customSortDescending;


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
@property (nonatomic) NSPanel *addLocationPanel;
- (IBAction)addLocationOKAction:(id)sender;
- (IBAction)addLocationCancelAction:(id)sender;
@property (weak) NSTextField *addLocationTextField;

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

@property (nonatomic) PreferencesWindowController *prefWindow;
@property (nonatomic) SearchWindowController *searchWindow;
@property (nonatomic) LogWindowController *logWindow;
@property (nonatomic) ShellExecWindowController *shellExecWindow;
@property (nonatomic) HelpWindowController *helpWindow;
@property (nonatomic) EqualizerWindowController *equalizerWindow;

// The icon in the system tray, nil where it is not supported
@property (nonatomic) NSMenu *trayMenu;
@property (nonatomic) StatusItemController *statusItemController;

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

+ (void)initialize {
    if (self == [AppDelegate class]) {
        DdbSetUpTableModifiers ();
    }
}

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
    [self.statusItemController configChanged];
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
        @autoreleasepool { // the files may be added on a thread of the core, which has none
            NSString *s = @(uri);
            _settingLabel = YES;
            dispatch_async(dispatch_get_main_queue(), ^{
                appDelegate.addFilesLabel.stringValue = s;
                _settingLabel = NO;
            });
        }
    }
    return fileadd_cancelled ? -1 : 0;
}

- (IBAction)addFilesCancel:(id)sender {
    fileadd_cancelled = 1;
}

static NSMenuItem *
addMenuItem (NSMenu *menu, NSString *title, SEL action, id target, NSString *keyEquivalent, NSEventModifierFlags modifierMask) {
    NSMenuItem *item = [[NSMenuItem alloc] initWithTitle:title action:action keyEquivalent:keyEquivalent ?: @""];
    item.target = target;
    item.keyEquivalentModifierMask = DdbPhysicalModifiersFromMacModifiers (modifierMask);
    [menu addItem:item];
    return item;
}

// Takes the English title, marked with N_(), and shows its translation. Actions of plugins name the menus in English
// ("File/Add Audio CD"), so the item keeps that title as its represented object.
static NSMenu *
addSubmenu (NSMenu *parent, NSString *englishTitle) {
    NSString *title = _(englishTitle);
    NSMenuItem *item = [[NSMenuItem alloc] initWithTitle:title action:nil keyEquivalent:@""];
    NSMenu *submenu = [[NSMenu alloc] initWithTitle:title];
    item.representedObject = englishTitle;
    item.submenu = submenu;
    [parent addItem:item];
    return submenu;
}

// The tap is provided by a decoder plugin, which only macOS has. It also loads where the system is too old for it to work.
- (BOOL)appleMusicTapAvailable {
    if (@available(macOS 14.2, *)) {
        return deadbeef->plug_get_for_id ("applemusictap") != NULL;
    }
    return NO;
}

- (void)buildMainMenu {
    const DdbMainMenuShortcuts shortcuts = ddbMainMenuShortcuts;
    NSMenu *mainMenu = [[NSMenu alloc] initWithTitle:@"AMainMenu"];

#ifdef __APPLE__
    // App menu
    NSMenu *appMenu = addSubmenu (mainMenu, @"deadbeef");
    addMenuItem (appMenu, _(@"About DeaDBeeF"), @selector(showAboutPanel:), self, @"", 0);
    [appMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (appMenu, _(@"Settings…"), @selector(openPrefWindow:), self, @",", NSEventModifierFlagCommand);
    addMenuItem (appMenu, _(@"Media Library Settings…"), @selector(openMedialibPrefs:), self, @"", 0);
    addMenuItem (appMenu, _(@"Hotkey Settings…"), @selector(openHotkeysPrefs:), self, @"", 0);
    addMenuItem (appMenu, _(@"DSP Settings…"), @selector(openDSPSettings:), self, @"", 0);
    addMenuItem (appMenu, _(@"Custom Shell Commands…"), @selector(openShellExecSettings:), self, @"", 0);
    // Services, hiding the application and the other applications is a macOS concept
    [appMenu addItem:NSMenuItem.separatorItem];
    NSMenu *servicesMenu = addSubmenu (appMenu, N_(@"Services"));
    NSApp.servicesMenu = servicesMenu;
    [appMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (appMenu, _(@"Hide DeaDBeeF"), @selector(hide:), nil, @"h", NSEventModifierFlagCommand);
    addMenuItem (appMenu, _(@"Hide Others"), @selector(hideOtherApplications:), nil, @"h", NSEventModifierFlagOption | NSEventModifierFlagCommand);
    addMenuItem (appMenu, _(@"Show All"), @selector(unhideAllApplications:), nil, @"", 0);
    [appMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (appMenu, _(@"Quit DeaDBeeF"), @selector(terminate:), NSApp, @"q", NSEventModifierFlagCommand);
#endif
    // Off Apple there is no application menu: its items are the last ones of the File, Edit and Help menus

    // File menu
    NSMenu *fileMenu = addSubmenu (mainMenu, N_(@"File"));
    addMenuItem (fileMenu, _(@"Open File(s)"), @selector(openFilesAction:), self, @"o", NSEventModifierFlagCommand);
    [fileMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (fileMenu, _(@"Close Window"), @selector(performClose:), nil, shortcuts.closeWindow.key, shortcuts.closeWindow.modifiers);
    addMenuItem (fileMenu, _(@"Close Tab"), NSSelectorFromString (@"performCloseTabAction:"), nil, shortcuts.closeTab.key, shortcuts.closeTab.modifiers);
    [fileMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (fileMenu, _(@"Add File(s)"), @selector(addFilesAction:), self, @"", 0);
    addMenuItem (fileMenu, _(@"Add Folder(s)"), @selector(addFoldersAction:), self, @"", 0);
    addMenuItem (fileMenu, _(@"Add Location"), @selector(addLocationAction:), self, @"", 0);
    if ([self appleMusicTapAvailable]) {
        addMenuItem (fileMenu, _(@"Add Apple Music Visualization Tap"), @selector(addAppleMusicTapAction:), self, @"", 0);
    }
    [fileMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (fileMenu, _(@"New Playlist"), @selector(newPlaylistAction:), self, @"n", NSEventModifierFlagCommand);
    addMenuItem (fileMenu, _(@"Load Playlist"), @selector(loadPlaylistAction:), self, @"", 0);
    addMenuItem (fileMenu, _(@"Save Playlist"), @selector(savePlaylistAction:), self, @"", 0);
    [fileMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (fileMenu, _(@"Relocate…"), @selector(relocateAction:), self, @"", 0);
#ifndef __APPLE__
    [fileMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (fileMenu, _(@"Quit DeaDBeeF"), @selector(terminate:), NSApp, @"q", NSEventModifierFlagCommand);
#endif

    // Edit menu
    NSMenu *editMenu = addSubmenu (mainMenu, N_(@"Edit"));
    addMenuItem (editMenu, _(@"Undo"), NSSelectorFromString (@"undo:"), nil, @"z", NSEventModifierFlagCommand);
    addMenuItem (editMenu, _(@"Redo"), NSSelectorFromString (@"redo:"), nil, @"Z", NSEventModifierFlagCommand);
    [editMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (editMenu, _(@"Cut"), @selector(cut:), nil, @"x", NSEventModifierFlagCommand);
    addMenuItem (editMenu, _(@"Copy"), @selector(copy:), nil, @"c", NSEventModifierFlagCommand);
    addMenuItem (editMenu, _(@"Paste"), @selector(paste:), nil, @"v", NSEventModifierFlagCommand);
#ifdef __APPLE__
    addMenuItem (editMenu, _(@"Paste and Match Style"), @selector(pasteAsPlainText:), nil, @"V", NSEventModifierFlagOption | NSEventModifierFlagCommand);
#endif
    addMenuItem (editMenu, _(@"Delete"), @selector(delete:), nil, DdbDeleteKeyEquivalent, 0);
    addMenuItem (editMenu, _(@"Select All"), @selector(selectAll:), nil, @"a", NSEventModifierFlagCommand);
    addMenuItem (editMenu, _(@"Deselect All"), NSSelectorFromString (@"deselectAll:"), nil, @"", 0);
    addMenuItem (editMenu, _(@"Invert Selection"), NSSelectorFromString (@"invertSelectionAction:"), nil, @"", 0);
    [editMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (editMenu, _(@"Track Properties"), @selector(displayTrackProperties:), nil, @"i", NSEventModifierFlagCommand);
    [editMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (editMenu, _(@"Clear Current Playlist"), @selector(clearAction:), self, @"", 0);

    NSMenu *sortMenu = addSubmenu (editMenu, N_(@"Sort Current Playlist By"));
    self.descendingSortMode = addMenuItem (sortMenu, _(@"Descending"), @selector(toggleDescendingSortOrderAction:), self, @"", 0);
    [sortMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (sortMenu, _(@"Title"), @selector(sortPlaylistByTitle:), self, @"", 0);
    addMenuItem (sortMenu, _(@"Track Number"), @selector(sortPlaylistByTrackNumber:), self, @"", 0);
    addMenuItem (sortMenu, _(@"Album"), @selector(sortPlaylistByAlbum:), self, @"", 0);
    addMenuItem (sortMenu, _(@"Artist"), @selector(sortPlaylistByArtist:), self, @"", 0);
    addMenuItem (sortMenu, _(@"Date"), @selector(sortPlaylistByDate:), self, @"", 0);
    addMenuItem (sortMenu, _(@"Random"), @selector(sortPlaylistRandom:), self, @"", 0);
    addMenuItem (sortMenu, _(@"Custom"), @selector(sortPlaylistCustom:), self, @"", 0);

    [editMenu addItem:NSMenuItem.separatorItem];

    NSMenu *findMenu = addSubmenu (editMenu, N_(@"Find"));
    addMenuItem (findMenu, _(@"Find…"), @selector(performFindPanelAction:), nil, @"f", NSEventModifierFlagCommand).tag = 1;
    addMenuItem (findMenu, _(@"Find Next"), @selector(performFindPanelAction:), nil, @"g", NSEventModifierFlagCommand).tag = 2;
    addMenuItem (findMenu, _(@"Find Previous"), @selector(performFindPanelAction:), nil, @"G", NSEventModifierFlagCommand).tag = 3;
    addMenuItem (findMenu, _(@"Use Selection for Find"), @selector(performFindPanelAction:), nil, @"e", NSEventModifierFlagCommand).tag = 7;
    addMenuItem (findMenu, _(@"Jump to Selection"), @selector(centerSelectionInVisibleArea:), nil, @"j", NSEventModifierFlagCommand);

#ifndef __APPLE__
    [editMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (editMenu, _(@"Settings…"), @selector(openPrefWindow:), self, @",", NSEventModifierFlagCommand);
    addMenuItem (editMenu, _(@"Media Library Settings…"), @selector(openMedialibPrefs:), self, @"", 0);
    addMenuItem (editMenu, _(@"Hotkey Settings…"), @selector(openHotkeysPrefs:), self, @"", 0);
    addMenuItem (editMenu, _(@"DSP Settings…"), @selector(openDSPSettings:), self, @"", 0);
    addMenuItem (editMenu, _(@"Custom Shell Commands…"), @selector(openShellExecSettings:), self, @"", 0);
#endif
#ifdef __APPLE__
    // Spelling, substitutions, transformations and speech are services of macOS text views
    NSMenu *spellingMenu = addSubmenu (editMenu, N_(@"Spelling and Grammar"));
    spellingMenu.title = _(@"Spelling");
    addMenuItem (spellingMenu, _(@"Show Spelling and Grammar"), @selector(showGuessPanel:), nil, @":", NSEventModifierFlagCommand);
    addMenuItem (spellingMenu, _(@"Check Document Now"), @selector(checkSpelling:), nil, @";", NSEventModifierFlagCommand);
    [spellingMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (spellingMenu, _(@"Check Spelling While Typing"), @selector(toggleContinuousSpellChecking:), nil, @"", 0);
    addMenuItem (spellingMenu, _(@"Check Grammar with Spelling"), @selector(toggleGrammarChecking:), nil, @"", 0);
    addMenuItem (spellingMenu, _(@"Correct Spelling Automatically"), @selector(toggleAutomaticSpellingCorrection:), nil, @"", 0);

    NSMenu *substitutionsMenu = addSubmenu (editMenu, N_(@"Substitutions"));
    addMenuItem (substitutionsMenu, _(@"Show Substitutions"), @selector(orderFrontSubstitutionsPanel:), nil, @"", 0);
    [substitutionsMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (substitutionsMenu, _(@"Smart Copy/Paste"), @selector(toggleSmartInsertDelete:), nil, @"", 0);
    addMenuItem (substitutionsMenu, _(@"Smart Quotes"), @selector(toggleAutomaticQuoteSubstitution:), nil, @"", 0);
    addMenuItem (substitutionsMenu, _(@"Smart Dashes"), @selector(toggleAutomaticDashSubstitution:), nil, @"", 0);
    addMenuItem (substitutionsMenu, _(@"Smart Links"), @selector(toggleAutomaticLinkDetection:), nil, @"", 0);
    addMenuItem (substitutionsMenu, _(@"Data Detectors"), @selector(toggleAutomaticDataDetection:), nil, @"", 0);
    addMenuItem (substitutionsMenu, _(@"Text Replacement"), @selector(toggleAutomaticTextReplacement:), nil, @"", 0);

    NSMenu *transformationsMenu = addSubmenu (editMenu, N_(@"Transformations"));
    addMenuItem (transformationsMenu, _(@"Make Upper Case"), @selector(uppercaseWord:), nil, @"", 0);
    addMenuItem (transformationsMenu, _(@"Make Lower Case"), @selector(lowercaseWord:), nil, @"", 0);
    addMenuItem (transformationsMenu, _(@"Capitalize"), @selector(capitalizeWord:), nil, @"", 0);

    NSMenu *speechMenu = addSubmenu (editMenu, N_(@"Speech"));
    addMenuItem (speechMenu, _(@"Start Speaking"), @selector(startSpeaking:), nil, @"", 0);
    addMenuItem (speechMenu, _(@"Stop Speaking"), @selector(stopSpeaking:), nil, @"", 0);
#endif

    // View menu
    NSMenu *viewMenu = addSubmenu (mainMenu, N_(@"View"));
    addMenuItem (viewMenu, _(@"Show Toolbar"), @selector(toggleToolbarShown:), nil, shortcuts.showToolbar.key, shortcuts.showToolbar.modifiers);
    [viewMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (viewMenu, _(@"Show Sidebar"), @selector(toggleSidebar:), nil, shortcuts.showSidebar.key, shortcuts.showSidebar.modifiers);
    addMenuItem (viewMenu, _(@"Show Status Bar"), @selector(toggleStatusBarAction:), self, @"", 0);
    addMenuItem (viewMenu, _(@"Enter Full Screen"), @selector(toggleFullScreen:), nil, shortcuts.enterFullScreen.key, shortcuts.enterFullScreen.modifiers);
    [viewMenu addItem:NSMenuItem.separatorItem];
    self.designModeMenuItem = addMenuItem (viewMenu, _(@"Design Mode"), NSSelectorFromString (@"toggleDesignModeAction:"), nil, @"", 0);

    // Playback menu
    NSMenu *playbackMenu = addSubmenu (mainMenu, N_(@"Playback"));
    playbackMenu.delegate = self;
    addMenuItem (playbackMenu, _(@"Previous"), @selector(previousAction:), self, @"z", 0);
    addMenuItem (playbackMenu, _(@"Play"), @selector(playAction:), self, @"x", 0);
    addMenuItem (playbackMenu, _(@"Pause"), @selector(pauseAction:), self, @"c", 0);
    addMenuItem (playbackMenu, _(@"Stop"), @selector(stopAction:), self, @"v", 0);
    addMenuItem (playbackMenu, _(@"Next"), @selector(nextAction:), self, @"b", 0);
    addMenuItem (playbackMenu, _(@"Play Random Track"), @selector(playRandomAction:), self, @"n", 0);
    [playbackMenu addItem:NSMenuItem.separatorItem];

    NSMenu *shuffleMenu = addSubmenu (playbackMenu, N_(@"Shuffle"));
    self.orderLinear = addMenuItem (shuffleMenu, _(@"Off"), @selector(orderLinearAction:), self, @"", 0);
    self.orderShuffle = addMenuItem (shuffleMenu, _(@"Tracks"), @selector(orderShuffleAction:), self, @"", 0);
    self.orderShuffleAlbums = addMenuItem (shuffleMenu, _(@"Albums"), @selector(orderShuffleAlbumsAction:), self, @"", 0);
    self.orderRandom = addMenuItem (shuffleMenu, _(@"Random Tracks"), @selector(orderRandomAction:), self, @"", 0);

    NSMenu *repeatMenu = addSubmenu (playbackMenu, N_(@"Repeat"));
    self.loopNone = addMenuItem (repeatMenu, _(@"Off"), @selector(loopNoneAction:), self, @"", 0);
    self.loopAll = addMenuItem (repeatMenu, _(@"All Tracks"), @selector(loopAllAction:), self, @"", 0);
    self.loopSingle = addMenuItem (repeatMenu, _(@"One Track"), @selector(loopSingleAction:), self, @"", 0);

    self.cursorFollowsPlayback = addMenuItem (playbackMenu, _(@"Cursor Follows Playback"), @selector(cursorFollowsPlaybackAction:), self, @"", 0);
    self.scrollFollowsPlayback = addMenuItem (playbackMenu, _(@"Scroll Follows Playback"), @selector(scrollFollowsPlaybackAction:), self, @"", 0);
    self.stopAfterCurrentTrack = addMenuItem (playbackMenu, _(@"Stop After Current Track"), @selector(stopAfterCurrentTrackAction:), self, @"", 0);
    self.stopAfterCurrentAlbum = addMenuItem (playbackMenu, _(@"Stop After Current Album"), @selector(stopAfterCurrentAlbumAction:), self, @"", 0);
    self.stopAfterPlaybackQueue = addMenuItem (playbackMenu, _(@"Stop After Playback Queue"), @selector(stopAfterPlaybackQueueAction:), self, @"", 0);

    // Window menu
    NSMenu *windowMenu = addSubmenu (mainMenu, N_(@"Window"));
    windowMenu.delegate = self;
    NSApp.windowsMenu = windowMenu;
    self.windowMenu = windowMenu;
    addMenuItem (windowMenu, _(@"Minimize"), @selector(performMiniaturize:), nil, @"m", NSEventModifierFlagCommand);
    addMenuItem (windowMenu, _(@"Zoom"), @selector(performZoom:), nil, @"", 0);
    [windowMenu addItem:NSMenuItem.separatorItem];
#ifdef __APPLE__
    addMenuItem (windowMenu, _(@"Bring All to Front"), @selector(arrangeInFront:), nil, @"", 0);
    [windowMenu addItem:NSMenuItem.separatorItem];
#endif
    self.mainWindowToggleMenuItem = addMenuItem (windowMenu, _(@"Main Window"), @selector(showMainWinAction:), self, @"", 0);
    self.mainWindowToggleMenuItem.state = NSControlStateValueOn;
    self.equalizerWindowToggleMenuItem = addMenuItem (windowMenu, _(@"Equalizer Window"), @selector(showEqualizerWindowAction:), self, @"", 0);
    self.logWindowToggleMenuItem = addMenuItem (windowMenu, _(@"Log Window"), @selector(showLogWindowAction:), self, @"", 0);

    // Help menu
    NSMenu *helpMenu = addSubmenu (mainMenu, N_(@"Help"));
    NSApp.helpMenu = helpMenu;
    addMenuItem (helpMenu, _(@"DeaDBeeF Help"), @selector(showHelp:), self, @"?", NSEventModifierFlagCommand);
    addMenuItem (helpMenu, _(@"ChangeLog"), @selector(showChangelog:), self, @"", 0);
    [helpMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (helpMenu, _(@"GPLv2"), @selector(showGPL:), self, @"", 0);
    addMenuItem (helpMenu, _(@"LGPLv2.1"), @selector(showLGPL:), self, @"", 0);
#ifndef __APPLE__
    [helpMenu addItem:NSMenuItem.separatorItem];
    addMenuItem (helpMenu, _(@"About DeaDBeeF"), @selector(showAboutPanel:), self, @"", 0);
#endif

    self.mainMenu = mainMenu;
    NSApp.mainMenu = mainMenu;

    // Dock menu
    self.dockMenu = [self createPlaybackMenuWithKeyEquivalents:YES];

    if (DdbTrayIconSupported) {
        // The menu of the icon in the system tray. The keys don't work while the application is in the background.
        NSMenu *trayMenu = [self createPlaybackMenuWithKeyEquivalents:NO];
        [trayMenu addItem:NSMenuItem.separatorItem];
        addMenuItem (trayMenu, _(@"Quit"), @selector(terminate:), NSApp, @"", 0);
        self.trayMenu = trayMenu;
    }
}

- (NSMenu *)createPlaybackMenuWithKeyEquivalents:(BOOL)keyEquivalents {
    NSMenu *menu = [[NSMenu alloc] initWithTitle:@""];
    menu.autoenablesItems = NO;
    addMenuItem (menu, _(@"Previous"), @selector(previousAction:), self, keyEquivalents ? @"z" : @"", 0);
    addMenuItem (menu, _(@"Play"), @selector(playAction:), self, keyEquivalents ? @"x" : @"", 0);
    addMenuItem (menu, _(@"Pause"), @selector(pauseAction:), self, keyEquivalents ? @"c" : @"", 0);
    addMenuItem (menu, _(@"Stop"), @selector(stopAction:), self, keyEquivalents ? @"v" : @"", 0);
    addMenuItem (menu, _(@"Next"), @selector(nextAction:), self, keyEquivalents ? @"b" : @"", 0);
    return menu;
}

// The items about the current track, which are above the others in the playback menu: none if title is nil
- (void)setNowPlayingTitle:(NSString *)title artistAlbum:(NSString *)artistAlbum inMenu:(NSMenu *)menu {
    static const NSInteger nowPlayingTag = 1;
    NSMenuItem *previous;
    while ((previous = [menu itemWithTag:nowPlayingTag])) {
        [menu removeItem:previous];
    }
    if (title == nil) {
        return;
    }

    NSArray<NSMenuItem *> *items = @[
        [[NSMenuItem alloc] initWithTitle:_(@"Now playing") action:nil keyEquivalent:@""],
        [[NSMenuItem alloc] initWithTitle:title action:nil keyEquivalent:@""],
        [[NSMenuItem alloc] initWithTitle:artistAlbum action:nil keyEquivalent:@""],
        [NSMenuItem separatorItem],
    ];
    for (NSUInteger i = 0; i < items.count; i++) {
        items[i].enabled = NO;
        items[i].tag = nowPlayingTag;
        [menu insertItem:items[i] atIndex:i];
    }
}

- (void)buildUtilityPanels {
    NSWindowStyleMask panelStyleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable | NSWindowStyleMaskUtilityWindow;

    // Add Location panel
    NSPanel *addLocationPanel = [[NSPanel alloc] initWithContentRect:NSMakeRect (167, 107, 364, 93)
                                                           styleMask:panelStyleMask
                                                             backing:NSBackingStoreBuffered
                                                               defer:NO];
    addLocationPanel.title = _(@"Add Location");
    addLocationPanel.allowsToolTipsWhenApplicationIsInactive = NO;
    addLocationPanel.autorecalculatesKeyViewLoop = NO;
    addLocationPanel.hidesOnDeactivate = YES;
    addLocationPanel.releasedWhenClosed = NO;

    NSView *locContent = addLocationPanel.contentView;
    NSTextField *locLabel = [NSTextField labelWithString:_(@"Location:")];
    locLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [locLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *addLocationTextField = [NSTextField textFieldWithString:@""];
    addLocationTextField.translatesAutoresizingMaskIntoConstraints = NO;
    addLocationTextField.placeholderString = _(@"Type URL here");
    addLocationTextField.font = [NSFont systemFontOfSize:11];
    addLocationTextField.lineBreakMode = NSLineBreakByClipping;
    addLocationTextField.cell.scrollable = YES;

    NSButton *locCancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(addLocationCancelAction:)];
    locCancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    locCancelButton.keyEquivalent = @"\033";

    NSButton *locAddButton = [NSButton buttonWithTitle:_(@"Add") target:self action:@selector(addLocationOKAction:)];
    locAddButton.translatesAutoresizingMaskIntoConstraints = NO;
    locAddButton.keyEquivalent = @"\r";

    [locContent addSubview:locLabel];
    [locContent addSubview:addLocationTextField];
    [locContent addSubview:locCancelButton];
    [locContent addSubview:locAddButton];

    [NSLayoutConstraint activateConstraints:@[
        [locLabel.leadingAnchor constraintEqualToAnchor:locContent.leadingAnchor constant:20],
        [addLocationTextField.topAnchor constraintEqualToAnchor:locContent.topAnchor constant:20],
        [addLocationTextField.leadingAnchor constraintEqualToAnchor:locLabel.trailingAnchor constant:8],
        [addLocationTextField.trailingAnchor constraintEqualToAnchor:locContent.trailingAnchor constant:-20],
        [locLabel.firstBaselineAnchor constraintEqualToAnchor:addLocationTextField.firstBaselineAnchor],

        [locAddButton.topAnchor constraintEqualToAnchor:addLocationTextField.bottomAnchor constant:12],
        [locAddButton.trailingAnchor constraintEqualToAnchor:locContent.trailingAnchor constant:-20],
        [locAddButton.bottomAnchor constraintEqualToAnchor:locContent.bottomAnchor constant:-16],
        [locAddButton.leadingAnchor constraintEqualToAnchor:locCancelButton.trailingAnchor constant:12],
        [locCancelButton.firstBaselineAnchor constraintEqualToAnchor:locAddButton.firstBaselineAnchor],
    ]];

    self.addLocationPanel = addLocationPanel;
    self.addLocationTextField = addLocationTextField;

    // Adding files window
    NSWindow *addFilesWindow = [[NSWindow alloc] initWithContentRect:NSMakeRect (163, 199, 368, 68)
                                                           styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskMiniaturizable
                                                             backing:NSBackingStoreBuffered
                                                               defer:NO];
    addFilesWindow.title = _(@"Adding Files…");
    addFilesWindow.allowsToolTipsWhenApplicationIsInactive = NO;
    addFilesWindow.autorecalculatesKeyViewLoop = NO;
    addFilesWindow.releasedWhenClosed = NO;

    NSView *addFilesContent = addFilesWindow.contentView;
    NSTextField *addFilesLabel = [NSTextField textFieldWithString:@""];
    addFilesLabel.translatesAutoresizingMaskIntoConstraints = NO;
    addFilesLabel.editable = NO;
    addFilesLabel.usesSingleLineMode = YES;
    addFilesLabel.lineBreakMode = NSLineBreakByTruncatingHead;
    addFilesLabel.allowsEditingTextAttributes = NO;

    NSButton *addFilesCancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(addFilesCancel:)];
    addFilesCancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    addFilesCancelButton.keyEquivalent = @"\033";

    [addFilesContent addSubview:addFilesLabel];
    [addFilesContent addSubview:addFilesCancelButton];

    [NSLayoutConstraint activateConstraints:@[
        [addFilesLabel.topAnchor constraintEqualToAnchor:addFilesContent.topAnchor constant:9],
        [addFilesLabel.leadingAnchor constraintEqualToAnchor:addFilesContent.leadingAnchor constant:8],
        [addFilesLabel.trailingAnchor constraintEqualToAnchor:addFilesContent.trailingAnchor constant:-8],

        [addFilesCancelButton.topAnchor constraintEqualToAnchor:addFilesLabel.bottomAnchor constant:6],
        [addFilesCancelButton.trailingAnchor constraintEqualToAnchor:addFilesContent.trailingAnchor constant:-8],
        [addFilesCancelButton.bottomAnchor constraintEqualToAnchor:addFilesContent.bottomAnchor constant:-8],
    ]];

    self.addFilesWindow = addFilesWindow;
    self.addFilesLabel = addFilesLabel;

    // Custom Sort panel
    NSPanel *customSortPanel = [[NSPanel alloc] initWithContentRect:NSMakeRect (167, 107, 327, 120)
                                                          styleMask:panelStyleMask
                                                            backing:NSBackingStoreBuffered
                                                              defer:NO];
    customSortPanel.title = _(@"Custom Sort");
    customSortPanel.allowsToolTipsWhenApplicationIsInactive = NO;
    customSortPanel.autorecalculatesKeyViewLoop = NO;
    customSortPanel.hidesOnDeactivate = YES;
    customSortPanel.releasedWhenClosed = NO;
    customSortPanel.contentMinSize = NSMakeSize (327, 120);

    NSView *sortContent = customSortPanel.contentView;
    NSTextField *sortPatternLabel = [NSTextField labelWithString:_(@"Sort pattern:")];
    sortPatternLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [sortPatternLabel setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *customSortEntry = [NSTextField textFieldWithString:@""];
    customSortEntry.translatesAutoresizingMaskIntoConstraints = NO;
    customSortEntry.lineBreakMode = NSLineBreakByClipping;
    customSortEntry.cell.scrollable = YES;

    DdbTitleFormattingHelpButton *helpButton = [[DdbTitleFormattingHelpButton alloc] initWithFrame:NSZeroRect];
    helpButton.translatesAutoresizingMaskIntoConstraints = NO;

    NSButton *customSortDescending = [NSButton checkboxWithTitle:_(@"Sort in descending order") target:nil action:nil];
    customSortDescending.translatesAutoresizingMaskIntoConstraints = NO;

    NSButton *sortCancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(customSortCancelAction:)];
    sortCancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    sortCancelButton.keyEquivalent = @"\033";

    NSButton *sortOKButton = [NSButton buttonWithTitle:_(@"OK") target:self action:@selector(customSortOKAction:)];
    sortOKButton.translatesAutoresizingMaskIntoConstraints = NO;
    sortOKButton.keyEquivalent = @"\r";

    [sortContent addSubview:sortPatternLabel];
    [sortContent addSubview:customSortEntry];
    [sortContent addSubview:helpButton];
    [sortContent addSubview:customSortDescending];
    [sortContent addSubview:sortCancelButton];
    [sortContent addSubview:sortOKButton];

    [NSLayoutConstraint activateConstraints:@[
        [sortPatternLabel.leadingAnchor constraintEqualToAnchor:sortContent.leadingAnchor constant:20],
        [customSortEntry.topAnchor constraintEqualToAnchor:sortContent.topAnchor constant:18],
        [customSortEntry.leadingAnchor constraintEqualToAnchor:sortPatternLabel.trailingAnchor constant:8],
        [sortPatternLabel.firstBaselineAnchor constraintEqualToAnchor:customSortEntry.firstBaselineAnchor],

        [helpButton.leadingAnchor constraintEqualToAnchor:customSortEntry.trailingAnchor constant:8],
        [helpButton.trailingAnchor constraintEqualToAnchor:sortContent.trailingAnchor constant:-20],
        [helpButton.centerYAnchor constraintEqualToAnchor:customSortEntry.centerYAnchor],

        [customSortDescending.topAnchor constraintEqualToAnchor:customSortEntry.bottomAnchor constant:8],
        [customSortDescending.leadingAnchor constraintEqualToAnchor:sortContent.leadingAnchor constant:20],

        [sortOKButton.topAnchor constraintEqualToAnchor:customSortDescending.bottomAnchor constant:12],
        [sortOKButton.trailingAnchor constraintEqualToAnchor:sortContent.trailingAnchor constant:-20],
        [sortOKButton.bottomAnchor constraintEqualToAnchor:sortContent.bottomAnchor constant:-16],
        [sortOKButton.leadingAnchor constraintEqualToAnchor:sortCancelButton.trailingAnchor constant:12],
        [sortCancelButton.firstBaselineAnchor constraintEqualToAnchor:sortOKButton.firstBaselineAnchor],
    ]];

    self.customSortPanel = customSortPanel;
    self.customSortEntry = customSortEntry;
    self.customSortDescending = customSortDescending;
}

- (void)setupUI {
    if (DdbMenuBarCanBeHidden) {
        [MenuBarVisibility restore];
    }
    [self buildMainMenu];
    [self buildUtilityPanels];

    self.designModeState = DesignModeState.sharedInstance;
    self.mediaLibraryManager = [MediaLibraryManager new];
    [self initMainMenu];
    [KeyboardShortcutManager.shared updateWithMenu:self.mainMenu];
    [self initMainWindow];
    [self initSearchWindow];
    [self initLogWindow];
    [self initEqualizerWindow];

    KeyboardShortcutDispatcher.shared.mainWindow = self.mainWindow.window;
    [KeyboardShortcutDispatcher.shared start];
    [KeyViewLoop start];
    CocoaUIActions.performer = [[CocoaUIActionHandler alloc] initWithAppDelegate:self];
}

- (void)initMainWindow {
    _mainWindow = [MainWindowController new];
    _mainWindow.mediaLibraryManager = self.mediaLibraryManager;
    _mainWindow.shouldCascadeWindows = NO;
    _mainWindow.window.releasedWhenClosed = NO;
    _mainWindow.window.excludedFromWindowsMenu = YES;
    _mainWindow.window.isVisible = YES;
}

- (void)initSearchWindow {
    _searchWindow = [SearchWindowController new];
    _searchWindow.shouldCascadeWindows = NO;
}

- (void)initLogWindow {
    _logWindow = [LogWindowController new];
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

    self.uiLayoutsMenu = [[NSMenu alloc] initWithTitle:_(@"UI Layouts")];
    self.uiLayoutsMenu.delegate = self;
    self.uiLayoutsMenu.autoenablesItems = NO;

    NSMenuItem *item = [[NSMenuItem alloc] initWithTitle:_(@"UI Layouts") action:nil keyEquivalent:@""];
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
        [menu addItem:[self disabledMenuItemWithTitle:_(@"No Layouts Found")]];
    }
    if (builtIn.count != 0) {
        [menu addItem:[self disabledMenuItemWithTitle:_(@"Built-in Layouts:")]];
        [self addLayoutEntries:builtIn toMenu:menu];
    }
    if (builtIn.count != 0 && user.count != 0) {
        [menu addItem:NSMenuItem.separatorItem];
    }
    if (user.count != 0) {
        [menu addItem:[self disabledMenuItemWithTitle:_(@"User Layouts:")]];
        [self addLayoutEntries:user toMenu:menu];
    }

    [menu addItem:NSMenuItem.separatorItem];

    NSMenuItem *loadItem = [[NSMenuItem alloc] initWithTitle:_(@"Load from File…") action:@selector(loadLayoutFromFileAction:) keyEquivalent:@""];
    loadItem.target = self;
    [menu addItem:loadItem];

    NSMenuItem *saveItem = [[NSMenuItem alloc] initWithTitle:_(@"Save to File…") action:@selector(saveLayoutToFileAction:) keyEquivalent:@""];
    saveItem.target = self;
    [menu addItem:saveItem];

    NSString *browseTitle = [NSString stringWithFormat:_(@"Browse User Layouts in %@"), _(DdbFileManagerName)];
    NSMenuItem *browseItem = [[NSMenuItem alloc] initWithTitle:browseTitle action:@selector(browseUserLayoutsAction:) keyEquivalent:@""];
    browseItem.target = self;
    [menu addItem:browseItem];
}

- (BOOL)equalizerAvailable {
    return eq_get_enabled () >= 0;
}

- (void)initEqualizerWindow {
    if (!_equalizerWindow) {
        _equalizerWindow = [EqualizerWindowController new];
        _equalizerWindow.window.excludedFromWindowsMenu = YES;
    }
}

- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)sender {
    if (deadbeef->have_background_jobs ()) {
        NSAlert *alert = [NSAlert new];
        alert.messageText = _(@"Do you really want to quit now?");
        alert.informativeText = _(@"The player is currently running background tasks. If you quit now, the tasks will be cancelled or interrupted. This may result in data loss.");
        [alert addButtonWithTitle:_(@"No")];
        [alert addButtonWithTitle:_(@"Yes")];
        // Anything but "Yes" means "No", also when the alert couldn't be shown, or was closed without an answer
        NSModalResponse res = [alert runModal];
        if (res != NSAlertSecondButtonReturn) {
            return NSTerminateCancel;
        }
    }

    CoverManager.shared.isTerminating = YES;
    deadbeef->sendmessage(DB_EV_TERMINATE, 0, 0, 0);
    return NSTerminateLater;
}

// Windows doesn't let an application ask anything at a logoff, as applicationShouldTerminate: does on macOS. It shows this
// text instead, with the choice to log off anyway. (Only ApeKitten on Windows calls this)
- (NSString *)applicationReasonToRefuseSessionEnd:(NSApplication *)sender {
    if (deadbeef->have_background_jobs ()) {
        return _(@"DeaDBeeF is currently running background tasks, which would be cancelled or interrupted.");
    }
    return nil;
}

#ifdef __APPLE__
extern void
main_cleanup_and_quit (void);
#endif

- (void)applicationWillTerminate:(NSNotification *)notification {
#ifdef _WIN32
    // When the user logs off, Windows may end the process as soon as this method returns, before main() gets to save
    // anything. Otherwise main() saves again: only the playlists which changed since, and the configuration.
    deadbeef->pl_save_all ();
    deadbeef->conf_save ();
    if (!CoverManager.shared.isTerminating) {
        // The user can't be asked about the background jobs at a logoff: the application ends without its consent, and
        // main() waits for the end of the player's main loop
        CoverManager.shared.isTerminating = YES;
        deadbeef->sendmessage (DB_EV_TERMINATE, 0, 0, 0);
    }
#endif
    @autoreleasepool {
        CocoaUIActions.performer = nil;
        self.statusItemController = nil;
        [DdbUndoBufferRetainer cleanupShared];
        [ConverterWindowController cleanup];
        [ReplayGainScannerController cleanup];
        [_searchWindow close];
        _searchWindow = nil;
        self.nowPlayable = nil;
        [self.logWindow close];
        self.logWindow = nil;

        [_mainWindow cleanup];
        [self.mainWindow.window close];
        self.mainWindow = nil;
        [TrackPropertiesManager deinitializeSharedInstance];
        // The preferences stay alive until the application delegate is released, which is after the media library is freed
        [_prefWindow cleanup];
        [self.mediaLibraryManager cleanup];
        self.mediaLibraryManager = nil;

        self.designModeState = nil;
        [DesignModeState freeSharedInstance];
        [LayoutManager freeSharedInstance];

        deadbeef->unlisten_file_add_beginend(_listenerFileAddBeginAddIdentifier);
        deadbeef->unlisten_file_added(_listenerFileAddedIdentifier);
    }
#ifdef __APPLE__
    main_cleanup_and_quit();
    // main_cleanup_and_quit will call "exit" after async jobs finish, which may occur on another thread.
    // Therefore inifinite wait here.
    for (;;) {
        usleep(10000000);
    }
#endif
    // On Linux and Windows the application run loop returns after the DB_EV_TERMINATE sequence (same as in gtkui),
    // and the core calls main_cleanup_and_quit from main().
#ifdef _WIN32
    // What the windows changed in the configuration when they were closed
    deadbeef->conf_save ();
#endif
}

- (void)applicationWillFinishLaunching:(NSNotification *)notification {
    [self setupUI];
}

- (void)applicationDidFinishLaunching:(NSNotification *)aNotification {
#ifdef SIGPIPE // not on Windows
    // high sierra would terminate the app on SIGPIPE by default, which breaks converter error handling
    signal(SIGPIPE, SIG_IGN);
#endif

    _firstSelected = -1;

    self.statusItemController = DdbCreateStatusItemController (self.trayMenu, self.mainWindow.window);
    self.mainWindow.statusItemController = self.statusItemController;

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

    // The core runs before the user interface: its messages up to here may have been lost
    [NSNotificationCenter.defaultCenter postNotificationName:@"ApplicationDidStart" object:nil];
}



- (BOOL)applicationShouldHandleReopen:(NSApplication *)sender hasVisibleWindows:(BOOL)flag{
    _mainWindow.window.isVisible = YES;
    return YES;
}

- (void)addIncomingFiles:(NSArray<NSString *> *)filenames {
#ifndef __APPLE__
    // add_paths is internal to the core executable, and not available to plugins on Linux and Windows.
    // Incoming files are not delivered to the application on this platform; the core handles command line and IPC.
    (void)filenames;
    return;
#else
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
#endif
}

- (BOOL)application:(NSApplication *)theApplication openFile:(NSString *)filename {
    [self addIncomingFiles:@[filename]];
    return YES; // assume that everything went ok
}


- (void)application:(NSApplication *)sender openFiles:(NSArray *)filenames {
    [self addIncomingFiles:filenames];
}


- (void)setWindow:(NSWindow *)window visible:(BOOL)visible {
    window.isVisible = visible;
    if (visible) {
        [window makeKeyWindow];
    }
}

- (IBAction)showMainWinAction:(id)sender {
    [self setWindow:_mainWindow.window visible:!_mainWindow.window.visible];
}

- (IBAction)showLogWindowAction:(id)sender {
    [self setWindow:_logWindow.window visible:!_logWindow.window.visible];
}

- (IBAction)showEqualizerWindowAction:(id)sender {
    [self setWindow:_equalizerWindow.window visible:!_equalizerWindow.window.visible];
}

- (void)setMainWindowVisible:(BOOL)visible {
    [self setWindow:_mainWindow.window visibleFromAction:visible];
}

- (void)setEqualizerWindowVisible:(BOOL)visible {
    if (!visible || [self equalizerAvailable]) {
        [self setWindow:_equalizerWindow.window visibleFromAction:visible];
    }
}

// The window may be minimized while a hotkey is pressed in another window of the application
- (void)setWindow:(NSWindow *)window visibleFromAction:(BOOL)visible {
    if (!visible && window.attachedSheet != nil) {
        return; // the question would be gone with the window
    }
    if (visible && window.miniaturized) {
        [window deminiaturize:nil];
    }
    [self setWindow:window visible:visible];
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
                        // here, to have it in the same undo step
                        if (clear) {
                            deadbeef->plt_clear (plt_curr);
                        }
                        ddb_playItem_t *tail = deadbeef->plt_get_tail_item(plt_curr, PL_MAIN);
                        ddb_undo->set_action_name (_("Add Files"));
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
                NSString *newTitle = nil;
                if (files.count == 1 && deadbeef->conf_get_int("cocoaui.name_playlist_from_folder", 1)) {
                    char *title = calloc(1, 1000);
                    BOOL isDefault = NO;
                    if (!deadbeef->plt_get_title (plt_curr, title, 1000)) {
                        // The playlist got its default name in the language of that time: check the English one, too
                        const char *def = "New Playlist";
                        const char *translatedDef = _("New Playlist");
                        isDefault = !strncmp (title, def, strlen (def))
                            || !strncmp (title, translatedDef, strlen (translatedDef));
                    }
                    free (title);
                    title = NULL;

                    if (isEmpty || isDefault) {
                        newTitle = files.firstObject.lastPathComponent;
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
                        // here, to have it in the same undo step
                        if (newTitle != nil) {
                            deadbeef->plt_set_title (plt_curr, newTitle.UTF8String);
                        }
                        deadbeef->pl_save_current();
                        ddb_undo->set_action_name (_("Add Folders"));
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
                ddb_undo->set_action_name (_("Add Location"));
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
    ddb_undo->set_action_name (_("Add Apple Music Visualization Tap"));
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
    else if (_id == DB_EV_ACTIONSCHANGED) {
        dispatch_async (dispatch_get_main_queue (), ^{
            [self.mainMenu removePluginActionItems];
            [self.mainMenu addPluginActionItemsForSelectedTrack:NULL selectedCount:0 actionContext:DDB_ACTION_CTX_MAIN];
            [KeyboardShortcutManager.shared pluginActionsDidChange];
        });
    }
    else if (_id == DB_EV_DSPCHAINCHANGED) {
        // Another chain is playing now, e.g. after a preset was chosen
        dispatch_async (dispatch_get_main_queue (), ^{
            [self.equalizerWindow reloadValues];
        });
    }
    else if (_id == DB_EV_ACTIVATED) {
        // Started a second time: the main window may be hidden or minimized, and nothing else may be there to bring it back
        dispatch_async (dispatch_get_main_queue (), ^{
            [NSApp activateIgnoringOtherApps:YES];
            [self setMainWindowVisible:YES];
            // On Linux an open question would be behind the window otherwise
            [self.mainWindow.window.attachedSheet makeKeyAndOrderFront:nil];
        });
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

- (void)setNowPlayingTitle:(NSString *)title artistAlbum:(NSString *)artistAlbum {
    [self setNowPlayingTitle:title artistAlbum:artistAlbum inMenu:_dockMenu];
    [self setNowPlayingTitle:title artistAlbum:artistAlbum inMenu:self.trayMenu];

    NSMutableArray<NSString *> *lines = [NSMutableArray new];
    for (NSString *text in title ? @[title, artistAlbum] : @[]) {
        NSString *line = [text stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet];
        if (line.length != 0) {
            [lines addObject:line];
        }
    }
    self.statusItemController.trackDescription = [lines componentsJoinedByString:@"\n"];
}

- (void) clearDockNowPlaying {
    [self setNowPlayingTitle:nil artistAlbum:nil];
}

- (void) updateDockNowPlaying {
    DB_playItem_t *it = deadbeef->streamer_get_playing_track_safe ();
    if (!it) {
        [self clearDockNowPlaying];
        return;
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
    // (a text which is not valid UTF-8 gives nil)
    [self setNowPlayingTitle:@(title) ?: @"" artistAlbum:@(artistAlbum) ?: @""];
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
            if (!deadbeef->plt_add_files_begin (plt_curr, 0)) {
                int abort = 0;
                ddb_playItem_t *last = deadbeef->plt_load2 (0, plt, NULL, fname.UTF8String, &abort, NULL, NULL);
                NSString *title = nil;
                if (last != NULL && deadbeef->conf_get_int ("cocoaui.name_playlist_from_folder", 1)) {
                    // Name the playlist after the loaded file, without its extension ("Road Trip.m3u8" -> "Road Trip")
                    title = fname.lastPathComponent.stringByDeletingPathExtension;
                }
                if (!abort) {
                    dispatch_async(dispatch_get_main_queue(), ^{
                        // All changes are made together, to have them in one undo step
                        ddb_undo->set_action_name (_("Load Playlist"));
                        deadbeef->plt_clear (plt_curr);
                        deadbeef->plt_move_all_items(plt_curr, plt, NULL);
                        // the metadata of the loaded playlist (autosort settings and such) that the current one doesn't have
                        deadbeef->pl_lock ();
                        for (DB_metaInfo_t *m = deadbeef->plt_get_metadata_head (plt); m != NULL; m = m->next) {
                            deadbeef->plt_add_meta (plt_curr, m->key, m->value);
                        }
                        deadbeef->pl_unlock ();
                        if (title.length > 0) {
                            deadbeef->plt_set_title (plt_curr, title.UTF8String);
                        }
                        deadbeef->plt_save_config (plt_curr);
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
    panel.title = _(@"Save Playlist");
    panel.canCreateDirectories = YES;
    panel.extensionHidden = NO;

    NSString *extensions = @".dbpl";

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

                    extensions = [extensions stringByAppendingFormat:@", .%@", ext];
                }
            }
        }
    }

    panel.message = [NSString stringWithFormat:_(@"Supported file types: %@"), extensions];
    panel.allowedFileTypes = types;
    panel.allowsOtherFileTypes = NO;

    if ([panel runModal] == NSModalResponseOK) {
        NSString *fname = panel.URL.path;
        if (fname) {
            ddb_playlist_t *plt = deadbeef->plt_get_curr ();
            if (plt) {
                [self savePlaylist:plt toFile:fname];
                deadbeef->plt_unref (plt);
            }
        }
    }
}

- (void)savePlaylist:(ddb_playlist_t *)plt toFile:(NSString *)fname {
    if (![self confirmFormatOfFile:fname forPlaylist:plt]) {
        return;
    }
    if (deadbeef->plt_save (plt, NULL, NULL, fname.UTF8String, NULL, NULL, NULL) < 0) {
        NSAlert *alert = [NSAlert new];
        alert.alertStyle = NSAlertStyleCritical;
        alert.messageText = _(@"Failed to save the playlist");
        // A C string, as %s of NSString doesn't take UTF-8
        char text[PATH_MAX + 1000];
        snprintf (text, sizeof (text), _("Couldn't write to %s"), fname.UTF8String);
        alert.informativeText = @(text) ?: @"";
        [alert addButtonWithTitle:_(@"OK")];
        [alert runModal];
    }
}

// Counts the tracks which the m3u and pls writers skip; the condition must be the same as in plugins/m3u/m3u.c
static int
countSkippedSubtracks (ddb_playlist_t *plt) {
    int count = 0;
    deadbeef->pl_lock ();
    ddb_playItem_t *it = deadbeef->plt_get_first (plt, PL_MAIN);
    while (it) {
        if ((deadbeef->pl_get_item_flags (it) & DDB_IS_SUBTRACK) && deadbeef->pl_find_meta_int (it, ":TRACKNUM", 0)) {
            count++;
        }
        ddb_playItem_t *next = deadbeef->pl_get_next (it, PL_MAIN);
        deadbeef->pl_item_unref (it);
        it = next;
    }
    deadbeef->pl_unlock ();
    return count;
}

// The m3u and pls writers skip tracks that are part of a CUE sheet or a multi-track file; any other format stores them.
// Returns YES if saving can go ahead: nothing would be lost, or the user agreed to leave those tracks out.
- (BOOL)confirmFormatOfFile:(NSString *)fname forPlaylist:(ddb_playlist_t *)plt {
    if (![@[@"m3u", @"m3u8", @"pls"] containsObject:fname.pathExtension.lowercaseString]) {
        return YES;
    }
    int count = countSkippedSubtracks (plt);
    if (!count) {
        return YES;
    }

    NSAlert *alert = [NSAlert new];
    alert.alertStyle = NSAlertStyleWarning;
    // A C string, as %s of NSString doesn't take UTF-8
    char text[PATH_MAX + 1000];
    snprintf (text, sizeof (text), _("Some tracks can't be saved to \"%s\""), fname.lastPathComponent.UTF8String);
    alert.messageText = @(text) ?: @"";
    alert.informativeText = [NSString stringWithFormat:P_(@"%d track in this playlist comes from a CUE sheet or a file with several tracks. This playlist format can only store whole files, so the track will be left out. To keep it, save the playlist as .dbpl instead.", @"%d tracks in this playlist come from CUE sheets or files with several tracks. This playlist format can only store whole files, so the tracks will be left out. To keep them, save the playlist as .dbpl instead.", count), count];
    // Escape is set explicitly: AppKit gives it only to a button with the English title "Cancel"
    [alert addButtonWithTitle:_(@"Cancel")].keyEquivalent = @"\033";
    [alert addButtonWithTitle:_(@"Save Anyway")];
    return [alert runModal] == NSAlertSecondButtonReturn;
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
            alert.messageText = _(@"No Matching Tracks Found");
            alert.informativeText = _(@"No playlist entries matched the specified source path.");
        }
        else {
            alert.messageText = _(@"Relocation Complete");
            // Two sentences: a text can have the plural forms of one number only
            NSString *tracks = [NSString stringWithFormat:P_(@"%zu track was updated.", @"%zu tracks were updated.", result.modified_tracks), result.modified_tracks];
            NSString *playlists = [NSString stringWithFormat:P_(@"%zu playlist was changed.", @"%zu playlists were changed.", result.modified_playlists), result.modified_playlists];
            alert.informativeText = [NSString stringWithFormat:@"%@ %@", tracks, playlists];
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
#ifndef __APPLE__
    // There is no Info.plist on Linux and Windows: the panel gets the name, version and copyright from here
    options[@"ApplicationName"] = @"DeaDBeeF";
#ifdef VERSION_DETAILS
    options[@"ApplicationVersion"] = @VERSION_DETAILS;
#endif
    if (!copyright) {
        options[@"Copyright"] = [NSString stringWithFormat:@"Copyright © 2009-%@ Oleksiy Yakovenko and other contributors. All rights reserved.", yearString];
    }
    options[@"Website"] = @"https://deadbeef.sourceforge.io";
    // the credits are the Credits.rtf of the bundle, which the panel reads as attributed text (as macOS does)
#endif

    [NSApp orderFrontStandardAboutPanelWithOptions:options];
}

- (IBAction)openPrefWindow:(id)sender {
    if (!_prefWindow) {
        _prefWindow = [PreferencesWindowController new];
    }
    [_prefWindow showWindow:self];
}

- (IBAction)openDSPSettings:(id)sender {
    if (!_prefWindow) {
        _prefWindow = [PreferencesWindowController new];
    }
    [_prefWindow switchToTab:@"DSP"];
    [_prefWindow showWindow:self];
}

- (IBAction)openMedialibPrefs:(id)sender {
    if (!_prefWindow) {
        _prefWindow = [PreferencesWindowController new];
    }
    [_prefWindow switchToTab:@"Medialib"];
    [_prefWindow showWindow:self];
}

- (IBAction)openHotkeysPrefs:(id)sender {
    if (!_prefWindow) {
        _prefWindow = [PreferencesWindowController new];
    }
    [_prefWindow switchToTab:@"Hotkeys"];
    [_prefWindow showWindow:self];
}

- (IBAction)openShellExecSettings:(id)sender {
    if (!ShellExecWindowController.isAvailable) {
        return;
    }
    if (!_shellExecWindow) {
        _shellExecWindow = [ShellExecWindowController new];
    }
    [_shellExecWindow showWindow:self];
}

- (BOOL)validateMenuItem:(NSMenuItem *)menuItem {
    if (sel_isEqual (menuItem.action, @selector(openShellExecSettings:))) {
        return ShellExecWindowController.isAvailable;
    }
    if (sel_isEqual (menuItem.action, @selector(toggleStatusBarAction:))) {
        menuItem.title = self.mainWindow.statusBarController.visible ? _(@"Hide Status Bar") : _(@"Show Status Bar");
    }
    return [self respondsToSelector:menuItem.action];
}

- (NSMenu *)applicationDockMenu:(NSApplication *)sender {
    return _dockMenu;
}

- (IBAction)showHelp:(id)sender {
    if (!_helpWindow) {
        _helpWindow = [HelpWindowController new];
    }
    _helpWindow.contentURL = [NSBundle.mainBundle URLForResource:@"help-cocoa" withExtension:@"txt"];

    if (!(_helpWindow.window).visible) {
        [_helpWindow showWindow:self];
    }
}

- (IBAction)showChangelog:(id)sender {
    if (!_helpWindow) {
        _helpWindow = [HelpWindowController new];
    }
    _helpWindow.contentURL = [NSBundle.mainBundle URLForResource:@"ChangeLog" withExtension:@""];

    if (!(_helpWindow.window).visible) {
        [_helpWindow showWindow:self];
    }
}

- (IBAction)showGPL:(id)sender {
    if (!_helpWindow) {
        _helpWindow = [HelpWindowController new];
    }
    _helpWindow.contentURL = [NSBundle.mainBundle URLForResource:@"COPYING" withExtension:@"GPLv2"];

    if (!(_helpWindow.window).visible) {
        [_helpWindow showWindow:self];
    }
}

- (IBAction)showLGPL:(id)sender {
    if (!_helpWindow) {
        _helpWindow = [HelpWindowController new];
    }
    _helpWindow.contentURL = [NSBundle.mainBundle URLForResource:@"COPYING.LGPLv2" withExtension:@"1"];

    if (!(_helpWindow.window).visible) {
        [_helpWindow showWindow:self];
    }
}

- (IBAction)toggleStatusBarAction:(id)sender {
    MainStatusBarController *statusBarController = self.mainWindow.statusBarController;
    statusBarController.visible = !statusBarController.visible;
}

- (IBAction)toggleDesignModeAction:(id)sender {
    if (!self.designModeState.enabled && !deadbeef->conf_get_int("cocoaui.suppress_designmode_help", 0)) {
        NSAlert *alert = [NSAlert new];
        alert.messageText = _(@"Design Mode");
        alert.informativeText = _(@"Use the right click menu to customize UI elements. Use Splitter and Tabs elements to place multiple elements.");
        alert.showsSuppressionButton = YES;
        alert.suppressionButton.title = _(@"Do not show this message again");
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
        [self showLayoutError:error messageText:_(@"Failed to load the layout")];
        return;
    }
    if (![self.designModeState applyLayoutDictionary:layout]) {
        NSError *applyError = [NSError errorWithDomain:LayoutManagerErrorDomain code:LayoutManagerErrorInvalidFile userInfo:@{NSLocalizedDescriptionKey: _(@"The layout contains invalid widgets.")}];
        [self showLayoutError:applyError messageText:_(@"Failed to apply the layout")];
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
    panel.nameFieldStringValue = [_(@"Layout") stringByAppendingPathExtension:LayoutManager.fileExtension];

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
        [self showLayoutError:error messageText:_(@"Failed to save the layout")];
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
        self.keyboardShortcutEditorWindowController = [KeyboardShortcutEditorWindowController new];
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

    if (menu == self.windowMenu) {
        self.mainWindowToggleMenuItem.state = self.mainWindow.window.isVisible ? NSControlStateValueOn : NSControlStateValueOff;
        self.logWindowToggleMenuItem.state = self.logWindow.window.isVisible ? NSControlStateValueOn : NSControlStateValueOff;
        self.equalizerWindowToggleMenuItem.state = self.equalizerWindow.window.isVisible ? NSControlStateValueOn : NSControlStateValueOff;
        self.equalizerWindowToggleMenuItem.hidden = ![self equalizerAvailable];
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
