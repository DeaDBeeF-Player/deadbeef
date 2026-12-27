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

#import <Foundation/Foundation.h>
#include <deadbeef/deadbeef.h>

@interface TrackPropertiesListItem : NSObject

@property (nonatomic) NSString *title;
@property (nonatomic) NSString *key;
/// The shown text of each track. Several values of a field are separated by "; ".
@property (nonatomic) NSMutableArray<NSString *> *values;
@property (nonatomic) BOOL isSectionTitle;

/// Sets the values to those of the tracks
- (void)loadFromTracks:(DB_playItem_t **)tracks count:(NSUInteger)count;

/// Sets the value of one track, for example after its file was written
- (void)loadFromTrack:(DB_playItem_t *)track atIndex:(NSUInteger)index;

/// Stores the values which were changed after they had been loaded. The other tracks keep the field as it is, because
/// the text doesn't tell everything about its values. An item whose values were never loaded is stored to all tracks.
/// tracks: one for each value
- (void)storeInTracks:(DB_playItem_t **)tracks;

@end
