/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2015 Oleksiy Yakovenko and other contributors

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

#import "AppearancePreferencesViewController.h"
#import "DdbShared.h"
#import "DspPreferencesViewController.h"
#import "GuiPreferencesWindowController.h"
#import "Localization.h"
#import "NetworkPreferencesViewController.h"
#import "PlaybackPreferencesViewController.h"
#import "PluginsPreferencesViewController.h"
#import "PreferencesPageView.h"
#import "PreferencesWindowController.h"
#import "SoundPreferencesViewController.h"
#import "MediaLibraryPreferencesViewController.h"
#import "KeyboardShortcutManager.h"
#import "KeyboardShortcutManager+ViewController.h"
#import "KeyboardShortcutEditorViewController.h"

@interface PreferencesWindowController () <NSToolbarDelegate>

@property (unsafe_unretained) IBOutlet NSToolbar *toolbar;

@property (strong) IBOutlet DspPreferencesViewController *dspViewController;
@property (strong) IBOutlet GuiPreferencesWindowController *guiViewController;
@property (strong) IBOutlet SoundPreferencesViewController *soundViewController;
@property (strong) IBOutlet PlaybackPreferencesViewController *playbackViewController;
@property (strong) IBOutlet NetworkPreferencesViewController *networkViewController;
@property (strong) IBOutlet PluginsPreferencesViewController *pluginsViewController;
@property (strong) IBOutlet MediaLibraryPreferencesViewController *mediaLibraryPreferencesViewController;
@property (strong) IBOutlet KeyboardShortcutEditorViewController *keyboardShortcutsPreferencesViewController;
@property (weak) IBOutlet NSView *appearancePaneContainerView;

@property (nonatomic) AppearancePreferencesViewController *appearancePreferencesViewController;

@property (nonatomic) NSString *initialTabIdentifier;


@end

@implementation PreferencesWindowController

- (instancetype)init {
    return [super initWithWindow:nil];
}

- (NSNibName)windowNibName {
    return @"";
}

- (void)loadWindow {
    NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect(410, 584, 520, 172)
                                                   styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable
                                                     backing:NSBackingStoreBuffered
                                                       defer:YES];
    window.identifier = @"Preferences";
    window.title = _(@"Settings");
    window.releasedWhenClosed = NO;
    DdbOpenWindowCentered (window);

    self.soundViewController = [SoundPreferencesViewController new];
    self.playbackViewController = [PlaybackPreferencesViewController new];
    self.dspViewController = [DspPreferencesViewController new];
    self.guiViewController = [GuiPreferencesWindowController new];
    self.mediaLibraryPreferencesViewController = [MediaLibraryPreferencesViewController new];
    self.networkViewController = [NetworkPreferencesViewController new];
    self.keyboardShortcutsPreferencesViewController = [KeyboardShortcutEditorViewController new];
    self.pluginsViewController = [PluginsPreferencesViewController new];

    (void)self.guiViewController.view;
    self.appearancePaneContainerView = self.guiViewController.appearancePaneContainerView;

    NSToolbar *toolbar = [[NSToolbar alloc] initWithIdentifier:@"PreferencesToolbar"];
    toolbar.delegate = self;
    toolbar.allowsUserCustomization = NO;
    toolbar.autosavesConfiguration = NO;
    toolbar.showsBaselineSeparator = NO;
    toolbar.displayMode = NSToolbarDisplayModeIconAndLabel;
    toolbar.sizeMode = NSToolbarSizeModeRegular;
    window.toolbar = toolbar;
    self.toolbar = toolbar;

    self.window = window;
}

