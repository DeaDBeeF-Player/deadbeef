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

#import <objc/runtime.h>
#import "AddNewFieldWindowController.h"
#import "DdbTableViewRightClickActivate.h"
#import "EditSingleValueWindowController.h"
#import "EditMultipleValuesWindowController.h"
#import "Localization.h"
#import "MediaLibraryItem.h"
#import "TrackPropertiesListViewController.h"
#import "TrackPropertiesMultipleFieldsTableData.h"
#import "TrackPropertiesSingleLineFormatter.h"
#include "utf8.h"
#include "trkproperties_shared.h"

extern DB_functions_t *deadbeef;

static char *
_formatted_title_for_unknown_key(const char *key) {
    size_t l = strlen (key);
    char *title = malloc(l*4);
    title[0] = '<';
    char *t = title + 1;
    const char *p = key;
    while (*p) {
        int32_t size = 0;
        u8_nextchar (p, &size);
        int outsize = u8_toupper((const signed char *)p, size, t);
        t += outsize;
        p += size;
    }
    *t++ = '>';
    *t++ = 0;
    return title;
}

// NOTE: add_field gets called once for each unique key (e.g. Artist or Album),
// which means it will usually contain 10-20 fields
static void
add_field (NSMutableArray<TrackPropertiesListItem *> *store, const char *key, const char *title, int is_prop, DB_playItem_t **tracks, int numtracks) {

    // get all values for each key, convert from 0-separated to '; '-separated, and put into NSArray
    NSMutableArray<NSString *> *values = [NSMutableArray new];
    deadbeef->pl_lock ();
    for (int i = 0; i < numtracks; i++) {
        NSString *value = @"";
        DB_metaInfo_t *meta = deadbeef->pl_meta_for_key (tracks[i], key);
        if (meta && meta->valuesize == 1) {
            meta = NULL;
        }

        if (meta) {
            const char *p = meta->value;
            const char *end = p + meta->valuesize;

            while (p < end) {
                value = [value stringByAppendingString:@(p)];
                p += strlen (p) + 1;
                if (p < end) {
                    value = [value stringByAppendingString:p < end-1 ? @"; " : @";"];
                }
            }
        }
        [values addObject:value];
    }
    deadbeef->pl_unlock ();

    TrackPropertiesListItem *item = [TrackPropertiesListItem new];
    item.title = @(title);
    item.key = @(key);
    item.values = values;
    [store addObject:item];
}

@interface TrackPropertiesListViewController () <NSTableViewDataSource, NSTableViewDelegate, NSMenuDelegate, AddNewFieldWindowControllerDelegate, EditSingleValueWindowControllerDelegate, EditMultipleValuesWindowControllerDelegate>

@property (nonatomic) int iter;
@property (nonatomic) DB_playItem_t **tracks;
@property (nonatomic) int numtracks;
@property (nonatomic) NSUInteger flags;
@property (nonatomic) BOOL hasTypedText;

@property (nonatomic) NSTableView *tableView;

@property (nonatomic) NSMenuItem *editItem;
@property (nonatomic) NSMenuItem *editInPlaceItem;

@property (nonatomic) AddNewFieldWindowController *addNewFieldWindowController;
@property (nonatomic) EditSingleValueWindowController *editSingleValueWindowController;
@property (nonatomic) EditMultipleValuesWindowController *editMultipleValuesWindowController;
@property (nonatomic) TrackPropertiesMultipleFieldsTableData *multipleFieldsTableData;

@property (nonatomic) NSTableColumn *nameColumn;
@property (nonatomic) NSTableColumn *valueColumn;

@end

@implementation TrackPropertiesListViewController

- (void)dealloc {
    [self freeTrackList];
}

- (void)freeTrackList {
    trkproperties_free_track_list (&_tracks, &_numtracks);
    _tracks = NULL;
    _numtracks = 0;
}

- (void)loadFromPlaylist:(ddb_playlist_t *)playlist context:(ddb_action_context_t)context flags:(NSUInteger)flags {
    [self dropEdits];
    self.flags = flags;
    [self freeTrackList];

    if (playlist != NULL) {
        trkproperties_build_track_list_for_ctx (playlist, context, &_tracks, &_numtracks);
    }

    [self reloadData];
}

