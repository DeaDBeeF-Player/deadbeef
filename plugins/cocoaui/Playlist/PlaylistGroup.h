//
//  PlaylistGroup.h
//  deadbeef
//
//  Created by Oleksiy Yakovenko on 15/03/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import <Cocoa/Cocoa.h>
#import "PlaylistDataModel.h"

NS_ASSUME_NONNULL_BEGIN

@interface PlaylistGroup : NSObject {
@public DdbListviewRow_t head;
@public int head_idx;
@public int level; // 0: the outer groups
@public int32_t y; // the top of the group in the view
@public int32_t height; // with the title, and with the subgroups
@public int32_t title_height; // 0: the title doesn't show
@public int32_t num_items; // with those of the subgroups
@public int first_subgroup; // its index in the groups of the next level
@public int num_subgroups; // 0 on the deepest level
@public BOOL hasCachedImage;
@public NSImage *cachedImage;
}

@end

NS_ASSUME_NONNULL_END
