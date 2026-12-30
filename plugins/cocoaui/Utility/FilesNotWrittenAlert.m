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


#import "FilesNotWrittenAlert.h"
#import "Localization.h"

// The number of files which are named in the message
#define MAX_NAMED_FILES 5

NSAlert *
DdbAlertForFilesNotWritten (NSArray<NSString *> *paths) {
    NSInteger count = paths.count;
    NSMutableArray<NSString *> *lines = [NSMutableArray new];
    for (NSInteger i = 0; i < MIN (count, MAX_NAMED_FILES); i++) {
        [lines addObject:paths[i].lastPathComponent];
    }
    NSInteger more = count - MAX_NAMED_FILES;
    if (more > 0) {
        [lines addObject:[NSString stringWithFormat:P_(@"+ %ld more item", @"+ %ld more items", more), (long)more]];
    }

    NSAlert *alert = [NSAlert new];
    alert.messageText = [NSString stringWithFormat:P_(@"The tags of %ld file couldn't be written.", @"The tags of %ld files couldn't be written.", count), (long)count];
    alert.informativeText = [lines componentsJoinedByString:@"\n"];
    alert.alertStyle = NSAlertStyleWarning;
    [alert addButtonWithTitle:_(@"OK")];
    return alert;
}
