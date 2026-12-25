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
#import "KeyboardShortcutManager.h"
#import "KeyboardShortcutManager+ViewController.h"
#import "PluginActionMenuItem.h"

static int
_do_nothing (DB_plugin_action_t *action, ddb_action_context_t context) {
    return 0;
}

static DB_plugin_action_t _seekAction = { .name = "seek_5s_fwd", .title = "Playback/Seek 5s Forward", .flags = DB_ACTION_COMMON, .callback2 = _do_nothing };
static DB_plugin_action_t _reloadAction = { .name = "reload_metadata", .title = "Reload Metadata", .flags = DB_ACTION_MULTIPLE_TRACKS, .callback2 = _do_nothing, .next = &_seekAction };
static DB_plugin_action_t _menuAction = { .name = "cd_add", .title = "File/Add Audio CD", .flags = DB_ACTION_COMMON | DB_ACTION_ADD_MENU, .callback2 = _do_nothing };

static DB_plugin_action_t *
_get_core_actions (DB_playItem_t *it) {
    return &_reloadAction;
}

static DB_plugin_action_t *
_get_menu_actions (DB_playItem_t *it) {
    return &_menuAction;
}

static DB_plugin_t _core = { .id = "deadbeef", .name = "DeaDBeeF", .get_actions = _get_core_actions };
static DB_plugin_t _cd = { .id = "cda", .name = "Audio CD", .get_actions = _get_menu_actions };

/// Keeps the setting in memory
@interface TestShortcutManager : KeyboardShortcutManager

@property (nonatomic) NSString *setting;
@property (nonatomic) int saveCount;

@end

@implementation TestShortcutManager

- (NSString *)storedShortcuts {
    return self.setting ?: @"";
}

- (void)setStoredShortcuts:(NSString *)storedShortcuts {
    self.setting = storedShortcuts;
    self.saveCount++;
}

@end

@interface KeyboardShortcutManagerTests : XCTestCase {
    DB_plugin_t *_plugins[3];
}

@property (nonatomic) NSMenu *menu;
@property (nonatomic) NSMenuItem *playItem;
@property (nonatomic) NSMenuItem *minimizeItem;
@property (nonatomic) NSMenuItem *findNextItem;
@property (nonatomic) NSMenuItem *findPreviousItem;
@property (nonatomic) NSMenuItem *deepItem;
@property (nonatomic) NSMenu *fileMenu;
@property (nonatomic) TestShortcutManager *manager;

@end

@implementation KeyboardShortcutManagerTests

- (NSMenu *)addSubmenu:(NSString *)title toMenu:(NSMenu *)menu {
    NSMenuItem *item = [menu addItemWithTitle:title action:nil keyEquivalent:@""];
    item.submenu = [[NSMenu alloc] initWithTitle:title];
    return item.submenu;
}

- (void)setUp {
    _plugins[0] = &_core;
    _plugins[1] = &_cd;
    _plugins[2] = NULL;

    self.menu = [NSMenu new];
    self.fileMenu = [self addSubmenu:@"File" toMenu:self.menu];
    [self addPluginItem];
    NSMenu *edit = [self addSubmenu:@"Edit" toMenu:self.menu];
    NSMenu *find = [self addSubmenu:@"Find" toMenu:edit];
    self.findNextItem = [find addItemWithTitle:@"Find Next" action:NSSelectorFromString (@"performFindPanelAction:") keyEquivalent:@"g"];
    self.findNextItem.tag = 2;
    self.findPreviousItem = [find addItemWithTitle:@"Find Previous" action:NSSelectorFromString (@"performFindPanelAction:") keyEquivalent:@"G"];
    self.findPreviousItem.tag = 3;
    NSMenu *deep = [self addSubmenu:@"Deep" toMenu:find];
    self.deepItem = [deep addItemWithTitle:@"Deepest" action:NSSelectorFromString (@"deepAction:") keyEquivalent:@""];
    NSMenu *playback = [self addSubmenu:@"Playback" toMenu:self.menu];
    self.playItem = [playback addItemWithTitle:@"Play" action:NSSelectorFromString (@"playAction:") keyEquivalent:@"x"];
    self.playItem.keyEquivalentModifierMask = 0;
    NSMenu *window = [self addSubmenu:@"Window" toMenu:self.menu];
    self.minimizeItem = [window addItemWithTitle:@"Minimize" action:NSSelectorFromString (@"performMiniaturize:") keyEquivalent:@"m"];

    self.manager = [[TestShortcutManager alloc] initWithActions:[[KeyboardShortcutActions alloc] initWithPlugins:_plugins]];
}

