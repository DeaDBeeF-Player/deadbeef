//
//  NSMenu+ActionItems.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/23/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#include <deadbeef/deadbeef.h>
#import <AppKit/AppKit.h>
#import <objc/runtime.h>
#import "ActionDisplayName.h"
#import "DdbShared.h"
#import "NSMenu+ActionItems.h"
#import "PluginActionMenuItem.h"
#import "PluginActionRunner.h"

extern DB_functions_t *deadbeef;

// The represented object of the separators added after the actions of the main menu, to remove them with the actions
static NSString *const kPluginActionSeparatorMarker = @"PluginActionSeparator";

@implementation NSMenu (ActionItems)

- (void)pluginAction:(PluginActionMenuItem *)sender {
    ddb_action_context_t context = sender.pluginActionContext;
    // The menus for a playlist have set it as the playlist of the actions, it may be another one than the current
    ddb_playlist_t *plt = context == DDB_ACTION_CTX_PLAYLIST ? deadbeef->action_get_playlist () : deadbeef->plt_get_curr ();
    DdbRunPluginAction (sender.pluginAction, context, plt, NULL);
    if (plt != NULL) {
        deadbeef->plt_unref (plt);
    }
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
}

- (void)removePluginActionItems {
    for (NSMenuItem *item in self.itemArray) {
        [item.submenu removePluginActionItems];
        if (item.separatorItem && [item.representedObject isEqual:kPluginActionSeparatorMarker]) {
            [self removeItem:item];
            continue;
        }
        if (![item isKindOfClass:PluginActionMenuItem.class]) {
            continue;
        }
        // Items of actions, and the submenus created for them, which are empty now
        if (item.submenu == nil || item.submenu.numberOfItems == 0) {
            [self removeItem:item];
        }
    }
}

