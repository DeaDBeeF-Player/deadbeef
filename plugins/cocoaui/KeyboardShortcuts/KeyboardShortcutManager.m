/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2024 Oleksiy Yakovenko and other contributors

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

#import <deadbeef/deadbeef.h>
#import "DdbPlatformKeys.h"
#import "KeyboardShortcutConverter.h"
#import "KeyboardShortcutManager.h"
#import "KeyboardShortcutManager+ViewController.h"
#import "KeyboardShortcutViewItem.h"
#import "Localization.h"
#import "PluginActionMenuItem.h"
#import "keyboard_shortcuts.h"
#import "keyboard_shortcut_serializer.h"

extern DB_functions_t *deadbeef;

NSString *const KeyboardShortcutManagerDidChangeNotification = @"KeyboardShortcutManagerDidChange";

static NSString *const kPathSeparator = @" ▸ ";

/// The shortcut which a menu item has in the program
@interface KeyboardShortcutDefault : NSObject

@property (nonatomic) NSString *keyCharacter;
@property (nonatomic) ddb_keyboard_shortcut_modifiers_t modifiers;

@end

@implementation KeyboardShortcutDefault

@end

@interface KeyboardShortcutManager()

@property (nonatomic) NSMenu *menu;
@property (nonatomic, readwrite) KeyboardShortcutActions *actions;

@property (nonatomic) ddb_keyboard_shortcut_t *menuRoot;
@property (nonatomic) ddb_keyboard_shortcut_t *addedRoot;

/// The menu items, by the pointer to the shortcut
@property (nonatomic) NSMutableDictionary<NSValue *, NSMenuItem *> *menuItems;

/// The menu items of the program. The system and the program itself add others later, such as the names of the windows.
@property (nonatomic) NSMapTable<NSMenuItem *, KeyboardShortcutDefault *> *defaults;

/// The pointers to the shortcuts which have the same keys. nil after a change.
@property (nonatomic) NSDictionary<NSString *, NSArray<NSValue *> *> *shortcutsByIdentity;

@end

@implementation KeyboardShortcutManager

+ (KeyboardShortcutManager *)shared {
    static KeyboardShortcutManager *instance;
    if (instance == nil) {
        instance = [KeyboardShortcutManager new];
    }
    return instance;
}

- (instancetype)init {
    return [self initWithActions:[KeyboardShortcutActions new]];
}

- (instancetype)initWithActions:(KeyboardShortcutActions *)actions {
    self = [super init];
    if (self != nil) {
        _actions = actions;
        _menuRoot = ddb_keyboard_shortcut_alloc ();
        _addedRoot = ddb_keyboard_shortcut_alloc ();
        _menuItems = [NSMutableDictionary new];
        _defaults = [NSMapTable weakToStrongObjectsMapTable];
    }
    return self;
}

- (void)dealloc {
    ddb_keyboard_shortcut_free (_menuRoot);
    ddb_keyboard_shortcut_free (_addedRoot);
}

#pragma mark - The setting

- (NSString *)storedShortcuts {
    deadbeef->conf_lock ();
    NSString *result = @(deadbeef->conf_get_str_fast ("cocoaui.shortcuts", ""));
    deadbeef->conf_unlock ();
    return result ?: @"";
}

- (void)setStoredShortcuts:(NSString *)storedShortcuts {
    deadbeef->conf_set_str ("cocoaui.shortcuts", storedShortcuts.UTF8String);
    deadbeef->conf_save ();
}

- (NSString *)serializedShortcuts {
    char *json = ddb_keyboard_shortcuts_save (self.menuRoot, self.addedRoot);
    NSString *result = @(json ?: "");
    free (json);
    return result ?: @"";
}

#pragma mark - The menu

- (void)updateWithMenu:(nonnull NSMenu *)menu {
    self.menu = menu;
    self.defaults = [NSMapTable weakToStrongObjectsMapTable];
    [self rememberDefaultsOfMenuItems:menu.itemArray];
    [self loadShortcuts:self.storedShortcuts];
}

- (void)pluginActionsDidChange {
    if (self.menu == nil) {
        return;
    }
    [self loadShortcuts:self.serializedShortcuts];
}

