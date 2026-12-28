//
//  PinnedGroupTitleView.h
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/28/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import <Cocoa/Cocoa.h>
#import "DdbListviewDelegate.h"

NS_ASSUME_NONNULL_BEGIN

@interface PinnedGroupTitleView : NSView

@property (nonatomic, nullable) PlaylistGroup *group;
@property (nonatomic, weak) id<DdbListviewDelegate> delegate;
/// Where the title is in this view. It may begin above the view, when the title moves under the one above it.
@property (nonatomic) NSRect titleRect;
/// The title is beside the covers: their columns stay transparent
@property (nonatomic) BOOL isBesideCovers;

@end

NS_ASSUME_NONNULL_END
