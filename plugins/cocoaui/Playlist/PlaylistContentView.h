//
//  PlaylistContentView.h
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/1/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import <Cocoa/Cocoa.h>
#import "DdbListviewDelegate.h"

NS_ASSUME_NONNULL_BEGIN

@interface PlaylistContentView : NSView

@property (nonatomic, weak) id<DdbListviewDelegate> delegate;
@property (nonatomic, weak) id<DdbListviewDataModelProtocol> dataModel;
@property (nonatomic,readonly) int grouptitle_height;

- (void)cleanup;

- (void)coverManagerDidReset;

- (void)drawRow:(int)idx;
- (void)drawGroup:(nullable PlaylistGroup *)group;

- (void)setCursor:(int)cursor noscroll:(BOOL)noscroll;

/// Refresh the quicklook panel (if visible) for the cursor track
- (void)updateQuickLook;

- (void)scrollToRowWithIndex:(int)idx;
- (void)scrollVerticalPosition:(CGFloat)verticalPosition;

- (void)reloadData;

/// Tells the playlists apart, so that a playlist which is shown again still knows where its selected range started.
/// Set it before the reload when another playlist is shown. It is only compared.
@property (nonatomic) uintptr_t playlistIdentity;

/// Reload, and scroll to the position as soon as the layout has given the view the height of its new content.
/// Until then no scroll position is reported to the delegate, and scrollToRowWithIndex: waits.
- (void)reloadDataWithVerticalPosition:(CGFloat)verticalPosition;
@property (nonatomic,readonly) BOOL isRestoringVerticalPosition;
/// The layout gave the view, or the part of it which shows, another size
- (void)layoutChanged;

- (void)scrollChanged:(NSRect)visibleRect;
- (void)updatePinnedGroup;

- (NSInteger)getScrollFocusGroupAndOffset:(CGFloat *)offset;
- (CGFloat)groupPositionAtIndex:(NSInteger)index;
- (nullable PlaylistGroup *)groupForIndex:(NSInteger)index;

- (void)invalidateArtworkCacheForRow:(DdbListviewRow_t)row;

- (void)configChanged;

@end


NS_ASSUME_NONNULL_END