- (void)addPluginItem {
    PluginActionMenuItem *item = [[PluginActionMenuItem alloc] initWithTitle:@"Add Audio CD" action:NSSelectorFromString (@"pluginAction:") keyEquivalent:@""];
    item.pluginAction = &_menuAction;
    [self.fileMenu addItem:item];
}

- (void)loadSetting:(NSString *)setting {
    self.manager.setting = setting;
    [self.manager updateWithMenu:self.menu];
}

- (NSArray<NSDictionary *> *)savedEntries {
    NSData *data = [self.manager.setting dataUsingEncoding:NSUTF8StringEncoding];
    NSDictionary *json = [NSJSONSerialization JSONObjectWithData:data options:0 error:nil];
    return json[@"shortcuts"];
}

- (KeyboardShortcutViewItem *)viewItemWithPath:(NSString *)path {
    for (KeyboardShortcutViewItem *group in [self.manager createViewItems].children) {
        for (KeyboardShortcutViewItem *item in group.children) {
            if ([item.pathText isEqualToString:path]) {
                return item;
            }
        }
    }
    return nil;
}

- (KeyboardShortcutAction *)actionToAdd:(NSString *)name {
    for (KeyboardShortcutActionGroup *group in [self.manager actionsToAdd]) {
        for (KeyboardShortcutAction *action in group.actions) {
            if ([action.name isEqualToString:name]) {
                return action;
            }
        }
    }
    return nil;
}

- (void)setKey:(NSString *)key modifiers:(NSEventModifierFlags)modifiers ofPath:(NSString *)path {
    [self.manager updateShortcut:[self viewItemWithPath:path].shortcut keyCharacter:key modifiers:modifiers];
}

#pragma mark - Loading and saving

- (void)test_load_oldSetting_changesTheMenuItems {
    [self loadSetting:@"{\"shortcuts\":[{\"mac_action\":\"playAction:\",\"character\":\"p\",\"modifiers\":[\"super\",\"shift\"]}]}"];
    XCTAssertEqualObjects(self.playItem.keyEquivalent, @"p");
    XCTAssertEqual(self.playItem.keyEquivalentModifierMask, NSEventModifierFlagCommand | NSEventModifierFlagShift);
    XCTAssertEqualObjects(self.minimizeItem.keyEquivalent, @"m");
}

- (void)test_load_doesNotSave {
    [self loadSetting:@"{\"shortcuts\":[{\"mac_action\":\"playAction:\",\"character\":\"p\"},{\"action\":\"seek_5s_fwd\",\"context\":\"main\",\"character\":\"f\"}]}"];
    XCTAssertEqual(self.manager.saveCount, 0);
}

- (void)test_load_emptyOrBroken_keepsTheDefaults {
    for (NSString *setting in @[@"", @"{", @"[]", @"{\"shortcuts\":5}"]) {
        [self loadSetting:setting];
        XCTAssertEqualObjects(self.playItem.keyEquivalent, @"x");
        XCTAssertEqual([self.manager createViewItems].children.count, 4u);
    }
}

- (void)test_change_savesOnce {
    [self loadSetting:@""];
    [self setKey:@"p" modifiers:NSEventModifierFlagCommand ofPath:@"Playback ▸ Play"];
    XCTAssertEqual(self.manager.saveCount, 1);
    NSArray *expected = @[@{ @"mac_action": @"playAction:", @"character": @"p", @"modifiers": @[@"super"] }];
    XCTAssertEqualObjects([self savedEntries], expected);
}

