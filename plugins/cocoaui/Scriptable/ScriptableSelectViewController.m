//
//  SciptableSelectViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 4/24/19.
//  Copyright © 2019 Oleksiy Yakovenko. All rights reserved.
//

#import "Localization.h"
#import "ScriptableSelectViewController.h"
#import "ScriptableNodeEditorWindowController.h"
#include "scriptable/scriptable_localized.h"

@interface ScriptableSelectViewController () <ScriptableItemDelegate> {
    scriptableModelAPI_t *_modelAPI;
    int64_t _modelListenerId;
    BOOL _updatingModel;
}

@property (weak) IBOutlet NSPopUpButton *nameList;
@property (weak) IBOutlet NSButton *browseButton;
@property (nonatomic) ScriptableNodeEditorWindowController *nodeEditorWindowController;

@end

@implementation ScriptableSelectViewController

@synthesize scriptableModel = _scriptableModel;

- (void)loadView {
    NSView *rootView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 253, 21)];
    rootView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;

    NSPopUpButton *nameList = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    nameList.translatesAutoresizingMaskIntoConstraints = NO;
    nameList.target = self;
    nameList.action = @selector(nameSelectedAction:);
    [nameList setContentHuggingPriority:249 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [nameList setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *browseButton = [NSButton buttonWithImage:[NSImage imageNamed:NSImageNameListViewTemplate] target:self action:@selector(browseButtonAction:)];
    browseButton.translatesAutoresizingMaskIntoConstraints = NO;
    browseButton.bezelStyle = NSBezelStyleRegularSquare;
    browseButton.bordered = NO;
    browseButton.imagePosition = NSImageOnly;
    browseButton.imageScaling = NSImageScaleProportionallyDown;
    [browseButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    [rootView addSubview:nameList];
    [rootView addSubview:browseButton];

    [NSLayoutConstraint activateConstraints:@[
        [nameList.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor],
        [nameList.centerYAnchor constraintEqualToAnchor:rootView.centerYAnchor],
        [nameList.heightAnchor constraintEqualToConstant:21],

        [browseButton.leadingAnchor constraintEqualToAnchor:nameList.trailingAnchor constant:8],
        [browseButton.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor],
        [browseButton.centerYAnchor constraintEqualToAnchor:rootView.centerYAnchor],
        [browseButton.heightAnchor constraintEqualToConstant:21],
    ]];

    self.nameList = nameList;
    self.browseButton = browseButton;
    self.view = rootView;
}

- (void)setDataSource:(ScriptableTableDataSource *)dataSource {
    _dataSource = dataSource;
    [self reloadData];
}

- (IBAction)nameSelectedAction:(NSPopUpButton *)sender {
    [self updateModelFromCurrent];
    scriptableItem_t *item = self.selectedItem;
    if (item != NULL) {
        [self.delegate scriptableSelectItemSelected:item];
    }
}

- (void)initNodeEditorWindowController {
    self.nodeEditorWindowController = [ScriptableNodeEditorWindowController new];
    self.nodeEditorWindowController.dataSource = self.dataSource;
    self.nodeEditorWindowController.delegate = self;
    self.nodeEditorWindowController.errorViewer = self.errorViewer;
}

- (IBAction)browseButtonAction:(id)sender {
    [self initNodeEditorWindowController];

    [self.view.window beginSheet:self.nodeEditorWindowController.window completionHandler:^(NSModalResponse returnCode) {
    }];
}

- (void)reloadData {
    if (self.dataSource == nil) {
        return;
    }
    NSInteger index = self.indexOfSelectedItem;
    NSString *title = self.nameList.titleOfSelectedItem;

    // The selected item can have another index now
    NSInteger newIndex = -1;

    [self.nameList removeAllItems];
    for (scriptableItem_t *c = scriptableItemChildren(self.dataSource.scriptable); c; c = scriptableItemNext(c)) {
        const char *name = scriptableItemLocalizedName(c);
        if (name) {
            [self.nameList addItemWithTitle:@(name)];
            if (newIndex == -1 && [@(name) isEqualToString:title]) {
                newIndex = self.nameList.numberOfItems - 1;
            }
        }
    }

    // If it was renamed, it is still at its index; if it was removed, the next one takes its place, or the previous one
    // at the end of the list
    if (newIndex == -1) {
        newIndex = MIN (index, self.nameList.numberOfItems - 1);
    }
    if (newIndex != -1) {
        [self.nameList selectItemAtIndex:newIndex];
    }
}

- (NSInteger)indexOfSelectedItem {
    return self.nameList.indexOfSelectedItem;
}

- (scriptableItem_t *)selectedItem {
    NSInteger index = self.indexOfSelectedItem;
    if (index == -1) {
        return NULL;
    }
    return scriptableItemChildAtIndex(self.dataSource.scriptable, (unsigned int)index);
}

- (void)selectItem:(scriptableItem_t *)item {
    int index = scriptableItemIndexOfChild(self.dataSource.scriptable, item);
    if (index != -1) {
        [self.nameList selectItemAtIndex:index];
    }
}

- (void)updateCurrentFromModel {
    if (_scriptableModel == NULL) {
        return;
    }
    char *preset = _modelAPI->get_active_name (_scriptableModel);
    scriptableItem_t *currentPreset = scriptableItemSubItemForName (self.dataSource.scriptable, preset);
    if (currentPreset != NULL) {
        [self selectItem:currentPreset];
    }
    free (preset);
}

- (void)updateModelFromCurrent {
    if (_scriptableModel == NULL) {
        return;
    }

    scriptableItem_t *item = self.selectedItem;

    const char *name = "";
    if (item != NULL) {
        name = scriptableItemPropertyValueForKey (item, "name");
    }
    _updatingModel = YES;
    _modelAPI->set_active_name (_scriptableModel, name);
    _updatingModel = NO;
}

static void
_model_listener (struct scriptableModel_t *model, void *user_data) {
    ScriptableSelectViewController *self = (__bridge ScriptableSelectViewController *)user_data;
    [self modelListener];
}

- (void)modelListener {
    if (_updatingModel) {
        return;
    }

    [self updateCurrentFromModel];
}

- (scriptableModel_t *)scriptableModel {
    return _scriptableModel;
}

- (void)setScriptableModel:(scriptableModel_t *)scriptableModel {
    if (_scriptableModel != NULL) {
        _modelAPI->remove_listener (_scriptableModel, self->_modelListenerId);
        _modelListenerId = 0;
        _modelAPI = NULL;
    }

    _scriptableModel = scriptableModel;

    if (scriptableModel != NULL) {
        _modelAPI = scriptableModelGetAPI (scriptableModel);
        _modelListenerId = _modelAPI->add_listener (scriptableModel, _model_listener, (__bridge void *)self);

        [self updateCurrentFromModel];
    }
}

#pragma mark - ScriptableItemDelegate

- (void)scriptableItemDidChange:(scriptableItem_t *)scriptable change:(ScriptableItemChange)change {
    // The list and the selection first: the index of the selected item is that from before the change
    [self reloadData];
    [self updateModelFromCurrent];
    [self.delegate scriptableItemDidChange:scriptable change:change];
}

@end
