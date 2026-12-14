//
//  MainWindowSidebarViewController.h
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 7/8/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import <Cocoa/Cocoa.h>
#import "MediaLibraryOutlineViewController.h"

@interface MainWindowSidebarViewController : NSViewController

@property (nonatomic) MediaLibraryOutlineViewController *mediaLibraryOutlineViewController;
@property (weak, readonly) NSView *tfQueryContainer;
- (void)close;

@end
