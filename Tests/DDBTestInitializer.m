//
//  DDBTestInitializer.m
//  Tests
//
//  Created by Oleksiy Yakovenko on 19/06/2018.
//  Copyright © 2018 Oleksiy Yakovenko. All rights reserved.
//

#import <AppKit/AppKit.h>
#import "DDBTestInitializer.h"
#import "GoogleTestRunner/GTMGoogleTestRunner.h"
#include "conf.h"
#include "playlist.h"
#include <deadbeef/common.h>
#include "logger.h"
#include "vfs.h"
#include "plugins.h"
#include "playmodes.h"
#include "tf.h"
#include "metacache.h"

// Keeps the images, since a name doesn't
static NSMutableArray<NSImage *> *_images;

@implementation DDBTestInitializer

/// The icons are in the application, which isn't there in the tests, and AppKit throws for a control with a nil image.
- (void)registerPlaceholderImages {
    _images = [NSMutableArray new];
    for (NSString *name in @[
        @"btnAddTemplate",
        @"btnConfigureTemplate",
        @"btnDuplicateTemplate",
        @"btnPresetsTemplate",
        @"btnRemoveTemplate",
        @"iconWarning",
    ]) {
        NSImage *image = [[NSImage alloc] initWithSize:NSMakeSize (16, 16)];
        image.name = name;
        [_images addObject:image];
    }
}

- (instancetype)init {
    [self registerPlaceholderImages];

    NSString *resPath = [NSBundle bundleForClass:self.class].resourcePath;
    const char *str = resPath.UTF8String;
    strcpy (dbplugindir, str);

    ddb_logger_init ();
    conf_init ();
    metacache_init ();
    tf_init();
    conf_enable_saving (0);
    streamer_playmodes_init();
    pl_init ();

    if (plug_load_all ()) { // required to add files to playlist from commandline
        exit (1);
    }

    [GTMGoogleTestRunner registerTestSuites];

    return self;
}
@end
