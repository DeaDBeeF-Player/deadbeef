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


#import <XCTest/XCTest.h>
#import "MediaLibraryManager.h"
#import "MediaLibraryOutlineViewController.h"
#include <deadbeef/deadbeef.h>
#include "conf.h"

extern DB_functions_t *deadbeef;

typedef struct {
    const char *text;
    int parent;
    int expanded;
    int selected;
} FakeItem;

enum {
    FakeItemRoot,
    FakeItemFolk,
    FakeItemFolkAlbum,
    FakeItemFolkTrack,
    FakeItemJazz,
    FakeItemJazzAlbum,
    FakeItemJazzTrack,
    FakeItemCount,
};

/// The items keep their state when the tree is made again, as those of the plugin do
static FakeItem _items[FakeItemCount];

static FakeItem *
_fake (const ddb_medialib_item_t *item) {
    return (FakeItem *)item;
}

static const ddb_medialib_item_t *
_next_child (int parent, int after) {
    for (int i = after + 1; i < FakeItemCount; i++) {
        if (_items[i].parent == parent) {
            return (const ddb_medialib_item_t *)&_items[i];
        }
    }
    return NULL;
}

static const ddb_medialib_item_t *
_tree_item_get_next (const ddb_medialib_item_t *item) {
    return _next_child (_fake (item)->parent, (int)(_fake (item) - _items));
}

static const ddb_medialib_item_t *
_tree_item_get_children (const ddb_medialib_item_t *item) {
    int index = (int)(_fake (item) - _items);
    return _next_child (index, index);
}

static int
_tree_item_get_children_count (const ddb_medialib_item_t *item) {
    int count = 0;
    for (const ddb_medialib_item_t *c = _tree_item_get_children (item); c; c = _tree_item_get_next (c)) {
        count++;
    }
    return count;
}

static const char *
_tree_item_get_text (const ddb_medialib_item_t *item) {
    return _fake (item)->text;
}

static ddb_playItem_t *
_tree_item_get_track (const ddb_medialib_item_t *item) {
    return NULL;
}

static ddb_medialib_item_t *
_create_item_tree (ddb_mediasource_source_t *source, scriptableItem_t *preset, const char *filter) {
    return (ddb_medialib_item_t *)&_items[FakeItemRoot];
}

static void
_free_item_tree (ddb_mediasource_source_t *source, ddb_medialib_item_t *tree) {
}

static int
_is_tree_item_selected (ddb_mediasource_source_t *source, const ddb_medialib_item_t *item) {
    return _fake (item)->selected;
}

static void
_set_tree_item_selected (ddb_mediasource_source_t *source, const ddb_medialib_item_t *item, int selected) {
    _fake (item)->selected = selected;
}

static int
_is_tree_item_expanded (ddb_mediasource_source_t *source, const ddb_medialib_item_t *item) {
    return _fake (item)->expanded;
}

static void
_set_tree_item_expanded (ddb_mediasource_source_t *source, const ddb_medialib_item_t *item, int expanded) {
    _fake (item)->expanded = expanded;
}

static int
_add_listener (ddb_mediasource_source_t *source, ddb_medialib_listener_t listener, void *user_data) {
    return 0;
}

static void
_remove_listener (ddb_mediasource_source_t *source, int listener_id) {
}

static scriptableItem_t *_presets;

static scriptableItem_t *
_get_queries_scriptable (ddb_mediasource_source_t *source) {
    return _presets;
}

static ddb_mediasource_state_t
_scanner_state (ddb_mediasource_source_t *source) {
    return DDB_MEDIASOURCE_STATE_IDLE;
}

static int
_is_source_enabled (ddb_mediasource_source_t *source) {
    return 1;
}

static DB_mediasource_t _plugin = {
    .create_item_tree = _create_item_tree,
    .free_item_tree = _free_item_tree,
    .is_tree_item_selected = _is_tree_item_selected,
    .set_tree_item_selected = _set_tree_item_selected,
    .is_tree_item_expanded = _is_tree_item_expanded,
    .set_tree_item_expanded = _set_tree_item_expanded,
    .add_listener = _add_listener,
    .remove_listener = _remove_listener,
    .get_queries_scriptable = _get_queries_scriptable,
    .scanner_state = _scanner_state,
    .is_source_enabled = _is_source_enabled,
    .tree_item_get_text = _tree_item_get_text,
    .tree_item_get_track = _tree_item_get_track,
    .tree_item_get_next = _tree_item_get_next,
    .tree_item_get_children = _tree_item_get_children,
    .tree_item_get_children_count = _tree_item_get_children_count,
};

static DB_plugin_t *
_plug_get_for_id (const char *id) {
    return !strcmp (id, "medialib") ? &_plugin.plugin : NULL;
}

/// Takes the place of the application's delegate and of its media library manager
@interface FakeMediaLibraryAppDelegate : NSObject <NSApplicationDelegate>

@property (nonatomic) id mediaLibraryManager;
@property (nonatomic) ddb_mediasource_source_t *source;
@property (nonatomic) scriptableModel_t *model;
@property (nonatomic) NSString *preset;

@end

@implementation FakeMediaLibraryAppDelegate
@end

@interface MediaLibraryOutlineViewController (Tests)

- (IBAction)searchFieldAction:(NSSearchField *)sender;

@end

/// Tests which groups are expanded during and after a search.
@interface MediaLibraryOutlineViewControllerTests : XCTestCase

@property (nonatomic) NSOutlineView *outlineView;
@property (nonatomic) NSSearchField *searchField;
@property (nonatomic) MediaLibraryOutlineViewController *controller;
@property (nonatomic) FakeMediaLibraryAppDelegate *appDelegate;
@property (nonatomic) id<NSApplicationDelegate> savedAppDelegate;

