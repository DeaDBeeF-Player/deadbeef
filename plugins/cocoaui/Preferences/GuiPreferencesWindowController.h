//
//  GuiPreferencesWindowController.h
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/26/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import <Cocoa/Cocoa.h>

#define DEFAULT_TITLEBAR_PLAYING_VALUE "DeaDBeeF"
#define DEFAULT_TITLEBAR_SUBTITLE_PLAYING_VALUE "%artist% - %title%"
#define DEFAULT_TITLEBAR_STOPPED_VALUE "DeaDBeeF"
#define DEFAULT_TITLEBAR_SUBTITLE_STOPPED_VALUE "Stopped"

NS_ASSUME_NONNULL_BEGIN

@interface GuiPreferencesWindowController : NSViewController

@property (nonatomic, readonly) NSView *appearancePaneContainerView;

@end

NS_ASSUME_NONNULL_END