- (void)test_addedAction_isSavedWithContextAndLoaded {
    [self loadSetting:@""];
    NSString *identifier = [self.manager addAction:[self actionToAdd:@"reload_metadata"] context:DDB_ACTION_CTX_NOWPLAYING];
    [self setKey:@"r" modifiers:NSEventModifierFlagCommand | NSEventModifierFlagOption ofPath:@"Reload Metadata"];
    NSArray *expected = @[@{
        @"action": @"reload_metadata",
        @"context": @"nowplaying",
        @"title": @"Reload Metadata",
        @"character": @"r",
        @"modifiers": @[@"option", @"super"],
    }];
    XCTAssertEqualObjects([self savedEntries], expected);

    [self loadSetting:self.manager.setting];
    KeyboardShortcutViewItem *item = [self viewItemWithPath:@"Reload Metadata"];
    XCTAssertEqualObjects(item.identifier, identifier);
    XCTAssertEqualObjects(item.detailText, @"Playing track");
    XCTAssertTrue(item.isAddedAction);
    XCTAssertFalse(item.isMissing);
    XCTAssertFalse(ddb_keyboard_shortcut_is_modified (item.shortcut));
    XCTAssertEqual([self.manager addedActionForKeyEquivalent:@"r" modifierMask:NSEventModifierFlagCommand | NSEventModifierFlagOption], item.shortcut);
}

- (void)test_addedActionWithoutKey_isKept {
    [self loadSetting:@""];
    [self.manager addAction:[self actionToAdd:@"seek_5s_fwd"] context:DDB_ACTION_CTX_MAIN];
    [self loadSetting:self.manager.setting];
    XCTAssertNotNil([self viewItemWithPath:@"Seek 5s Forward"]);
}

- (void)test_unknownEntries_areWrittenBack {
    NSArray *unknown = @[
        @{ @"mac_action": @"noSuchAction:", @"character": @"q" },
        @{ @"action": @"seek_5s_fwd", @"context": @"future", @"character": @"f" },
        @{ @"action": @"seek_5s_fwd", @"context": @"main", @"character": @"f", @"modifiers": @[@"hyper"] },
        @{ @"future": @{ @"a": @1 } },
        @7,
    ];
    NSData *data = [NSJSONSerialization dataWithJSONObject:@{ @"shortcuts": unknown } options:0 error:nil];
    [self loadSetting:[[NSString alloc] initWithData:data encoding:NSUTF8StringEncoding]];
    XCTAssertEqual([self.manager createViewItems].children.count, 4u); // no "Other Actions"

    [self setKey:@"p" modifiers:0 ofPath:@"Playback ▸ Play"];
    NSArray *entries = [self savedEntries];
    XCTAssertEqual(entries.count, unknown.count + 1);
    XCTAssertEqualObjects([entries subarrayWithRange:NSMakeRange (1, unknown.count)], unknown);
}

- (void)test_missingAction_keepsItsRowAndShortcut {
    [self loadSetting:@"{\"shortcuts\":[{\"action\":\"gone\",\"context\":\"selection\",\"title\":\"Tools/Gone Action\",\"character\":\"k\",\"modifiers\":[\"super\"]}]}"];
    KeyboardShortcutViewItem *item = [self viewItemWithPath:@"Gone Action"];
    XCTAssertTrue(item.isMissing);
    [self setKey:@"p" modifiers:0 ofPath:@"Playback ▸ Play"];
    XCTAssertEqualObjects([self savedEntries][1][@"character"], @"k");
    XCTAssertEqualObjects([self savedEntries][1][@"title"], @"Tools/Gone Action");
}

- (void)test_itemsWithTheSameSelector_areToldApart {
    [self loadSetting:@""];
    [self setKey:@"n" modifiers:NSEventModifierFlagCommand ofPath:@"Edit ▸ Find ▸ Find Next"];
    XCTAssertEqualObjects(self.findNextItem.keyEquivalent, @"n");
    XCTAssertEqualObjects(self.findPreviousItem.keyEquivalent, @"G");

    self.findNextItem.keyEquivalent = @"g";
    [self loadSetting:self.manager.setting];
    XCTAssertEqualObjects(self.findNextItem.keyEquivalent, @"n");
    XCTAssertEqualObjects(self.findPreviousItem.keyEquivalent, @"G");
}

