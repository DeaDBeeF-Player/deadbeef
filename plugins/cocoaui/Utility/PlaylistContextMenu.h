//
//  PlaylistContextMenu.h
//  deadbeef
//
//  Created by Oleksiy Yakovenko on 21/11/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import <Cocoa/Cocoa.h>
#import "TrackContextMenu.h"

NS_ASSUME_NONNULL_BEGIN

@interface PlaylistContextMenu : TrackContextMenu

@property (nonatomic,copy,nullable) void (^playlistRenamed)(void);
@property (nonatomic,copy,nullable) void (^playlistRemoved)(void);
@property (nonatomic,weak) NSView *parentView;
@property (nonatomic) NSPoint clickPoint;

- (void)updateWithPlaylist:(ddb_playlist_t *)playlist;

@end

NS_ASSUME_NONNULL_END