- (BOOL)addPluginActionItemsForSelectedTrack:(ddb_playItem_t *)selected selectedCount:(int)selectedCount actionContext:(ddb_action_context_t)actionContext {
    DB_plugin_t **plugins = deadbeef->plug_get_list();
    int i;
    int added_entries = 0;

    int hide_remove_from_disk = deadbeef->conf_get_int ("cocoaui.hide_remove_from_disk", 0);

    for (i = 0; plugins[i]; i++)
    {
        if (!plugins[i]->get_actions)
            continue;

        DB_plugin_action_t *actions = plugins[i]->get_actions (selected);
        DB_plugin_action_t *action;

        int count = 0;
        for (action = actions; action; action = action->next)
        {
            if (!strstr(action->title, "Duplicate")) {
                __unused int n = 0;
            }

            if (action->name && !strcmp (action->name, "delete_from_disk") && hide_remove_from_disk) {
                continue;
            }

            if (action->flags&DB_ACTION_DISABLED) {
                continue;
            }

            if (!((action->callback2 && (action->flags & DB_ACTION_ADD_MENU)) || action->callback)) {
                continue;
            }

            if (actionContext == DDB_ACTION_CTX_SELECTION) {
                if ((action->flags & DB_ACTION_COMMON)
                    || !(action->flags & (DB_ACTION_MULTIPLE_TRACKS | DB_ACTION_SINGLE_TRACK))) {
                    continue;
                }
            }

            if (actionContext == DDB_ACTION_CTX_PLAYLIST) {
                if (action->flags & DB_ACTION_EXCLUDE_FROM_CTX_PLAYLIST) {
                    continue;
                }
                if (action->flags & DB_ACTION_COMMON) {
                    continue;
                }
            }
            else if (actionContext == DDB_ACTION_CTX_MAIN) {
                if (!((action->flags & (DB_ACTION_COMMON|DB_ACTION_ADD_MENU)) == (DB_ACTION_COMMON|DB_ACTION_ADD_MENU))) {
                    continue;
                }
                const char *slash_test = action->title;
                while (NULL != (slash_test = strchr (slash_test, '/'))) {
                    if (slash_test && slash_test > action->title && *(slash_test-1) == '\\') {
                        slash_test++;
                        continue;
                    }
                    break;
                }

                if (slash_test == NULL) {
                    continue;
                }
            }

            // create submenus (separated with '/')
            const char *prev = action->title;
            while (*prev && *prev == '/') {
                prev++;
            }

            NSMenu *lastMenu = self;
            NSString *menuName = nil; // the name of lastMenu in the title of the action, which is in English

            for (;;) {
                const char *slash = strchr (prev, '/');
                if (!(slash && *(slash-1) != '\\')) {
                    break; // found the leaf item
                }
                char name[slash-prev+1];
                // replace \/ with /
                const char *p = prev;
                char *t = name;
                while (*p && p < slash) {
                    if (*p == '\\' && *(p+1) == '/') {
                        *t++ = '/';
                        p += 2;
                    }
                    else {
                        *t++ = *p++;
                    }
                }
                *t = 0;

                // add popup
                NSMenu *newMenu;

                // find menu item with the name
                for (NSMenuItem *item in lastMenu.itemArray) {
                    if ([item.representedObject isEqual:@(name)] || [item.title isEqualToString:@(name)]) {
                        if (item.menu == nil) {
                            item.submenu = [NSMenu new];
                        }
                        newMenu = item.submenu;
                        break;
                    }
                }

                // create
                if (!newMenu) {
                    // A PluginActionMenuItem without an action, to find the submenus created here later
                    NSMenuItem *item = [[PluginActionMenuItem alloc] initWithTitle:DdbActionDisplayName (prev, slash - prev) action:@selector(pluginAction:) keyEquivalent:@""];
                    item.representedObject = @(name);
                    newMenu = [NSMenu new];
                    item.submenu = newMenu;
                    [lastMenu addItem:item];
                    item.target = self;
                }
                lastMenu = newMenu;
                menuName = @(name);
                prev = slash+1;
            }

            count++;
            added_entries++;

            if (actionContext == DDB_ACTION_CTX_MAIN && lastMenu == nil) {
                // Don't add leaf items into menubar
                continue;
            }

            const char *name = lastMenu ? prev : action->title;
            PluginActionMenuItem *actionitem = [[PluginActionMenuItem alloc] initWithTitle:DdbActionDisplayName (name, strlen (name)) action:@selector(pluginAction:) keyEquivalent:@""];
            actionitem.target = self;
            actionitem.pluginAction = action;
            actionitem.pluginActionContext = actionContext;

            if (lastMenu != nil) {
                // In the main menu, items go after a known item of the File and Edit menus, and not at a fixed index:
                // the menus are built in code, and differ between platforms
                NSInteger anchorIndex = -1;
                if (actionContext == DDB_ACTION_CTX_MAIN) {
                    BOOL isFileMenu = [menuName isEqualToString:@"File"];
                    BOOL isEditMenu = [menuName isEqualToString:@"Edit"];
                    NSArray<NSMenuItem *> *items = lastMenu.itemArray;
                    for (NSUInteger itemIndex = 0; itemIndex < items.count; itemIndex++) {
                        NSMenuItem *item = items[itemIndex];
                        if ((isFileMenu && sel_isEqual (item.action, NSSelectorFromString (@"relocateAction:")))
                            || (isEditMenu && [item.representedObject isEqual:@"Find"])) {
                            anchorIndex = (NSInteger)itemIndex;
                            break;
                        }
                    }
                }
                if (anchorIndex >= 0) {
                    // After the items added before, to keep the order of the actions
                    NSInteger index = anchorIndex + 1;
                    BOOL isFirst = YES;
                    while (index < lastMenu.numberOfItems
                           && [[lastMenu itemAtIndex:index] isKindOfClass:PluginActionMenuItem.class]) {
                        index++;
                        isFirst = NO;
                    }
                    // Separate the block of actions from the items after it, unless there is a separator already
                    if (isFirst && (index >= lastMenu.numberOfItems || !([lastMenu itemAtIndex:index].separatorItem))) {
                        NSMenuItem *separator = NSMenuItem.separatorItem;
                        separator.representedObject = kPluginActionSeparatorMarker;
                        [lastMenu insertItem:separator atIndex:index];
                    }
                    [lastMenu insertItem:actionitem atIndex:index];
                }
                else {
                    [lastMenu addItem:actionitem];
                }
            }
            else {
                [self addItem:actionitem];
            }
            int isPlaylistAction = (action->flags & DB_ACTION_PLAYLIST) && actionContext == DDB_ACTION_CTX_PLAYLIST;

            if (!isPlaylistAction) {
                if ((selectedCount > 1 && !(action->flags & DB_ACTION_MULTIPLE_TRACKS)) ||
                    (action->flags & DB_ACTION_DISABLED)) {
                    actionitem.enabled = NO;
                }
            }
        }
        if (count > 0 && deadbeef->conf_get_int ("cocoaui.action_separators", 0)) { // FIXME: UI
            [self addItem:NSMenuItem.separatorItem];
        }
    }

    return added_entries > 0;
}

@end