- (void)test_viewItems_ofDeepSubmenus_haveTheirPath {
    [self loadSetting:@""];
    XCTAssertEqualObjects([self viewItemWithPath:@"Edit ▸ Find ▸ Deep ▸ Deepest"].displayText, @"Find ▸ Deep ▸ Deepest");
}

#pragma mark - Items of plugins in the menu

- (void)test_pluginMenuItem_keepsItsShortcutWhenActionsChange {
    [self loadSetting:@""];
    [self setKey:@"d" modifiers:NSEventModifierFlagCommand ofPath:@"File ▸ Add Audio CD"];
    XCTAssertEqualObjects([self savedEntries][0][@"action"], @"cd_add");

    [self.fileMenu removeAllItems];
    [self addPluginItem];
    [self.manager pluginActionsDidChange];
    XCTAssertEqualObjects(self.fileMenu.itemArray[0].keyEquivalent, @"d");
    XCTAssertEqual(self.manager.saveCount, 1);
}

- (void)test_actionsChange_keepsTheOtherShortcuts {
    [self loadSetting:@""];
    [self setKey:@"p" modifiers:0 ofPath:@"Playback ▸ Play"];
    [self.manager addAction:[self actionToAdd:@"seek_5s_fwd"] context:DDB_ACTION_CTX_MAIN];
    __block int notifications = 0;
    id observer = [NSNotificationCenter.defaultCenter addObserverForName:KeyboardShortcutManagerDidChangeNotification object:self.manager queue:nil usingBlock:^(NSNotification *notification) {
        notifications++;
    }];

    _plugins[0] = &_cd; // the plugin with the added action goes
    _plugins[1] = NULL;
    [self.menu addItemWithTitle:@"Of the system" action:NSSelectorFromString (@"systemAction:") keyEquivalent:@""];
    [self.manager pluginActionsDidChange];
    [NSNotificationCenter.defaultCenter removeObserver:observer];

    XCTAssertEqual(notifications, 1);
    XCTAssertTrue([self viewItemWithPath:@"Seek 5s Forward"].isMissing);
    XCTAssertEqualObjects(self.playItem.keyEquivalent, @"p");
    [self.manager resetAllShortcutsToDefaults];
    XCTAssertEqualObjects(self.playItem.keyEquivalent, @"x"); // not what it had when the menu was read again
}

#pragma mark - Lookup and conflicts

- (void)test_lookup_menuItemWins {
    [self loadSetting:@""];
    [self.manager addAction:[self actionToAdd:@"seek_5s_fwd"] context:DDB_ACTION_CTX_MAIN];
    [self setKey:@"m" modifiers:NSEventModifierFlagCommand ofPath:@"Seek 5s Forward"];
    XCTAssertTrue([self.manager addedActionForKeyEquivalent:@"m" modifierMask:NSEventModifierFlagCommand] == NULL);
    [self setKey:@"" modifiers:0 ofPath:@"Window ▸ Minimize"];
    XCTAssertTrue([self.manager addedActionForKeyEquivalent:@"m" modifierMask:NSEventModifierFlagCommand] != NULL);
    XCTAssertTrue([self.manager addedActionForKeyEquivalent:@"m" modifierMask:0] == NULL);
}

- (void)test_lookup_functionKey_ignoresTheFlagOfTheKeyboard {
    [self loadSetting:@""];
    [self.manager addAction:[self actionToAdd:@"seek_5s_fwd"] context:DDB_ACTION_CTX_MAIN];
    NSString *right = [NSString stringWithFormat:@"%C", (unichar)NSRightArrowFunctionKey];
    [self setKey:right modifiers:NSEventModifierFlagFunction | NSEventModifierFlagNumericPad ofPath:@"Seek 5s Forward"];
    XCTAssertTrue([self.manager addedActionForKeyEquivalent:right modifierMask:0] != NULL);
    XCTAssertTrue([self.manager addedActionForKeyEquivalent:right modifierMask:NSEventModifierFlagShift] == NULL);
}

