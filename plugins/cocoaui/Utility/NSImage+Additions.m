//
//  NSImage+Additions.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/9/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "NSImage+Additions.h"

#import <AppKit/AppKit.h>


@implementation NSImage (Additions)

- (NSImage *)flippedImage {
    NSImage *fi = [[NSImage alloc] initWithSize:self.size];
    [fi lockFocusFlipped:YES];

    NSRect rect = NSMakeRect(0,0,self.size.width,self.size.height);
    [self drawInRect:rect fromRect:rect operation:NSCompositingOperationCopy fraction:1 respectFlipped:NO hints:nil];

    [fi unlockFocus];
    return fi;
}

- (NSImage *)imageTintedWithColor:(NSColor *)color appearance:(NSAppearance *)appearance {
#ifdef __APPLE__
    NSImage *tinted = [NSImage imageWithSize:self.size flipped:NO drawingHandler:^BOOL(NSRect dstRect) {
        [self drawInRect:dstRect fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1];
        [appearance performAsCurrentDrawingAppearance:^{
            [color set];
            NSRectFillUsingOperation(dstRect, NSCompositingOperationSourceIn);
        }];
        return YES;
    }];
    return tinted;
#else
    // Template images are always drawn in the label color of the theme
    return self;
#endif
}

@end