- (void)loadFromMediaLibraryItems:(NSArray<MediaLibraryItem *> *)mediaLibraryItems flags:(NSUInteger)flags {
    [self dropEdits];
    self.flags = flags;
    [self freeTrackList];

    if (mediaLibraryItems != nil) {
        NSInteger count = mediaLibraryItems.count;
        _tracks = calloc (count, sizeof (DB_playItem_t *));
        _numtracks = 0;

        for (NSInteger i = 0; i < count; i++) {
            ddb_playItem_t *it = mediaLibraryItems[i].playItem;
            if (it) {
                deadbeef->pl_item_ref (it);
                _tracks[_numtracks++] = it;
            }
        }
    }

    [self reloadData];
}

- (void)loadView {
    DdbTableViewRightClickActivate *tableView = [DdbTableViewRightClickActivate new];
    tableView.autoresizingMask = (NSViewWidthSizable | NSViewHeightSizable);
    tableView.columnAutoresizingStyle = NSTableViewLastColumnOnlyAutoresizingStyle;
    tableView.allowsColumnReordering = NO;
    tableView.usesAlternatingRowBackgroundColors = NO;
    tableView.allowsExpansionToolTips = YES;
    tableView.autosaveTableColumns = NO;
    tableView.focusRingType = NSFocusRingTypeNone;

    tableView.backgroundColor = [NSColor controlBackgroundColor];
    tableView.gridColor = [NSColor gridColor];
    tableView.intercellSpacing = NSMakeSize(3, 2);
    tableView.rowHeight = 17.0;
    tableView.selectionHighlightStyle = NSTableViewSelectionHighlightStyleRegular;

    if (@available(macOS 11.0, *)) {
        tableView.style = NSTableViewStyleFullWidth;
    }
    tableView.columnAutoresizingStyle = NSTableViewUniformColumnAutoresizingStyle;
    tableView.allowsMultipleSelection = YES;

    // --- Column 1: Name ---
    NSTableColumn *nameColumn = [[NSTableColumn alloc] initWithIdentifier:@"name"];
    nameColumn.title = _(@"Name");
    nameColumn.resizingMask = NSTableColumnUserResizingMask;
    nameColumn.editable = NO;
    nameColumn.width = 120;
    self.nameColumn = nameColumn;

    // --- Column 2: Value ---
    NSTableColumn *valueColumn = [[NSTableColumn alloc] initWithIdentifier:@"value"];
    valueColumn.title = _(@"Value");
    valueColumn.resizingMask = NSTableColumnUserResizingMask;
    valueColumn.width = 300;
    self.valueColumn = valueColumn;

    valueColumn.editable = (self.flags & TrackPropertiesListFlagEditable) != 0;

    [tableView addTableColumn:nameColumn];
    [tableView addTableColumn:valueColumn];

    // Create scroll view container
    NSScrollView *scrollView = [NSScrollView new];
    scrollView.hasVerticalScroller = YES;
    scrollView.hasHorizontalScroller = YES;
    scrollView.autohidesScrollers = YES;
    scrollView.borderType = NSNoBorder;
    scrollView.documentView = tableView;

    tableView.autosaveName = @"TrackPropertiesTableView";
    tableView.autosaveTableColumns = YES;

    self.tableView = tableView;
    self.tableView.delegate = self;
    self.tableView.dataSource = self;
    self.view = scrollView;


    [self viewDidLoad];
}

- (void)viewDidLoad {
    [super viewDidLoad];
    [self reloadData];
}

