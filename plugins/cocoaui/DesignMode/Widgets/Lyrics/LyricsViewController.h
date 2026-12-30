//
//  LyricsViewController.h
//  deadbeef
//
//  Created by Oleksiy Yakovenko on 21/11/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import <Cocoa/Cocoa.h>
#include <deadbeef/deadbeef.h>

NS_ASSUME_NONNULL_BEGIN

@interface LyricsViewController : NSViewController

@property (nonatomic,nullable) ddb_playItem_t *track;

// Shows the track again if what the text is made of (artist, title, lyrics tag) has changed
- (void)trackInfoDidChange;

// Asks the lyrics service, and returns a block which cancels the request. Tests override this, to not use the network.
- (dispatch_block_t)startRequest:(NSURLRequest *)request
               completionHandler:(void (^)(NSData * _Nullable data, NSURLResponse * _Nullable response, NSError * _Nullable error))completionHandler;

@end

NS_ASSUME_NONNULL_END
