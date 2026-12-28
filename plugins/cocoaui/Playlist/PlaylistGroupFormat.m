/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2026 Oleksiy Yakovenko and other contributors

    This software is provided 'as-is', without any express or implied
    warranty.  In no event will the authors be held liable for any damages
    arising from the use of this software.

    Permission is granted to anyone to use this software for any purpose,
    including commercial applications, and to alter it and redistribute it
    freely, subject to the following restrictions:

    1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.

    2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

#import "PlaylistGroupFormat.h"
#include <deadbeef/deadbeef.h>

extern DB_functions_t *deadbeef;

static NSString * const PlaylistGroupLevelSeparator = @"|||";

@implementation PlaylistGroupFormat {
    char **_bytecodes;
}

- (instancetype)initWithString:(NSString *)string {
    self = [super init];
    if (self == nil) {
        return nil;
    }

    NSMutableArray<NSString *> *formats = [NSMutableArray new];
    for (NSString *format in [string componentsSeparatedByString:PlaylistGroupLevelSeparator]) {
        if (format.length > 0) {
            [formats addObject:format];
        }
    }
    if (formats.count == 0) {
        [formats addObject:@""];
    }
    _formats = formats;

    _bytecodes = calloc (formats.count, sizeof (char *));
    for (NSUInteger i = 0; i < formats.count; i++) {
        _bytecodes[i] = deadbeef->tf_compile (formats[i].UTF8String);
    }
    return self;
}

- (void)dealloc {
    for (NSUInteger i = 0; i < _formats.count; i++) {
        if (_bytecodes[i] != NULL) {
            deadbeef->tf_free (_bytecodes[i]);
        }
    }
    free (_bytecodes);
}

- (const char *)bytecodeAtLevel:(int)level {
    return _bytecodes[level];
}

@end