@end

@implementation MediaLibraryOutlineViewControllerTests {
    DB_functions_t *_savedApi;
    DB_functions_t _api;
}

- (void)setUp {
    const FakeItem items[FakeItemCount] = {
        [FakeItemRoot] = { "All Music", -1 },
        [FakeItemFolk] = { "Folk", FakeItemRoot },
        [FakeItemFolkAlbum] = { "Folk Album", FakeItemFolk },
        [FakeItemFolkTrack] = { "Folk Track", FakeItemFolkAlbum },
        [FakeItemJazz] = { "Jazz", FakeItemRoot },
        [FakeItemJazzAlbum] = { "Jazz Album", FakeItemJazz },
        [FakeItemJazzTrack] = { "Jazz Track", FakeItemJazzAlbum },
    };
    memcpy (_items, items, sizeof (items));

    conf_init (); // the controller and the model use the settings
    conf_enable_saving (0);

    _savedApi = deadbeef;
    _api = *deadbeef;
    _api.plug_get_for_id = _plug_get_for_id;
    deadbeef = &_api;

    _presets = scriptableItemAlloc ();
    scriptableItem_t *preset = scriptableItemAlloc ();
    scriptableItemSetPropertyValueForKey (preset, "Genres", "name");
    scriptableItemAddSubItem (_presets, preset);

    self.appDelegate = [FakeMediaLibraryAppDelegate new];
    self.appDelegate.mediaLibraryManager = self.appDelegate;
    self.appDelegate.model = scriptableModelInit (scriptableModelAlloc (), deadbeef, "medialib.testpreset");
    self.savedAppDelegate = NSApplication.sharedApplication.delegate;
    NSApplication.sharedApplication.delegate = self.appDelegate;

    self.outlineView = [[NSOutlineView alloc] initWithFrame:NSMakeRect (0, 0, 300, 600)];
    NSTableColumn *column = [[NSTableColumn alloc] initWithIdentifier:@"TextCell"];
    [self.outlineView addTableColumn:column];
    self.outlineView.outlineTableColumn = column;
    self.searchField = [NSSearchField new];
    self.controller = [[MediaLibraryOutlineViewController alloc] initWithOutlineView:self.outlineView searchField:self.searchField];
    [self runMainQueue];
}

- (void)tearDown {
    self.outlineView.dataSource = nil;
    self.outlineView.delegate = nil;
    self.controller = nil;
    [self runMainQueue];
    NSApplication.sharedApplication.delegate = self.savedAppDelegate;
    scriptableModelFree (self.appDelegate.model);
    self.appDelegate.mediaLibraryManager = nil;
    self.appDelegate = nil;
    scriptableItemFree (_presets);
    _presets = NULL;
    deadbeef = _savedApi;
    conf_free ();
}

/// The controller restores the state of the rows in a block on the main queue
- (void)runMainQueue {
    XCTestExpectation *done = [self expectationWithDescription:@"main queue"];
    dispatch_async (dispatch_get_main_queue (), ^{
        [done fulfill];
    });
    [self waitForExpectations:@[done] timeout:5];
}

- (void)search:(NSString *)text {
    self.searchField.stringValue = text;
    [self.controller searchFieldAction:self.searchField];
    [self runMainQueue];
}

- (NSInteger)rowOf:(NSString *)name {
    for (NSInteger row = 0; row < self.outlineView.numberOfRows; row++) {
        if ([[[self.outlineView itemAtRow:row] stringValue] hasPrefix:name]) {
            return row;
        }
    }
    return -1;
}

- (id)itemOf:(NSString *)name {
    return [self.outlineView itemAtRow:[self rowOf:name]];
}

- (void)test_Search_CollapsedGroups_AllResultsExpanded {
    XCTAssertEqual(self.outlineView.numberOfRows, 3);

    [self search:@"track"];

    XCTAssertEqual(self.outlineView.numberOfRows, FakeItemCount);
}

- (void)test_ClearSearch_CollapsedGroups_CollapsedAgain {
    [self search:@"track"];
    [self search:@""];

    XCTAssertEqual(self.outlineView.numberOfRows, 3);
    XCTAssertFalse(_items[FakeItemFolk].expanded);
    XCTAssertFalse(_items[FakeItemJazzAlbum].expanded);
}

- (void)test_ClearSearch_OneGroupWasExpanded_OnlyThatOneExpanded {
    [self.outlineView expandItem:[self itemOf:@"Folk"]];

    [self search:@"track"];
    [self search:@""];

    XCTAssertEqual(self.outlineView.numberOfRows, 4);
    XCTAssertTrue([self.outlineView isItemExpanded:[self itemOf:@"Folk"]]);
    XCTAssertFalse([self.outlineView isItemExpanded:[self itemOf:@"Jazz"]]);
}

- (void)test_CollapseDuringSearch_GroupWasExpanded_ExpandedAfterSearch {
    [self.outlineView expandItem:[self itemOf:@"Folk"]];

    [self search:@"track"];
    [self.outlineView collapseItem:[self itemOf:@"Folk"]];
    [self search:@""];

    XCTAssertTrue([self.outlineView isItemExpanded:[self itemOf:@"Folk"]]);
}

- (void)test_ExpandWithoutSearch_StateStored {
    [self.outlineView expandItem:[self itemOf:@"Jazz"]];
    XCTAssertTrue(_items[FakeItemJazz].expanded);

    [self.outlineView collapseItem:[self itemOf:@"Jazz"]];
    XCTAssertFalse(_items[FakeItemJazz].expanded);
}

@end
