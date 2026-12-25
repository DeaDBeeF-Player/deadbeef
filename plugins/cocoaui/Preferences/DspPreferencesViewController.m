//
//  DspPreferencesViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/26/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "DspPreferencesViewController.h"
#import "Localization.h"
#import "ScriptableErrorViewer.h"
#import "ScriptableTableDataSource.h"
#import "ScriptableSelectViewController.h"
#import "ScriptableNodeEditorViewController.h"
#include "scriptable_dsp.h"
#include "pluginsettings.h"
#include <deadbeef/deadbeef.h>

extern DB_functions_t *deadbeef;

@interface DspPreferencesViewController () <ScriptableNodeEditorCustomButtonsInitializer, ScriptableSelectDelegate>

@property (weak) IBOutlet NSView *dspPresetSelectorContainer;
@property (weak) IBOutlet NSView *dspNodeEditorContainer;

@property (nonatomic) ScriptableSelectViewController *dspSelectViewController;
@property (nonatomic) ScriptableNodeEditorViewController *dspNodeEditorViewController;

@property (nonatomic) ScriptableTableDataSource *dspChainDataSource;
@property (nonatomic) ScriptableTableDataSource *dspPresetsDataSource;

//@property (nonatomic) scriptableItem_t *currentDspChain;

@property (strong) IBOutlet NSPanel *dspPresetNamePanel;
@property (weak) IBOutlet NSTextField *dspPresetNameTextField;

@property (nonatomic) scriptableItem_t *currentDspChain; // owned by this object, must be freed
@property (nonatomic) BOOL takingOverPlayingChain; // the list gets the playing chain, which must not be set again

@end

@implementation DspPreferencesViewController