- (NSMenu *)createContextMenu {
    NSMenu *menu = [NSMenu new];
    menu.autoenablesItems = NO;

    self.editItem = [menu addItemWithTitle:_(@"Edit") action:@selector(editValueAction:) keyEquivalent:@""];
    self.editItem.target = self;

    self.editInPlaceItem = [menu addItemWithTitle:_(@"Edit in Place") action:@selector(editInPlaceAction:) keyEquivalent:@""];
    self.editInPlaceItem.target = self;

    NSMenuItem *removeItem = [menu addItemWithTitle:_(@"Remove") action:@selector(delete:) keyEquivalent:@""];
    removeItem.target = self;

    NSMenuItem *cropItem = [menu addItemWithTitle:_(@"Crop") action:@selector(editCropAction:) keyEquivalent:@""];
    cropItem.target = self;

    //    [menu addItem:NSMenuItem.separatorItem];
    //
    //    NSMenuItem *cutItem = [menu addItemWithTitle:@"Cut" action:@selector(cutAction:) keyEquivalent:@""];
    //    cutItem.target = self;
    //
    //    NSMenuItem *copyItem = [menu addItemWithTitle:@"Copy" action:@selector(copyAction:) keyEquivalent:@""];
    //    copyItem.target = self;
    //
    //    NSMenuItem *pasteItem = [menu addItemWithTitle:@"Paste" action:@selector(pasteAction:) keyEquivalent:@""];
    //    pasteItem.target = self;

    [menu addItem:NSMenuItem.separatorItem];

    NSMenuItem *capitalizeItem = [menu addItemWithTitle:_(@"Capitalize") action:@selector(editCapitalizeAction:) keyEquivalent:@""];
    capitalizeItem.target = self;

    //    NSMenuItem *cleanUpItem = [menu addItemWithTitle:@"Clean Up" action:@selector(cleanUpAction:) keyEquivalent:@""];
    //    cleanUpItem.target = self;
    //    NSMenuItem *formatFromOtherFieldsItem = [menu addItemWithTitle:@"Format from Other Fields" action:@selector(formatFromOtherFieldsAction:) keyEquivalent:@""];
    //    formatFromOtherFieldsItem.target = self;

    [menu addItem:NSMenuItem.separatorItem];

    NSMenuItem *addMewFieldItem = [menu addItemWithTitle:_(@"Add New Field…") action:@selector(addNewField:) keyEquivalent:@""];
    addMewFieldItem.target = self;

    //    NSMenuItem *pasteFieldsItem = [menu addItemWithTitle:@"Paste Fields" action:@selector(pasteFields:) keyEquivalent:@""];
    //    pasteFieldsItem.target = self;

    //    NSMenuItem *automaticallyFillValuesItem = [menu addItemWithTitle:@"Automatically Fill Values…" action:@selector(automaticallyFillValuesAction:) keyEquivalent:@""];
    //    automaticallyFillValuesItem.target = self;

    return menu;
}

- (void)reloadData {
    BOOL useSmallFont = (self.flags & TrackPropertiesListFlagSmallFont) != 0;
    CGFloat fontSize = useSmallFont ? NSFont.smallSystemFontSize : NSFont.systemFontSize;
    NSFont *font = [NSFont systemFontOfSize:fontSize];
    [self.nameColumn.dataCell setFont:font];
    [self.valueColumn.dataCell setFont:font];
    self.tableView.rowHeight = fontSize + 4;

    [self fillStore];
    // TODO: Handle case when the same table contains both editable and non-editable items
    self.valueColumn.editable = (self.flags & TrackPropertiesListFlagEditable) != 0;
    [self.tableView reloadData];
    if (self.flags & TrackPropertiesListFlagEditable) {
        NSMenu *menu = [self createContextMenu];
        menu.delegate = self;
        self.tableView.menu = menu;
    } else {
        self.tableView.menu = nil;
    }
}

- (void)setIsModified:(BOOL)isModified {
    _isModified = isModified;
    [self.delegate trackPropertiesListViewControllerDidChangeModified:self];
}

- (void)setHasTypedText:(BOOL)hasTypedText {
    if (_hasTypedText == hasTypedText) {
        return;
    }
    _hasTypedText = hasTypedText;
    [self.delegate trackPropertiesListViewControllerDidChangeModified:self];
}

- (void)takeOverTypedText {
    if (self.tableView.editedRow >= 0) {
        [self.tableView.window makeFirstResponder:self.tableView];
    }
}

- (void)abortTableEdit {
    if (self.tableView.editedRow >= 0) {
        [self.tableView abortEditing];
        [self.tableView.window makeFirstResponder:self.tableView];
    }
    self.hasTypedText = NO;
}

// The edits belong to the current tracks, and must not get to the ones which are shown next
- (void)dropEdits {
    if (!(self.flags & TrackPropertiesListFlagEditable)) {
        return;
    }
    [self abortTableEdit];
    [self cancelDialog:self.addNewFieldWindowController];
    [self cancelDialog:self.editSingleValueWindowController];
    [self cancelDialog:self.editMultipleValuesWindowController];
}

