//
//  NSMenu+ActionItems.h
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/23/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import <AppKit/AppKit.h>


#import <Cocoa/Cocoa.h>
#include <deadbeef/deadbeef.h>

NS_ASSUME_NONNULL_BEGIN

@interface NSMenu (ActionItems)

- (BOOL)addPluginActionItemsForSelectedTrack:(nullable ddb_playItem_t *)selected selectedCount:(int)selectedCount actionContext:(ddb_action_context_t)actionContext;

/// Removes the items added by addPluginActionItemsForSelectedTrack, with the submenus created for them, recursively.
- (void)removePluginActionItems;

@end

NS_ASSUME_NONNULL_END