- (void)windowDidLoad {
    [super windowDidLoad];

    // This doesn't work reliably when set in XIB
#if defined(__MAC_OS_X_VERSION_MAX_ALLOWED) && __MAC_OS_X_VERSION_MAX_ALLOWED >= 101600
    if (@available(macOS 10.16, *)) {
        self.window.toolbarStyle = NSWindowToolbarStylePreference;
    }
#endif

    _toolbar.delegate = self;
    _toolbar.selectedItemIdentifier = @"Sound";

    (void)self.mediaLibraryPreferencesViewController.view;
    BOOL enableMedialib = self.mediaLibraryPreferencesViewController.isAvailable;

    if (!enableMedialib) {
        [self.toolbar removeItemAtIndex:4];
    }

    (void)self.keyboardShortcutsPreferencesViewController.view;
    self.keyboardShortcutsPreferencesViewController.model = KeyboardShortcutManager.shared;
    KeyboardShortcutViewItem *viewItem = [KeyboardShortcutManager.shared createViewItems];
    [self.keyboardShortcutsPreferencesViewController updateWithViewItem:viewItem];

    self.appearancePreferencesViewController = [AppearancePreferencesViewController new];
    [self.appearancePaneContainerView addSubview:self.appearancePreferencesViewController.view];

    [self.appearancePreferencesViewController.view.leadingAnchor constraintEqualToAnchor:self.appearancePaneContainerView.leadingAnchor].active = YES;
    [self.appearancePreferencesViewController.view.trailingAnchor constraintEqualToAnchor:self.appearancePaneContainerView.trailingAnchor].active = YES;
    [self.appearancePreferencesViewController.view.topAnchor constraintEqualToAnchor:self.appearancePaneContainerView.topAnchor].active = YES;
    [self.appearancePreferencesViewController.view.bottomAnchor constraintEqualToAnchor:self.appearancePaneContainerView.bottomAnchor].active = YES;

    if (self.initialTabIdentifier) {
        NSString *tabId = self.initialTabIdentifier;
        self.initialTabIdentifier = nil;
        _toolbar.selectedItemIdentifier = tabId;
        [self switchToView:[self viewForTabIdentifier:tabId]];
    }
    else {
        [self switchToView:self.soundViewController.view];
    }
}

- (NSArray<NSToolbarItemIdentifier> *)toolbarAllowedItemIdentifiers:(NSToolbar *)toolbar {
    return @[
        @"Sound",
        @"Playback",
        @"DSP",
        @"GUI",
        @"Medialib",
        @"Network",
        @"Hotkeys",
        @"Plugins",
    ];
}

- (NSArray<NSToolbarItemIdentifier> *)toolbarDefaultItemIdentifiers:(NSToolbar *)toolbar {
    return [self toolbarAllowedItemIdentifiers:toolbar];
}

- (NSArray<NSToolbarItemIdentifier> *)toolbarSelectableItemIdentifiers:(NSToolbar *)toolbar {
    return [self toolbarAllowedItemIdentifiers:toolbar];
}

static NSImage *
toolbarIcon(NSString *name, NSSize targetSize) {
    NSImage *source = [NSImage imageNamed:name];
    if (!source) {
        return nil;
    }
    NSSize canvasSize = NSMakeSize(32, 32);
    NSImage *result = [NSImage imageWithSize:canvasSize flipped:NO drawingHandler:^BOOL(NSRect dstRect) {
        NSSize srcSize = source.size;
        if (srcSize.width <= 0 || srcSize.height <= 0) {
            return NO;
        }
        CGFloat scale = MIN(targetSize.width / srcSize.width, targetSize.height / srcSize.height);
        CGFloat w = srcSize.width * scale;
        CGFloat h = srcSize.height * scale;
        NSRect drawRect = NSMakeRect((canvasSize.width - w) * 0.5, (canvasSize.height - h) * 0.5, w, h);
        [source drawInRect:drawRect fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1.0];
        return YES;
    }];
    result.template = YES;
    return result;
}

- (NSToolbarItem *)toolbar:(NSToolbar *)toolbar itemForItemIdentifier:(NSToolbarItemIdentifier)itemIdentifier willBeInsertedIntoToolbar:(BOOL)flag {
    NSToolbarItem *item = [[NSToolbarItem alloc] initWithItemIdentifier:itemIdentifier];
    item.target = self;

    if ([itemIdentifier isEqualToString:@"Sound"]) {
        item.label = _(@"Sound");
        item.paletteLabel = _(@"Sound");
        item.image = toolbarIcon(@"iconSoundTemplate", NSMakeSize(17, 22));
        item.action = @selector(soundAction:);
    }
    else if ([itemIdentifier isEqualToString:@"Playback"]) {
        item.label = _(@"Playback");
        item.paletteLabel = _(@"Playback");
        item.image = toolbarIcon(@"iconPlaybackTemplate", NSMakeSize(22, 22));
        item.action = @selector(playbackAction:);
    }
    else if ([itemIdentifier isEqualToString:@"DSP"]) {
        item.label = _(@"DSP");
        item.paletteLabel = _(@"DSP");
        item.image = toolbarIcon(@"iconDSPTemplate", NSMakeSize(22, 22));
        item.action = @selector(dspAction:);
    }
    else if ([itemIdentifier isEqualToString:@"GUI"]) {
        item.label = _(@"GUI/Misc");
        item.paletteLabel = _(@"GUI/Misc");
        item.image = toolbarIcon(@"iconGUISettingsTemplate", NSMakeSize(22, 22));
        item.action = @selector(guiAction:);
    }
    else if ([itemIdentifier isEqualToString:@"Medialib"]) {
        item.label = _(@"Media Library");
        item.paletteLabel = _(@"Media Library");
        item.image = toolbarIcon(@"iconLibraryTemplate", NSMakeSize(22, 22));
        item.action = @selector(medialibAction:);
    }
    else if ([itemIdentifier isEqualToString:@"Network"]) {
        item.label = _(@"Network");
        item.paletteLabel = _(@"Network");
        item.image = toolbarIcon(@"iconNetworkTemplate", NSMakeSize(22, 22));
        item.action = @selector(networkAction:);
    }
    else if ([itemIdentifier isEqualToString:@"Hotkeys"]) {
        item.label = _(@"Hotkeys");
        item.paletteLabel = _(@"Hotkeys");
        item.image = toolbarIcon(@"btnKeyboardTemplate", NSMakeSize(22, 22));
        item.action = @selector(hotkeysAction:);
    }
    else if ([itemIdentifier isEqualToString:@"Plugins"]) {
        item.label = _(@"Plugins");
        item.paletteLabel = _(@"Plugins");
        item.image = toolbarIcon(@"iconPluginsTemplate", NSMakeSize(22, 22));
        item.action = @selector(pluginsAction:);
    }

    return item;
}