- (void)cancelDialog:(NSWindowController *)dialog {
    if (dialog != nil) {
        [dialog.window.sheetParent endSheet:dialog.window returnCode:NSModalResponseCancel];
    }
}

- (void)fillStore {
    if (self.store == nil) {
        self.store = [NSMutableArray new];
    }
    [self.store removeAllObjects];
    if (self.tracks == NULL) {
        return;
    }

    self.isModified = NO;

    deadbeef->pl_lock ();

    if (self.flags & TrackPropertiesListFlagMetadata) {
        if (self.flags & TrackPropertiesListFlagSectionHeaders) {
            TrackPropertiesListItem *item = [TrackPropertiesListItem new];
            item.title = _(@"Metadata");
            item.isSectionTitle = YES;
            [self.store addObject:item];
        }
        [self fillMeta];
    }
    if (self.flags & TrackPropertiesListFlagProperties) {
        if (self.flags & TrackPropertiesListFlagSectionHeaders) {
            TrackPropertiesListItem *item = [TrackPropertiesListItem new];
            item.title = _(@"Properties");
            item.isSectionTitle = YES;
            [self.store addObject:item];
        }
        [self fillProps];
    }

    deadbeef->pl_unlock ();
}

- (void)fillMeta {
    const char **keys = NULL;
    int nkeys = trkproperties_build_key_list (&keys, 0, self.tracks, self.numtracks);

    // add "standard" fields
    for (int i = 0; trkproperties_types[i]; i += 2) {
        add_field (self.store, trkproperties_types[i], _(trkproperties_types[i+1]), 0, self.tracks, self.numtracks);
    }

    // add all other fields
    for (int k = 0; k < nkeys; k++) {
        int i;
        for (i = 0; trkproperties_types[i]; i += 2) {
            if (!strcasecmp (keys[k], trkproperties_types[i])) {
                break;
            }
        }
        if (trkproperties_types[i]) {
            continue;
        }

        char *title = _formatted_title_for_unknown_key(keys[k]);
        add_field (self.store, keys[k], title, 0, self.tracks, self.numtracks);
        free (title);
        title = NULL;
    }
    if (keys) {
        free (keys);
    }
}

- (void)fillProps {
    // hardcoded properties
    for (int i = 0; trkproperties_hc_props[i]; i += 2) {
        add_field (self.store, trkproperties_hc_props[i], _(trkproperties_hc_props[i+1]), 1, self.tracks, self.numtracks);
    }
    // properties
    const char **keys = NULL;
    int nkeys = trkproperties_build_key_list (&keys, 1, self.tracks, self.numtracks);
    for (int k = 0; k < nkeys; k++) {
        int i;
        for (i = 0; trkproperties_hc_props[i]; i += 2) {
            if (!strcasecmp (keys[k], trkproperties_hc_props[i])) {
                break;
            }
        }
        if (trkproperties_hc_props[i]) {
            continue;
        }
        char *title = _formatted_title_for_unknown_key(keys[k] + 1);
        add_field (self.store, keys[k], title, 1, self.tracks, self.numtracks);
        free (title);
        title = NULL;
    }
    if (keys) {
        free (keys);
    }
}

- (NSString *)fieldValueForIndex:(NSInteger)rowIndex store:(NSMutableArray<TrackPropertiesListItem *> *)store isMult:(nullable BOOL *)isMult {
    NSMutableArray<NSString *> *values = store[rowIndex].values;
    // get uniq values
    NSArray *uniq = [NSOrderedSet orderedSetWithArray:values].array;
    NSInteger n = uniq.count;

    NSString *val = n > 1 ? _(@"[Multiple Values] ") : @"";
    for (NSUInteger i = 0; i < uniq.count; i++) {
        val = [val stringByAppendingString:uniq[i]];
        if (i < uniq.count - 1) {
            val = [val stringByAppendingString:@"; "];
        }
    }

    if (isMult != NULL) {
        *isMult = n > 1;
    }

    return val;
}

#pragma mark - Menu item actions