- (void)loadShortcuts:(NSString *)json {
    ddb_keyboard_shortcut_remove_children (self.menuRoot);
    ddb_keyboard_shortcut_remove_children (self.addedRoot);
    [self.menuItems removeAllObjects];

    [self readShortcutsFromMenuItems:self.menu.itemArray parent:self.menuRoot];
    if (json.length != 0) {
        ddb_keyboard_shortcuts_load (self.menuRoot, self.addedRoot, json.UTF8String);
    }

    // The title is stored to have it when the plugin is missing
    ddb_keyboard_shortcut_t *added = ddb_keyboard_shortcut_get_children (self.addedRoot);
    for (; added != NULL; added = ddb_keyboard_shortcut_get_next (added)) {
        const char *action = ddb_keyboard_shortcut_get_action (added);
        NSString *title = action != NULL ? [self.actions titleOfActionWithName:@(action)] : nil;
        if (title != nil) {
            ddb_keyboard_shortcut_set_title (added, title.UTF8String);
        }
    }

    ddb_keyboard_shortcut_for_each_recursive (self.menuRoot, ^(ddb_keyboard_shortcut_t *shortcut) {
        if (ddb_keyboard_shortcut_is_modified (shortcut)) {
            [self applyShortcut:shortcut];
        }
    });
    [self shortcutsDidChange];
}

- (void)shortcutsDidChange {
    self.shortcutsByIdentity = nil;
    [NSNotificationCenter.defaultCenter postNotificationName:KeyboardShortcutManagerDidChangeNotification object:self];
}

- (void)rememberDefaultsOfMenuItems:(NSArray<NSMenuItem *> *)items {
    for (NSMenuItem *item in items) {
        // menu items can make use of uppercase letters to signify shift key
        NSEventModifierFlags keyModifiers = DdbMacModifiersFromPhysicalModifiers (item.keyEquivalentModifierMask);
        NSString *keyCharacter = item.keyEquivalent ?: @"";
        if (keyCharacter.length != 0) {
            unichar uc = [keyCharacter characterAtIndex:0];
            if (uc < 0x80 && isupper(uc)) { // (isupper takes no larger values, such as the function keys have)
                keyCharacter = keyCharacter.lowercaseString;
                keyModifiers |= NSEventModifierFlagShift;
            }
        }

        KeyboardShortcutDefault *value = [KeyboardShortcutDefault new];
        value.keyCharacter = keyCharacter;
        value.modifiers = [KeyboardShortcutConverter.shared ddbModifiersFromAppKitModifiers:keyModifiers];
        [self.defaults setObject:value forKey:item];

        [self rememberDefaultsOfMenuItems:item.submenu.itemArray];
    }
}

- (void)readShortcutsFromMenuItems:(NSArray<NSMenuItem *> *)items parent:(ddb_keyboard_shortcut_t *)parent {
    for (NSMenuItem *item in items) {
        BOOL isPluginItem = [item isKindOfClass:PluginActionMenuItem.class];
        KeyboardShortcutDefault *defaultShortcut = [self.defaults objectForKey:item];
        if (defaultShortcut == nil && !isPluginItem) {
            continue;
        }
        if (item.action == nil && item.submenu == nil) {
            continue;
        }

        const char *pluginActionName = NULL;
        if (isPluginItem && item.submenu == nil) {
            DB_plugin_action_t *pluginAction = ((PluginActionMenuItem *)item).pluginAction;
            pluginActionName = pluginAction != NULL ? pluginAction->name : NULL;
            if (pluginActionName == NULL) {
                continue; // there is nothing to know it by
            }
        }

        ddb_keyboard_shortcut_t *shortcut = ddb_keyboard_shortcut_append (parent);
        ddb_keyboard_shortcut_set_title (shortcut, item.title.UTF8String);

        if (item.submenu != nil) {
            [self readShortcutsFromMenuItems:item.submenu.itemArray parent:shortcut];
            continue;
        }

        ddb_keyboard_shortcut_set_mac_action (shortcut, NSStringFromSelector (item.action).UTF8String);
        ddb_keyboard_shortcut_set_mac_tag (shortcut, (int)item.tag);
        ddb_keyboard_shortcut_set_action (shortcut, pluginActionName);
        // (the items of plugins have no default shortcut)
        ddb_keyboard_shortcut_set_default_key_character (shortcut, defaultShortcut.keyCharacter.UTF8String ?: "");
        ddb_keyboard_shortcut_set_default_key_modifiers (shortcut, defaultShortcut.modifiers);
        ddb_keyboard_shortcut_reset_to_default (shortcut);

        self.menuItems[[NSValue valueWithPointer:shortcut]] = item;
    }
}

