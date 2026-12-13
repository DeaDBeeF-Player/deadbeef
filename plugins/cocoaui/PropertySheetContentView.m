//
//  PropertySheetContentView.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/10/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "PropertySheetContentView.h"

@implementation PropertySheetContentView

- (NSSize)intrinsicContentSize {
    return NSMakeSize(
        self.contentSize.width > 0 ? self.contentSize.width : NSViewNoIntrinsicMetric,
        self.contentSize.height > 0 ? self.contentSize.height : NSViewNoIntrinsicMetric
    );
}

- (void)setContentSize:(NSSize)contentSize {
    _contentSize = contentSize;
    [self invalidateIntrinsicContentSize];
}

@end

