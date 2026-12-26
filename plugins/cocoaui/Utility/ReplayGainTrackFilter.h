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

typedef NS_ENUM(NSInteger, DdbReplayGainTrackFilter) {
    DdbReplayGainTrackFilterAll,
    /// Tracks with a track or an album gain
    DdbReplayGainTrackFilterWithGain,
    /// Tracks without a track gain
    DdbReplayGainTrackFilterWithoutTrackGain,
};

/// Doesn't depend on the ReplayGain settings of the playback.
BOOL
DdbReplayGainFilterPassesTrack (DdbReplayGainTrackFilter filter, ddb_playItem_t *track);

/// Whether the track is a local file with a known duration.
BOOL
DdbReplayGainCanScanTrack (ddb_playItem_t *track);

/// The tracks which pass the filter, in the same order, each with a reference. The array is allocated.
/// Returns NULL if there are none.
ddb_playItem_t *_Nonnull *_Nullable
DdbCopyTracksForReplayGain (ddb_playItem_t *_Nonnull *_Nullable tracks, int count, DdbReplayGainTrackFilter filter, int *resultCount);

NS_ASSUME_NONNULL_END