- (void)applyShortcut:(nonnull ddb_keyboard_shortcut_t *)shortcut {
    NSMenuItem *menuItem = self.menuItems[[NSValue valueWithPointer:shortcut]];
    menuItem.keyEquivalent = [KeyboardShortcutConverter.shared menuItemKeyEquivalentFromKeyEquivalent:[self keyEquivalentOfShortcut:shortcut]];
    menuItem.keyEquivalentModifierMask = DdbPhysicalModifiersFromMacModifiers ([self modifierMaskOfShortcut:shortcut]);
}

#pragma mark - Lookup

- (NSString *)keyEquivalentOfShortcut:(nonnull ddb_keyboard_shortcut_t *)shortcut {
    return @(ddb_keyboard_shortcut_get_key_character (shortcut) ?: "") ?: @"";
}

- (NSEventModifierFlags)modifierMaskOfShortcut:(nonnull ddb_keyboard_shortcut_t *)shortcut {
    return [KeyboardShortcutConverter.shared appKitModifiersFromDdbModifiers:ddb_keyboard_shortcut_get_key_modifiers (shortcut)];
}

- (NSString *)identityOfShortcut:(nonnull ddb_keyboard_shortcut_t *)shortcut {
    return [KeyboardShortcutConverter.shared identityOfKeyEquivalent:[self keyEquivalentOfShortcut:shortcut] modifierMask:[self modifierMaskOfShortcut:shortcut]];
}

- (NSDictionary<NSString *, NSArray<NSValue *> *> *)shortcutsByIdentity {
    if (_shortcutsByIdentity == nil) {
        NSMutableDictionary<NSString *, NSMutableArray<NSValue *> *> *result = [NSMutableDictionary new];
        void (^add) (ddb_keyboard_shortcut_t *) = ^(ddb_keyboard_shortcut_t *shortcut) {
            NSString *identity = [self identityOfShortcut:shortcut];
            if (identity == nil) {
                return;
            }
            if (result[identity] == nil) {
                result[identity] = [NSMutableArray new];
            }
            [result[identity] addObject:[NSValue valueWithPointer:shortcut]];
        };
        ddb_keyboard_shortcut_for_each_recursive (self.menuRoot, add);
        ddb_keyboard_shortcut_for_each_recursive (self.addedRoot, add);
        _shortcutsByIdentity = result;
    }
    return _shortcutsByIdentity;
}

- (ddb_keyboard_shortcut_t *)addedActionForKeyEquivalent:(NSString *)keyEquivalent modifierMask:(NSEventModifierFlags)modifierMask {
    NSString *identity = [KeyboardShortcutConverter.shared identityOfKeyEquivalent:keyEquivalent modifierMask:modifierMask];
    if (identity == nil) {
        return NULL;
    }
    // (the menu items come first)
    ddb_keyboard_shortcut_t *shortcut = self.shortcutsByIdentity[identity].firstObject.pointerValue;
    if (shortcut == NULL || ddb_keyboard_shortcut_get_mac_action (shortcut) != NULL) {
        return NULL;
    }
    return shortcut;
}

- (NSArray<NSValue *> *)shortcutsInConflictWithShortcut:(nonnull ddb_keyboard_shortcut_t *)shortcut {
    NSString *identity = [self identityOfShortcut:shortcut];
    if (identity == nil) {
        return @[];
    }
    NSMutableArray<NSValue *> *result = [self.shortcutsByIdentity[identity] mutableCopy];
    [result removeObject:[NSValue valueWithPointer:shortcut]];
    return result ?: @[];
}

#pragma mark - View items