- (IBAction)editValueAction:(id)sender {
    [self takeOverTypedText];

    NSIndexSet *ind = self.tableView.selectedRowIndexes;
    if (ind.count != 1) {
        return; // multiple fields can't be edited at the same time
    }

    NSInteger idx = ind.firstIndex;

    if (self.numtracks != 1) {
        self.editMultipleValuesWindowController = [EditMultipleValuesWindowController new];
        self.editMultipleValuesWindowController.delegate = self;
        (void)self.editMultipleValuesWindowController.window;

        // Allow editing the previous value, if all tracks have the same
        BOOL isMult;
        NSString *value = [self fieldValueForIndex:idx store:self.store isMult:&isMult];
        if (!isMult) {
            self.editMultipleValuesWindowController.multiValueSingle.string = value;
        }
        else {
            self.editMultipleValuesWindowController.multiValueSingle.string = @"";
        }

        NSString *key = self.store[idx].key;
        self.editMultipleValuesWindowController.multiValueFieldName.stringValue =  key.uppercaseString;

        NSMutableArray<NSString *> *fields = [NSMutableArray new];
        NSMutableArray<NSString *> *items = [NSMutableArray new];

        deadbeef->pl_lock ();

        char *item_tf = deadbeef->tf_compile ("%title%[ // %track artist%]");

        ddb_tf_context_t ctx;
        memset (&ctx, 0, sizeof (ctx));

        ctx._size = sizeof (ctx);
        ctx.plt = NULL;
        ctx.idx = -1;
        ctx.id = -1;

        fields = self.store[idx].values;

        for (int i = 0; i < self.numtracks; i++) {
            char item[1000];
            ctx.it = self.tracks[i];
            deadbeef->tf_eval(&ctx, item_tf, item, sizeof (item));
            [items addObject:@(item)];
        }
        deadbeef->pl_unlock ();
        deadbeef->tf_free (item_tf);

        self.multipleFieldsTableData = [TrackPropertiesMultipleFieldsTableData new];
        self.multipleFieldsTableData.fields = [[NSMutableArray alloc] initWithArray:fields copyItems:NO];
        self.multipleFieldsTableData.items = items;
        self.editMultipleValuesWindowController.multiValueTableView.delegate = self.multipleFieldsTableData;
        self.editMultipleValuesWindowController.multiValueTableView.dataSource = self.multipleFieldsTableData;
        [self.editMultipleValuesWindowController.multiValueTableView reloadData];
        [self.view.window beginSheet:self.editMultipleValuesWindowController.window completionHandler:^(NSModalResponse returnCode) {
        }];
        return;
    }

    self.editSingleValueWindowController = [EditSingleValueWindowController new];
    self.editSingleValueWindowController.delegate = self;
    (void)self.editSingleValueWindowController.window;

    self.editSingleValueWindowController.fieldName.stringValue =  ((NSString *)self.store[idx].key).uppercaseString;
    self.editSingleValueWindowController.fieldValue.string =  self.store[idx].values[0];

    [self.view.window beginSheet:self.editSingleValueWindowController.window completionHandler:^(NSModalResponse returnCode) {
    }];
}

- (IBAction)editInPlaceAction:(id)sender {
    NSIndexSet *ind = self.tableView.selectedRowIndexes;
    if (ind.count != 1) {
        return; // multiple fields can't be edited at the same time
    }

    NSInteger idx = ind.firstIndex;

    [self.tableView editColumn:1 row:idx withEvent:nil select:YES];
}

- (void)setSameValuesForIndex:(NSUInteger)idx value:(NSString *)value {
    NSMutableArray<NSString *> *values = self.store[idx].values;
    for (NSUInteger i = 0; i < values.count; i++) {
        values[i] = value;
    }
}

- (IBAction)delete:(id)sender {
    [self takeOverTypedText];

    NSIndexSet *ind = self.tableView.selectedRowIndexes;

    [ind enumerateIndexesUsingBlock:^(NSUInteger idx, BOOL *stop) {
        [self setSameValuesForIndex:(int)idx value:@""];
        self.isModified = YES;
    }];

    if (self.isModified) {
        [self.tableView reloadData];
    }
}

- (IBAction)editCropAction:(id)sender {
    [self takeOverTypedText];

    NSIndexSet *ind = self.tableView.selectedRowIndexes;

    for (NSUInteger i = 0; i < self.store.count; i++) {
        if (![ind containsIndex:i]) {
            [self setSameValuesForIndex:i value:@""];
            self.isModified = YES;
        }
    }

    if (self.isModified) {
        [self.tableView reloadData];
    }
}

