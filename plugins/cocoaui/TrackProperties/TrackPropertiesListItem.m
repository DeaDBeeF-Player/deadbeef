/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2025 Oleksiy Yakovenko and other contributors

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

#import "TrackPropertiesListItem.h"

extern DB_functions_t *deadbeef;

@interface TrackPropertiesListItem ()

/// What the tracks have, nil if that was never loaded
@property (nonatomic) NSMutableArray<NSString *> *originalValues;

@end

@implementation TrackPropertiesListItem

/// The values of the field, converted from 0-separated to "; "-separated
- (NSString *)textOfTrack:(DB_playItem_t *)track {
    NSString *text = @"";
    deadbeef->pl_lock ();
    DB_metaInfo_t *meta = deadbeef->pl_meta_for_key (track, self.key.UTF8String);
    if (meta != NULL && meta->valuesize != 1) {
        const char *p = meta->value;
        const char *end = p + meta->valuesize;

        while (p < end) {
            text = [text stringByAppendingString:@(p) ?: @""];
            p += strlen (p) + 1;
            if (p < end) {
                text = [text stringByAppendingString:p < end-1 ? @"; " : @";"];
            }
        }
    }
    deadbeef->pl_unlock ();
    return text;
}

- (void)loadFromTracks:(DB_playItem_t **)tracks count:(NSUInteger)count {
    self.values = [NSMutableArray new];
    for (NSUInteger i = 0; i < count; i++) {
        [self.values addObject:[self textOfTrack:tracks[i]]];
    }
    self.originalValues = [self.values mutableCopy];
}

- (void)loadFromTrack:(DB_playItem_t *)track atIndex:(NSUInteger)index {
    self.values[index] = [self textOfTrack:track];
    self.originalValues[index] = self.values[index];
}

/// These fields are not supposed to be multi-value, and their text is stored as it is
+ (NSSet<NSString *> *)specialFields {
    static NSSet<NSString *> *specialFields;

    if (specialFields == nil) {
        specialFields = [[NSSet alloc] initWithArray:@[
            @"comment",
            @"lyrics",
            @"unsynced lyrics", // the name in tracks which older versions have loaded from ID3v2 tags
        ]];
    }

    return specialFields;
}

- (NSArray<NSString *> *)valuesFromText:(NSString *)text {
    if ([TrackPropertiesListItem.specialFields containsObject:self.key.lowercaseString]) {
        BOOL isBlank = [text stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet].length == 0;
        return isBlank ? @[] : @[text];
    }

    NSMutableArray<NSString *> *values = [NSMutableArray new];
    for (NSString *component in [text componentsSeparatedByString:@";"]) {
        NSUInteger j = 0;
        while (j < component.length
               && [NSCharacterSet.whitespaceCharacterSet characterIsMember:[component characterAtIndex:j]]) {
            j++;
        }
        // empty or whitespace-only?
        if (j == component.length) {
            continue;
        }
        [values addObject:[component substringFromIndex:j]];
    }
    return values;
}

- (void)storeInTracks:(DB_playItem_t **)tracks {
    const char *key = self.key.UTF8String;

    // Internal fields (such as :URI, the location of the file) are not tags, and removing them would break the track
    if (self.key.length == 0 || key[0] == ':' || key[0] == '!') {
        return;
    }

    for (NSUInteger i = 0; i < self.values.count; i++) {
        if ([self.values[i] isEqualToString:self.originalValues[i]]) {
            continue;
        }
        deadbeef->pl_delete_meta (tracks[i], key);
        for (NSString *value in [self valuesFromText:self.values[i]]) {
            deadbeef->pl_append_meta (tracks[i], key, value.UTF8String);
        }
    }
}

@end
