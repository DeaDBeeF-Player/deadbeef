//
//  DeletePlaylistConfirmationController.h
//  deadbeef
//
//  Created by Oleksiy Yakovenko on 21/11/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import <AppKit/AppKit.h>

NS_ASSUME_NONNULL_BEGIN

@interface DeletePlaylistConfirmationController : NSObject

@property (nonatomic) NSString *title;
@property (nonatomic,weak) NSWindow *window;

- (void)runWithCompletion:(void (^)(BOOL confirmed))completion;

@end

NS_ASSUME_NONNULL_END