- (NSView *)viewForTabIdentifier:(NSString *)identifier {
    if ([identifier isEqualToString:@"Sound"]) {
        return self.soundViewController.view;
    }
    else if ([identifier isEqualToString:@"Playback"]) {
        return self.playbackViewController.view;
    }
    else if ([identifier isEqualToString:@"DSP"]) {
        return self.dspViewController.view;
    }
    else if ([identifier isEqualToString:@"GUI"]) {
        return self.guiViewController.view;
    }
    else if ([identifier isEqualToString:@"Medialib"]) {
        return self.mediaLibraryPreferencesViewController.view;
    }
    else if ([identifier isEqualToString:@"Network"]) {
        return self.networkViewController.view;
    }
    else if ([identifier isEqualToString:@"Hotkeys"]) {
        return self.keyboardShortcutsPreferencesViewController.view;
    }
    else if ([identifier isEqualToString:@"Plugins"]) {
        return self.pluginsViewController.view;
    }
    return self.soundViewController.view;
}

- (void)switchToView:(NSView *)view {
    self.window.contentView = nil;

    if ([view isKindOfClass:PreferencesPageView.class]) {
        // The height of the page depends on its texts and on its width, which is that of the toolbar if that is wider
        [(PreferencesPageView *)view sizeToFitWidth:[self.window frameRectForContentRect:view.frame].size.width];
    }

    NSRect oldFrame = (self.window).frame;
    NSRect rc = [self.window frameRectForContentRect:view.frame];
    rc.origin.x = oldFrame.origin.x;
    rc.origin.y = oldFrame.origin.y + oldFrame.size.height - rc.size.height;
    self.window.contentView = view;
    [self.window setFrame:rc display:YES animate:YES];
}

- (IBAction)soundAction:(id)sender {
    [self switchToView:self.soundViewController.view];
}

- (IBAction)playbackAction:(id)sender {
    [self switchToView:self.playbackViewController.view];
}

- (IBAction)dspAction:(id)sender {
    [self switchToView:self.dspViewController.view];
}

- (IBAction)guiAction:(id)sender {
    [self switchToView:self.guiViewController.view];
}

- (IBAction)networkAction:(id)sender {
    [self switchToView:self.networkViewController.view];
}

- (IBAction)pluginsAction:(id)sender {
    [self switchToView:self.pluginsViewController.view];
}

- (IBAction)medialibAction:(id)sender {
    [self switchToView:self.mediaLibraryPreferencesViewController.view];
}

- (IBAction)hotkeysAction:(id)sender {
    [self switchToView:self.keyboardShortcutsPreferencesViewController.view];
}

- (void)outputDeviceChanged {
    [self.soundViewController outputDeviceChanged];
}

- (void)switchToTab:(NSString *)identifier {
    if (!self.isWindowLoaded) {
        self.initialTabIdentifier = identifier;
    }
    else {
        _toolbar.selectedItemIdentifier = identifier;
        [self switchToView:[self viewForTabIdentifier:identifier]];
    }
}

- (void)cancel:(id)sender {
    [self.window close];
}

- (void)cleanup {
    [self.mediaLibraryPreferencesViewController disconnect];
}

@end
