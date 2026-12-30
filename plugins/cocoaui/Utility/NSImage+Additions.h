//
//  NSImage+Additions.h
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/9/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import <AppKit/AppKit.h>


#import <Cocoa/Cocoa.h>

NS_ASSUME_NONNULL_BEGIN

@interface NSImage (Additions)

- (NSImage *)flippedImage;

/// A copy of a template image filled with a color, for places which draw images as they are, such as the image of a drag.
/// The color is resolved for the given appearance.
- (NSImage *)imageTintedWithColor:(NSColor *)color appearance:(NSAppearance *)appearance;

@end

NS_ASSUME_NONNULL_END