- (IBAction)editCapitalizeAction:(id)sender {
    [self takeOverTypedText];

    NSIndexSet *ind = self.tableView.selectedRowIndexes;

    for (NSUInteger i = 0; i < self.store.count; i++) {
        if ([ind containsIndex:i]) {
            NSMutableArray<NSString *> *values = self.store[i].values;
            for (NSUInteger n = 0; n < values.count; n++) {
                values[n] =  values[n].uppercaseString;
            }
            self.isModified = YES;
        }
    }

    if (self.isModified) {
        [self.tableView reloadData];
    }
}

- (IBAction)addNewField:(id)sender {
    [self takeOverTypedText];

    self.addNewFieldWindowController = [AddNewFieldWindowController new];
    self.addNewFieldWindowController.delegate = self;

    [self.view.window beginSheet:self.addNewFieldWindowController.window completionHandler:^(NSModalResponse returnCode) {
        if (returnCode != NSModalResponseOK) {
            return;
        }

        NSString *key = self.addNewFieldWindowController.fieldName;

        char *title = _formatted_title_for_unknown_key(key.UTF8String);
        add_field (self.store, key.UTF8String, title, 0, self.tracks, self.numtracks);
        free (title);
        title = NULL;
        self.isModified = YES;
        [self.tableView reloadData];
    }];
}

#pragma mark - NSTableViewDataSource

- (NSInteger)numberOfRowsInTableView:(NSTableView *)aTableView {
    return (NSInteger)self.store.count;
}

- (id)tableView:(NSTableView *)aTableView objectValueForTableColumn:(NSTableColumn *)aTableColumn row:(NSInteger)rowIndex {
    NSMutableArray<TrackPropertiesListItem *> *store = self.store;
    if (self.store == nil) {
        return nil;
    }

    TrackPropertiesListItem *item = store[rowIndex];

    if ([aTableColumn.identifier isEqualToString:@"name"]) {
        NSString *title = item.title;
        if (item.isSectionTitle) {
            BOOL useSmallFont = (self.flags & TrackPropertiesListFlagSmallFont) != 0;
            NSDictionary *attributes = @{
                NSFontAttributeName: [NSFont boldSystemFontOfSize:useSmallFont ? NSFont.smallSystemFontSize : NSFont.systemFontSize],
            };
            return [[NSAttributedString alloc] initWithString:title attributes:attributes];
        }
        if (self.flags & TrackPropertiesListFlagSectionHeaders) {
            title = [@"  " stringByAppendingString:title];
        }
        return title;
    }
    else if ([aTableColumn.identifier isEqualToString:@"value"]) {
        return [self fieldValueForIndex:rowIndex store:store isMult:NULL];
    }
    return nil;
}

- (void)tableView:(NSTableView *)aTableView setObjectValue:(id)anObject forTableColumn:(NSTableColumn *)aTableColumn row:(NSInteger)rowIndex {
    if (self.store == nil) {
        return;
    }

    // The edit of differing values starts with an empty text, so an empty result means that nothing was typed.
    // The shown text is not a value, and is never stored.
    BOOL isMult;
    NSString *shownValue = [self fieldValueForIndex:rowIndex store:self.store isMult:&isMult];
    NSString *newValue = anObject ?: @"";
    if ([newValue isEqualToString:shownValue] || (isMult && newValue.length == 0)) {
        return;
    }

    [self setSameValuesForIndex:rowIndex value:newValue];
    self.isModified = YES;
}

#pragma mark - NSTableViewDelegate

// The edit of a "multiple values" cell starts with an empty text, see tableView:setObjectValue:forTableColumn:row:
- (void)tableView:(NSTableView *)aTableView willDisplayCell:(id)aCell forTableColumn:(NSTableColumn *)aTableColumn row:(NSInteger)rowIndex {
    NSMutableArray *store = self.store;
    if (store == nil) {
        return;
    }

    if([aTableColumn.identifier isEqualToString:@"value"]){
        BOOL isMult;
        [self fieldValueForIndex:rowIndex store:store isMult:&isMult];
        TrackPropertiesSingleLineFormatter *formatter = [TrackPropertiesSingleLineFormatter new];
        formatter.startsEditingEmpty = isMult;
        ((NSTextFieldCell *)aCell).formatter = formatter;
    }
}