- (KeyboardShortcutViewItem *)createViewItems {
    KeyboardShortcutViewItem *root = [KeyboardShortcutViewItem new];
    root.displayText = @"";
    NSMutableArray<KeyboardShortcutViewItem *> *groups = [NSMutableArray new];

    KeyboardShortcutViewItem *addedGroup = [KeyboardShortcutViewItem new];
    addedGroup.displayText = _(@"Other Actions");
    addedGroup.children = [self createViewItemsOfAddedActions];
    if (addedGroup.children.count != 0) {
        [groups addObject:addedGroup];
    }

    // The menus, each with the items of all its submenus
    ddb_keyboard_shortcut_t *menu = ddb_keyboard_shortcut_get_children (self.menuRoot);
    for (; menu != NULL; menu = ddb_keyboard_shortcut_get_next (menu)) {
        NSString *title = @(ddb_keyboard_shortcut_get_title (menu) ?: "");
        NSMutableArray<KeyboardShortcutViewItem *> *children = [NSMutableArray new];
        [self addViewItemsOfMenu:menu prefix:@"" menuTitle:title toArray:children];
        if (children.count != 0) {
            KeyboardShortcutViewItem *group = [KeyboardShortcutViewItem new];
            group.shortcut = menu;
            group.displayText = [NSString stringWithFormat:_(@"%@ Menu"), title];
            group.children = children;
            [groups addObject:group];
        }
    }

    root.children = groups;
    return root;
}

- (void)addViewItemsOfMenu:(ddb_keyboard_shortcut_t *)menu prefix:(NSString *)prefix menuTitle:(NSString *)menuTitle toArray:(NSMutableArray<KeyboardShortcutViewItem *> *)array {
    ddb_keyboard_shortcut_t *shortcut = ddb_keyboard_shortcut_get_children (menu);
    for (; shortcut != NULL; shortcut = ddb_keyboard_shortcut_get_next (shortcut)) {
        NSString *text = [prefix stringByAppendingString:@(ddb_keyboard_shortcut_get_title (shortcut) ?: "")];
        const char *macAction = ddb_keyboard_shortcut_get_mac_action (shortcut);
        if (macAction == NULL) {
            [self addViewItemsOfMenu:shortcut prefix:[text stringByAppendingString:kPathSeparator] menuTitle:menuTitle toArray:array];
            continue;
        }
        const char *pluginAction = ddb_keyboard_shortcut_get_action (shortcut);

        KeyboardShortcutViewItem *viewItem = [KeyboardShortcutViewItem new];
        viewItem.shortcut = shortcut;
        viewItem.displayText = text;
        viewItem.pathText = [@[menuTitle, text] componentsJoinedByString:kPathSeparator];
        viewItem.identifier = [NSString stringWithFormat:@"menu %s %d", pluginAction ?: macAction, ddb_keyboard_shortcut_get_mac_tag (shortcut)];
        [array addObject:viewItem];
    }
}

- (NSString *)identifierOfActionWithName:(NSString *)name context:(ddb_action_context_t)context {
    return [NSString stringWithFormat:@"action %@ %d", name, (int)context];
}

- (NSArray<KeyboardShortcutViewItem *> *)createViewItemsOfAddedActions {
    NSMutableArray<KeyboardShortcutViewItem *> *result = [NSMutableArray new];
    ddb_keyboard_shortcut_t *shortcut = ddb_keyboard_shortcut_get_children (self.addedRoot);
    for (; shortcut != NULL; shortcut = ddb_keyboard_shortcut_get_next (shortcut)) {
        const char *action = ddb_keyboard_shortcut_get_action (shortcut);
        if (action == NULL) {
            continue; // an entry which is only kept
        }
        NSString *name = @(action);
        const char *savedTitle = ddb_keyboard_shortcut_get_title (shortcut);
        ddb_action_context_t context = ddb_keyboard_shortcut_get_action_context (shortcut);

        KeyboardShortcutViewItem *viewItem = [KeyboardShortcutViewItem new];
        viewItem.shortcut = shortcut;
        viewItem.displayText = [self.actions displayTextOfActionWithName:name savedTitle:savedTitle != NULL ? @(savedTitle) : nil];
        viewItem.pathText = viewItem.displayText;
        viewItem.detailText = [self.actions detailTextOfActionWithName:name context:context];
        viewItem.identifier = [self identifierOfActionWithName:name context:context];
        viewItem.isAddedAction = YES;
        viewItem.isMissing = [self.actions titleOfActionWithName:name] == nil;
        [result addObject:viewItem];
    }
    return result;
}