- (void)loadView {
    NSView *root = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 520, 238)];
    root.identifier = @"DSP";

    NSTextField *activeChainLabel = [NSTextField labelWithString:_(@"This is the active DSP chain. Changes here affect playback immediately.")];
    activeChainLabel.translatesAutoresizingMaskIntoConstraints = NO;
    activeChainLabel.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];
    activeChainLabel.textColor = NSColor.secondaryLabelColor;
    // A long translation must not make the window wider
    activeChainLabel.lineBreakMode = NSLineBreakByTruncatingTail;
    [activeChainLabel setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSView *nodeEditorContainer = [[NSView alloc] initWithFrame:NSMakeRect(20, 52, 480, 150)];
    nodeEditorContainer.translatesAutoresizingMaskIntoConstraints = NO;
    self.dspNodeEditorContainer = nodeEditorContainer;

    NSTextField *presetLabel = [NSTextField labelWithString:_(@"DSP preset:")];
    presetLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [presetLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSView *presetSelectorContainer = [[NSView alloc] initWithFrame:NSMakeRect(101, 20, 399, 24)];
    presetSelectorContainer.translatesAutoresizingMaskIntoConstraints = NO;
    self.dspPresetSelectorContainer = presetSelectorContainer;

    [root addSubview:activeChainLabel];
    [root addSubview:nodeEditorContainer];
    [root addSubview:presetLabel];
    [root addSubview:presetSelectorContainer];

    [NSLayoutConstraint activateConstraints:@[
        [activeChainLabel.topAnchor constraintEqualToAnchor:root.topAnchor constant:16],
        [activeChainLabel.leadingAnchor constraintEqualToAnchor:nodeEditorContainer.leadingAnchor],
        [activeChainLabel.trailingAnchor constraintLessThanOrEqualToAnchor:nodeEditorContainer.trailingAnchor],

        [nodeEditorContainer.topAnchor constraintEqualToAnchor:activeChainLabel.bottomAnchor constant:6],
        [nodeEditorContainer.leadingAnchor constraintEqualToAnchor:root.leadingAnchor constant:20],
        [nodeEditorContainer.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-20],
        [nodeEditorContainer.heightAnchor constraintEqualToConstant:150],

        [presetSelectorContainer.topAnchor constraintEqualToAnchor:nodeEditorContainer.bottomAnchor constant:8],
        [presetSelectorContainer.leadingAnchor constraintEqualToAnchor:presetLabel.trailingAnchor constant:8],
        [presetSelectorContainer.trailingAnchor constraintEqualToAnchor:nodeEditorContainer.trailingAnchor],
        [presetSelectorContainer.heightAnchor constraintEqualToConstant:24],
        [presetSelectorContainer.bottomAnchor constraintEqualToAnchor:root.bottomAnchor constant:-20],

        [presetLabel.leadingAnchor constraintEqualToAnchor:root.leadingAnchor constant:20],
        [presetLabel.centerYAnchor constraintEqualToAnchor:presetSelectorContainer.centerYAnchor],
    ]];

    // Name new preset sheet panel
    NSPanel *panel = [[NSPanel alloc] initWithContentRect:NSMakeRect(0, 0, 453, 71)
                                                styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable | NSWindowStyleMaskUtilityWindow
                                                  backing:NSBackingStoreBuffered
                                                    defer:YES];
    panel.title = _(@"New Preset");
    panel.releasedWhenClosed = NO;
    panel.hidesOnDeactivate = YES;
    NSView *panelContent = panel.contentView;

    NSTextField *newPresetLabel = [NSTextField labelWithString:_(@"Name:")];
    newPresetLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [newPresetLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *nameField = [NSTextField textFieldWithString:@""];
    nameField.translatesAutoresizingMaskIntoConstraints = NO;
    self.dspPresetNameTextField = nameField;

    NSButton *cancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(presetNameCancel:)];
    cancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    cancelButton.keyEquivalent = @"\033";

    NSButton *okButton = [NSButton buttonWithTitle:_(@"OK") target:self action:@selector(presetNameOK:)];
    okButton.translatesAutoresizingMaskIntoConstraints = NO;
    okButton.keyEquivalent = @"\r";

    [panelContent addSubview:newPresetLabel];
    [panelContent addSubview:nameField];
    [panelContent addSubview:cancelButton];
    [panelContent addSubview:okButton];

    [NSLayoutConstraint activateConstraints:@[
        [nameField.topAnchor constraintEqualToAnchor:panelContent.topAnchor constant:20],
        [newPresetLabel.leadingAnchor constraintEqualToAnchor:panelContent.leadingAnchor constant:29],
        [newPresetLabel.firstBaselineAnchor constraintEqualToAnchor:nameField.firstBaselineAnchor],
        [nameField.leadingAnchor constraintEqualToAnchor:newPresetLabel.trailingAnchor constant:8],
        [nameField.trailingAnchor constraintEqualToAnchor:panelContent.trailingAnchor constant:-20],

        [okButton.topAnchor constraintEqualToAnchor:nameField.bottomAnchor constant:8],
        [okButton.trailingAnchor constraintEqualToAnchor:nameField.trailingAnchor],
        [okButton.bottomAnchor constraintEqualToAnchor:panelContent.bottomAnchor constant:-10],
        [cancelButton.topAnchor constraintEqualToAnchor:okButton.topAnchor],
        [okButton.leadingAnchor constraintEqualToAnchor:cancelButton.trailingAnchor constant:12],
    ]];

    self.dspPresetNamePanel = panel;
    self.view = root;
}

- (void)setCurrentDspChain:(scriptableItem_t *)currentDspChain {
    if (_currentDspChain) {
        scriptableItemFree(_currentDspChain);
    }
    _currentDspChain = currentDspChain;
}

- (void)dealloc {
    self.currentDspChain = nil; // required because of the setter
    [NSNotificationCenter.defaultCenter removeObserver:self];
}

- (void)viewDidLoad {
    [super viewDidLoad];
    // Do view setup here.

    // dsp
    _currentDspChain = scriptableDspPresetFromDspChain (deadbeef->streamer_get_dsp_chain ());
    self.dspChainDataSource = [ScriptableTableDataSource dataSourceWithScriptable:_currentDspChain];

    self.dspPresetsDataSource = [ScriptableTableDataSource dataSourceWithScriptable:scriptableDspRoot(deadbeef->get_shared_scriptable_root())];

    // preset list and browse button
    self.dspSelectViewController = [ScriptableSelectViewController new];
    self.dspSelectViewController.delegate = self;
    self.dspSelectViewController.view.frame = _dspPresetSelectorContainer.bounds;
    [_dspPresetSelectorContainer addSubview:self.dspSelectViewController.view];
    self.dspSelectViewController.errorViewer = ScriptableErrorViewer.sharedInstance;
    self.dspSelectViewController.dataSource = self.dspPresetsDataSource;

    // current dsp chain node list / editor
    self.dspNodeEditorViewController = [ScriptableNodeEditorViewController new];
    self.dspNodeEditorViewController.scriptableNodeEditorDelegate = self;
    self.dspNodeEditorViewController.dataSource = self.dspChainDataSource;
    self.dspNodeEditorViewController.delegate = self;
    self.dspNodeEditorViewController.view.frame = _dspNodeEditorContainer.bounds;
    [_dspNodeEditorContainer addSubview:self.dspNodeEditorViewController.view];

    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(dspChainDidChange:) name:@"DSPChainDidChange" object:nil];
}

- (void)dspChainDidChange:(NSNotification *)notification {
    // Posted by the EQ window, and by this object for the EQ window.
    if (notification.object == self) {
        return;
    }
    ddb_dsp_context_t *chain = deadbeef->streamer_get_dsp_chain ();
    if (!scriptableDspPresetUpdateFromDspChain (self.currentDspChain, chain)) {
        [self.dspNodeEditorViewController updateItemValues];
        return;
    }

    // Other plugins than in the list, e.g. the equalizer which the streamer adds after it was removed from the list
    scriptableItem_t *newDspChain = scriptableDspPresetFromDspChain (chain);
    self.takingOverPlayingChain = YES;
    self.dspChainDataSource.scriptable = newDspChain;
    self.takingOverPlayingChain = NO;
    self.currentDspChain = newDspChain; // frees the previous one, which the data source must not use anymore
    [self.dspNodeEditorViewController reloadData];
}