- (void)test_conflicts_areFoundBothWays {
    [self loadSetting:@""];
    [self.manager addAction:[self actionToAdd:@"seek_5s_fwd"] context:DDB_ACTION_CTX_MAIN];
    ddb_keyboard_shortcut_t *seek = [self viewItemWithPath:@"Seek 5s Forward"].shortcut;
    ddb_keyboard_shortcut_t *minimize = [self viewItemWithPath:@"Window ▸ Minimize"].shortcut;
    XCTAssertEqual([self.manager shortcutsInConflictWithShortcut:seek].count, 0u);

    [self.manager updateShortcut:seek keyCharacter:@"m" modifiers:NSEventModifierFlagCommand];
    XCTAssertEqualObjects([self.manager shortcutsInConflictWithShortcut:seek], @[[NSValue valueWithPointer:minimize]]);
    XCTAssertEqualObjects([self.manager shortcutsInConflictWithShortcut:minimize], @[[NSValue valueWithPointer:seek]]);

    [self.manager updateShortcut:seek keyCharacter:@"k" modifiers:NSEventModifierFlagCommand];
    XCTAssertEqual([self.manager shortcutsInConflictWithShortcut:minimize].count, 0u);
}

#pragma mark - Adding, removing, resetting

- (void)test_actionsToAdd_leaveOutTheMenuAndTheAdded {
    [self loadSetting:@""];
    XCTAssertNil([self actionToAdd:@"cd_add"]);
    XCTAssertEqual([self actionToAdd:@"reload_metadata"].contexts.count, 3u);
    [self.manager addAction:[self actionToAdd:@"reload_metadata"] context:DDB_ACTION_CTX_SELECTION];
    [self.manager addAction:[self actionToAdd:@"reload_metadata"] context:DDB_ACTION_CTX_NOWPLAYING];
    XCTAssertEqualObjects([self actionToAdd:@"reload_metadata"].contexts, @[@(DDB_ACTION_CTX_PLAYLIST)]);
    XCTAssertEqual([self.manager createViewItems].children[0].children.count, 2u);
    XCTAssertEqualObjects([self.manager createViewItems].children[0].displayText, @"Other Actions");
}

- (void)test_remove_removesTheRowAndTheEntry {
    [self loadSetting:@""];
    [self.manager addAction:[self actionToAdd:@"seek_5s_fwd"] context:DDB_ACTION_CTX_MAIN];
    [self setKey:@"k" modifiers:0 ofPath:@"Seek 5s Forward"];
    [self.manager removeAddedAction:[self viewItemWithPath:@"Seek 5s Forward"].shortcut];
    XCTAssertNil([self viewItemWithPath:@"Seek 5s Forward"]);
    XCTAssertEqual([self savedEntries].count, 0u);
    XCTAssertTrue([self.manager addedActionForKeyEquivalent:@"k" modifierMask:0] == NULL);
}

- (void)test_reset_restoresTheMenuAndRemovesTheAdded {
    [self loadSetting:@"{\"shortcuts\":[{\"mac_action\":\"playAction:\",\"character\":\"p\"},{\"action\":\"seek_5s_fwd\",\"context\":\"main\",\"character\":\"f\"}]}"];
    XCTAssertEqualObjects(self.playItem.keyEquivalent, @"p");
    [self.manager resetAllShortcutsToDefaults];
    XCTAssertEqualObjects(self.playItem.keyEquivalent, @"x");
    XCTAssertEqual(self.playItem.keyEquivalentModifierMask, 0u);
    XCTAssertNil([self viewItemWithPath:@"Seek 5s Forward"]);
    XCTAssertEqual([self savedEntries].count, 0u);
    XCTAssertTrue([self.manager addedActionForKeyEquivalent:@"f" modifierMask:0] == NULL);
    XCTAssertNotNil([self actionToAdd:@"seek_5s_fwd"]);
}

@end
