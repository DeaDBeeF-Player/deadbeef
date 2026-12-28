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
#import "DdbShared.h"
#import "Localization.h"
#import "SearchViewController.h"
#include <deadbeef/deadbeef.h>

extern DB_functions_t *deadbeef;

@interface SearchViewController ()

@end


@implementation SearchViewController

- (NSString *)getColumnConfig {
    return [self columnConfigForKey:"cocoaui.search_columns" defaultColumns:@[
        @{
            @"title": _(@"Artist - Album"),
            @"format": @"$if(%album artist%,%album artist%,Unknown Artist)[ - %album%]",
            @"size": @"150",
        },
        @{@"title": _(@"Track No"), @"format": @"%track number%", @"size": @"50"},
        @{@"title": _(@"Track Title"), @"format": @"%title%", @"size": @"150"},
        @{@"title": _(@"Duration"), @"format": @"%length%", @"size": @"50"},
    ]];
}

- (void)writeColumnConfig:(NSString *)config {
    deadbeef->conf_set_str ("cocoaui.search_columns", config.UTF8String);
}

- (int)playlistIter {
    return PL_SEARCH;
}

- (const char *)groupByConfStr {
    return "cocoaui.search.group_by";
}

- (const char *)groupArtworkLevelConfStr {
    return "cocoaui.search.group_artwork_level";
}

- (const char *)subgroupTitlePaddingConfStr {
    return "cocoaui.search.subgroup_title_padding";
}

- (const char *)pinGroupsConfStr {
    return "cocoaui.search.pin_groups";
}

- (void)viewDidLoad {
    [super viewDidLoad];

    // Show the standard clear button; NSSearchFieldCell displays it only while the field is non-empty.
    NSSearchFieldCell *searchCell = self.entry.cell;
    if (searchCell.cancelButtonCell == nil) {
        searchCell.cancelButtonCell = [NSSearchFieldCell new].cancelButtonCell;
    }
}

- (void)controlTextDidChange:(NSNotification *)notification {
    [self searchWithString:self.entry.stringValue];
}

// Sent by the clear button.
- (IBAction)searchFieldAction:(NSSearchField *)sender {
    [self searchWithString:sender.stringValue];
}

- (void)searchWithString:(NSString *)val {
    ddb_playlist_t *plt = deadbeef->plt_get_curr ();
    if (plt) {
        deadbeef->plt_search_process (plt, val.UTF8String);
        deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_SELECTION, 0);
        deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_SEARCHRESULT, 0);
        deadbeef->plt_unref (plt);
        PlaylistView *pv = (PlaylistView *)self.view;
        deadbeef->sendmessage (DB_EV_FOCUS_SELECTION, (uintptr_t)pv, PL_MAIN, 0);
    }
}

- (void)selectionChanged:(DdbListviewRow_t)row {
    PlaylistView *pv = (PlaylistView *)self.view;
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, (uintptr_t)pv, DDB_PLAYLIST_CHANGE_SELECTION, 0);
    deadbeef->sendmessage (DB_EV_FOCUS_SELECTION, (uintptr_t)pv, PL_MAIN, 0);
}

- (void)reset {
    ddb_playlist_t *plt = deadbeef->plt_get_curr ();
    if (plt) {
        deadbeef->plt_search_reset (plt);
        deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_SELECTION, 0);
        deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_SEARCHRESULT, 0);
        deadbeef->plt_unref (plt);
    }
    self.entry.stringValue = @"";
    [self.entry becomeFirstResponder];

}

- (void)sortColumn:(DdbListviewCol_t)column withOrder:(int)order {
    plt_col_info_t *c = &self.columns[(int)column];
    ddb_playlist_t *plt = deadbeef->plt_get_curr ();
    deadbeef->plt_sort_v2 (plt, PL_SEARCH, c->type, c->format, order-1);
    deadbeef->plt_unref (plt);
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
}

@end