#pragma mark - ScriptableNodeEditorCustomButtonsInitializer

- (void)scriptableNodeEditorCustomButtonsInitializer:(ScriptableNodeEditorViewController *)controller initButtonsInSegmentedControl:(NSSegmentedControl *)segmentedControl {
    segmentedControl.segmentCount = 1;
    [segmentedControl setLabel:_(@"Save as Preset") forSegment:0];
    segmentedControl.target = self;
    segmentedControl.action = @selector(segmentedControlAction:);
}

- (void)segmentedControlAction:(NSSegmentedControl *)sender {
    [self.view.window beginSheet:self.dspPresetNamePanel completionHandler:^(NSModalResponse returnCode) {
        if (returnCode == NSModalResponseOK) {
            const char *name = self.dspPresetNameTextField.stringValue.UTF8String;
            scriptableItem_t *preset = scriptableItemClone (self.dspChainDataSource.scriptable);
            scriptableItem_t *presets = scriptableDspRoot(deadbeef->get_shared_scriptable_root());
            scriptableItemSetUniqueNameUsingPrefixAndRoot(preset, name, presets);
            scriptableItemAddSubItem(presets, preset);
            [self.dspSelectViewController reloadData];
        }
    }];
}

- (IBAction)presetNameOK:(id)sender {
    const char *name = self.dspPresetNameTextField.stringValue.UTF8String;
    if (scriptableItemContainsSubItemWithName(scriptableDspRoot(deadbeef->get_shared_scriptable_root()), name)) {
        [ScriptableErrorViewer.sharedInstance displayDuplicateNameError];
        return;
    }
    if (!scriptableItemIsSubItemNameAllowed(scriptableDspRoot(deadbeef->get_shared_scriptable_root()), name)) {
        [ScriptableErrorViewer.sharedInstance displayInvalidNameError];
        return;
    }

    [self.view.window endSheet:self.dspPresetNamePanel returnCode:NSModalResponseOK];
}

- (IBAction)presetNameCancel:(id)sender {
    [self.view.window endSheet:self.dspPresetNamePanel returnCode:NSModalResponseCancel];
}

#pragma mark - ScriptableItemDelegate

// NOTE this method is reused for 2 different delegates
- (void)scriptableItemDidChange:(scriptableItem_t *)scriptable change:(ScriptableItemChange)change {
    if (scriptableItemIndexOfChild(self.dspChainDataSource.scriptable, scriptable) >= 0) {
        // A parameter or the on/off state of one plugin: the playing chain already has it, only the EQ window must know.
        [NSNotificationCenter.defaultCenter postNotificationName:@"DSPChainDidChange" object:self];
    }
    else if (scriptable == self.dspChainDataSource.scriptable) {
        if (self.takingOverPlayingChain) {
            return;
        }
        // create dsp chain from the new state
        ddb_dsp_context_t *chain = scriptableDspConfigToDspChain (self.dspChainDataSource.scriptable);
        deadbeef->streamer_set_dsp_chain (chain);
        deadbeef->dsp_preset_free (chain);
    }
    else if (scriptable == self.dspPresetsDataSource.scriptable) { // list of presets changed
        [self.dspSelectViewController reloadData];
    }
}

#pragma mark - ScriptableSelectDelegate

- (void)scriptableSelectItemSelected:(nonnull scriptableItem_t *)item {
    // Not a clone of the preset: the current chain must have no name, otherwise its changes are saved to the file of the
    // preset, and don't reach the playing chain.
    ddb_dsp_context_t *chain = scriptableDspConfigToDspChain (item);

    // The streamer adds a disabled equalizer to a chain which has none. The changes of the properties are matched to the
    // playing chain by position, so this chain needs it as well.
    DB_dsp_t *equalizer = (DB_dsp_t *)deadbeef->plug_get_for_id ("supereq");
    ddb_dsp_context_t *node = chain;
    while (node != NULL && node->plugin != equalizer) {
        node = node->next;
    }
    if (equalizer != NULL && node == NULL) {
        node = equalizer->open ();
        node->enabled = 0;
        node->next = chain;
        chain = node;
    }

    scriptableItem_t *newDspChain = scriptableDspPresetFromDspChain (chain);
    deadbeef->dsp_preset_free (chain);

    self.dspChainDataSource.scriptable = newDspChain; // this also sets the playing chain
    self.currentDspChain = newDspChain; // frees the previous one, which the data source must not use anymore
    [self.dspNodeEditorViewController reloadData];
}

#pragma mark -

@end