// Esc while a value is being edited in the table cancels the edit only; the dialog's Cancel button (key equivalent Esc)
// would close the whole dialog otherwise. The next Esc then closes the dialog.
- (BOOL)control:(NSControl *)control textView:(NSTextView *)textView doCommandBySelector:(SEL)commandSelector {
    // (sel_isEqual, not ==: selectors of different shared objects are not the same pointer with the GNUstep runtime)
    if (sel_isEqual(commandSelector, @selector(cancelOperation:)) && self.tableView.editedRow >= 0) {
        [self abortTableEdit];
        return YES;
    }
    return NO;
}

- (void)controlTextDidChange:(NSNotification *)notification {
    self.hasTypedText = YES;
}

// (sent before tableView:setObjectValue:forTableColumn:row:)
- (void)controlTextDidEndEditing:(NSNotification *)notification {
    if (!self.hasTypedText) {
        return;
    }
    _hasTypedText = NO;
    // The delegate is told after the value was set. A click on its Apply button may have ended the edit (on Windows
    // a pressed button takes the focus), and the button would lose the click if it was disabled in the meantime.
    dispatch_async (dispatch_get_main_queue (), ^{
        [self.delegate trackPropertiesListViewControllerDidChangeModified:self];
    });
}

#pragma mark - NSMenuDelegate

- (void)menuNeedsUpdate:(NSMenu *)menu {
    self.editItem.enabled = self.tableView.selectedRowIndexes.count == 1;
    self.editInPlaceItem.enabled = self.tableView.selectedRowIndexes.count == 1;
}

#pragma mark - AddNewFieldWindowControllerDelegate

- (BOOL)addNewFieldAlreadyExists:(NSString *)newFieldName {
    for (NSUInteger i = 0; i < self.store.count; i++) {
        if (NSOrderedSame == [newFieldName caseInsensitiveCompare:self.store[i].key]) {
            return YES;
        }
    }
    return NO;
}

- (void)addNewFieldDidEndWithResponse:(NSModalResponse)response {
    [self.view.window endSheet:self.addNewFieldWindowController.window returnCode:response];
}

#pragma mark - EditSingleValueWindowControllerDelegate

- (void)editSingleValueDidEndWithResponse:(NSModalResponse)response {
    if (response == NSModalResponseOK) {
        NSIndexSet *ind = self.tableView.selectedRowIndexes;
        NSInteger idx = ind.firstIndex;
        if (![self.store[idx].values[0] isEqualToString:(self.editSingleValueWindowController.fieldValue).string]) {
            self.store[idx].values[0] = (self.editSingleValueWindowController.fieldValue).string;
            [self.tableView reloadData];
            self.isModified = YES;
        }
    }

    [NSApp endSheet:self.editSingleValueWindowController.window];
}

#pragma mark - EditMultipleValuesWindowControllerDelegate

- (void)editMultipleValuedDidEndWithResponse:(NSModalResponse)response {
    if (response == NSModalResponseOK) {
        NSIndexSet *ind = self.tableView.selectedRowIndexes;
        NSInteger idx = ind.firstIndex;

        if ([(self.editMultipleValuesWindowController.multiValueTabView).selectedTabViewItem.identifier isEqualToString:@"singleValue"]) {
            // For differing values the text is empty at first, so an empty one means that nothing was typed
            BOOL isMult;
            NSString *oldValue = [self fieldValueForIndex:idx store:self.store isMult:&isMult];
            NSString *value = [(self.editMultipleValuesWindowController.multiValueSingle).string copy];
            if (![value isEqualToString:isMult ? @"" : oldValue]) {
                [self setSameValuesForIndex:idx value:value];
                self.isModified = YES;
            }
        }
        else if (![self.store[idx].values isEqualToArray:self.multipleFieldsTableData.fields]) {
            self.store[idx].values = [[NSMutableArray alloc] initWithArray:self.multipleFieldsTableData.fields copyItems:NO];
            self.isModified = YES;
        }

        [self.tableView reloadData];
    }
    [self.view.window endSheet:self.editMultipleValuesWindowController.window returnCode:response];
}

@end