#pragma mark - Changes

- (void)updateShortcut:(ddb_keyboard_shortcut_t *)shortcut keyCharacter:(NSString *)keyCharacter modifiers:(NSEventModifierFlags)modifiers {
    ddb_keyboard_shortcut_modifiers_t keyModifiers = [KeyboardShortcutConverter.shared ddbModifiersFromAppKitModifiers:modifiers];
    if ([keyCharacter isEqualToString:[self keyEquivalentOfShortcut:shortcut]]
        && keyModifiers == ddb_keyboard_shortcut_get_key_modifiers (shortcut)) {
        return;
    }

    ddb_keyboard_shortcut_set_key_character (shortcut, keyCharacter.UTF8String);
    ddb_keyboard_shortcut_set_key_modifiers (shortcut, keyModifiers);

    [self applyShortcut:shortcut];
    self.storedShortcuts = self.serializedShortcuts;
    [self shortcutsDidChange];
}

- (void)resetAllShortcutsToDefaults {
    ddb_keyboard_shortcut_for_each_recursive (self.menuRoot, ^(ddb_keyboard_shortcut_t *shortcut) {
        if (ddb_keyboard_shortcut_is_modified (shortcut)) {
            ddb_keyboard_shortcut_reset_to_default (shortcut);
            [self applyShortcut:shortcut];
        }
    });
    // There are no added actions by default
    ddb_keyboard_shortcut_remove_children (self.addedRoot);
    self.storedShortcuts = self.serializedShortcuts;
    [self shortcutsDidChange];
}

- (NSArray<KeyboardShortcutActionGroup *> *)actionsToAdd {
    NSMutableSet<NSString *> *selectors = [NSMutableSet new];
    NSMutableSet<NSString *> *pluginActions = [NSMutableSet new];
    ddb_keyboard_shortcut_for_each_recursive (self.menuRoot, ^(ddb_keyboard_shortcut_t *shortcut) {
        const char *macAction = ddb_keyboard_shortcut_get_mac_action (shortcut);
        const char *pluginAction = ddb_keyboard_shortcut_get_action (shortcut);
        if (pluginAction != NULL) {
            [pluginActions addObject:@(pluginAction)];
        }
        else if (macAction != NULL) {
            [selectors addObject:@(macAction)];
        }
    });
    return [self.actions groupsWithoutMenuSelectors:selectors
                                  menuPluginActions:pluginActions
                                            isAdded:^BOOL(NSString *name, ddb_action_context_t context) {
        return ddb_keyboard_shortcuts_find_action (self.addedRoot, name.UTF8String, context) != NULL;
    }];
}

- (NSString *)addAction:(KeyboardShortcutAction *)action context:(ddb_action_context_t)context {
    // (the list to choose from may have been open for long)
    if (ddb_keyboard_shortcuts_find_action (self.addedRoot, action.name.UTF8String, context) == NULL) {
        ddb_keyboard_shortcut_t *shortcut = ddb_keyboard_shortcut_append (self.addedRoot);
        ddb_keyboard_shortcut_set_action (shortcut, action.name.UTF8String);
        ddb_keyboard_shortcut_set_action_context (shortcut, context);
        ddb_keyboard_shortcut_set_title (shortcut, action.title.UTF8String);
        ddb_keyboard_shortcut_set_clear (shortcut);
        ddb_keyboard_shortcut_set_default_key_character (shortcut, "");

        self.storedShortcuts = self.serializedShortcuts;
        [self shortcutsDidChange];
    }
    return [self identifierOfActionWithName:action.name context:context];
}

- (void)removeAddedAction:(ddb_keyboard_shortcut_t *)shortcut {
    ddb_keyboard_shortcut_remove (self.addedRoot, shortcut);
    self.storedShortcuts = self.serializedShortcuts;
    [self shortcutsDidChange];
}

@end
