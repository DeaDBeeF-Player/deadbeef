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

/// Where a context menu belongs which is asked for with the keyboard: the row of the cursor if it is selected, else the
/// first selected row, else the row of the cursor. Without any row it is the top edge of the part which shows.
/// The row may be scrolled out of view.
@property (nonatomic, readonly) NSRect contextMenuAnchorRect;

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
