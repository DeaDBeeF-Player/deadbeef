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

#import <Foundation/Foundation.h>
#include <deadbeef/deadbeef.h>

NS_ASSUME_NONNULL_BEGIN

/// An action of a plugin, as it is shown among the keyboard shortcuts. A copy: plugins free their actions at any time.
@interface KeyboardShortcutAction : NSObject

@property (nonatomic, readonly) NSString *name;
/// In English, as the plugin has it
@property (nonatomic, readonly) NSString *title;
@property (nonatomic, readonly) NSString *displayText;
/// The values of ddb_action_context_t with which the action can be used, the usual one first
@property (nonatomic, readonly) NSArray<NSNumber *> *contexts;
/// Whether the contexts are a choice of tracks
@property (nonatomic, readonly) BOOL worksOnTracks;

@end

@interface KeyboardShortcutActionGroup : NSObject

@property (nonatomic, readonly) NSString *title;
@property (nonatomic, readonly) NSArray<KeyboardShortcutAction *> *actions;

- (instancetype)initWithTitle:(NSString *)title actions:(NSArray<KeyboardShortcutAction *> *)actions;

@end

/// Finds and runs the actions of the plugins
@interface KeyboardShortcutActions : NSObject

/// The actions of all loaded plugins
- (instancetype)init;

/// Tests only: with these plugins, a list which ends with NULL
- (instancetype)initWithPlugins:(DB_plugin_t *_Nullable *_Nonnull)plugins;

/// The actions which can be added, in groups. Those which the main menu has are left out, by the selectors of its items
/// and by the names of the plugin actions among them, and so are the contexts for which `isAdded` returns YES.
- (NSArray<KeyboardShortcutActionGroup *> *)groupsWithoutMenuSelectors:(NSSet<NSString *> *)menuSelectors
                                                     menuPluginActions:(NSSet<NSString *> *)menuPluginActions
                                                               isAdded:(BOOL (^)(NSString *name, ddb_action_context_t context))isAdded;

/// The title in English of the action, enabled or not at the moment; nil if there is no plugin which has it
- (nullable NSString *)titleOfActionWithName:(NSString *)name;

/// The text to show for the action. `savedTitle` is used if the plugin is missing.
- (NSString *)displayTextOfActionWithName:(NSString *)name savedTitle:(nullable NSString *)savedTitle;

/// What the action is applied to, and whether it is a shell command. Empty if there is nothing to say.
- (NSString *)detailTextOfActionWithName:(NSString *)name context:(ddb_action_context_t)context;

/// "Selected tracks", ...
+ (NSString *)displayTextOfContext:(ddb_action_context_t)context;

/// Runs the action as the menus do. Returns NO if there is nothing to run it on, or if it is missing or disabled.
- (BOOL)runActionWithName:(NSString *)name context:(ddb_action_context_t)context;

/// Whether the action runs again and again while the key is held: seeking and the volume
+ (BOOL)actionRepeats:(NSString *)name;

@end

NS_ASSUME_NONNULL_END
