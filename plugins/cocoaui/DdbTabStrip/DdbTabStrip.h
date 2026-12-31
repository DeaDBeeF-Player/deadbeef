/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2015 Oleksiy Yakovenko and other contributors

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

#import <AppKit/AppKit.h>

@class PlaylistCommands;

@interface DdbTabStrip : NSView<NSMenuDelegate>

- (int)clickedTab;
@property (weak) IBOutlet NSBox *hiddenVertLine;
/// Renames the playlist for the F2 key: the shared one, unless a test sets another
@property (nonatomic) PlaylistCommands *playlistCommands;
/// The tab with the focus frame: the current one, unless the keys have moved the frame. -1 without playlists.
- (int)highlightedTab;
/// The capsule of the highlighted tab, as far as it shows: the focus frame is around it
- (NSRect)focusRingMaskBounds;
//- (IBAction)renamePlaylistCancelAction:(id)sender;
//- (IBAction)renamePlaylistOKAction:(id)sender;

- (int)widgetMessage:(uint32_t)_id ctx:(uintptr_t)ctx p1:(uint32_t)p1 p2:(uint32_t)p2;

@end
