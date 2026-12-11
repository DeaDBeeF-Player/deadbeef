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

#import <Foundation/Foundation.h>
#include <deadbeef/deadbeef.h>

NS_ASSUME_NONNULL_BEGIN

// Keeps the metadata of a playlist item in sync with the current track of the Music app.
// The methods can be called on any thread.
@interface TapNowPlaying : NSObject

@property (class, nonatomic, readonly) TapNowPlaying *sharedInstance;

- (void)followItem:(DB_playItem_t *)item api:(DB_functions_t *)api;

// Restores the original metadata of the item, if it's the one being followed.
- (void)unfollowItem:(DB_playItem_t *)item;

@end

NS_ASSUME_NONNULL_END
