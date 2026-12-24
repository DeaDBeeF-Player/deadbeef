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

#include <deadbeef/deadbeef.h>
#include <stdlib.h>
#include "../shellexec/shellexec.h"
#import "Localization.h"
#import "ShellExecWindowController.h"

extern DB_functions_t *deadbeef;

static Shx_plugin_t *
shellexec_plugin (void) {
    Shx_plugin_t *plugin = (Shx_plugin_t *)deadbeef->plug_get_for_id ("shellexec");
    if (plugin == NULL || plugin->misc.plugin.version_major != 1 || plugin->misc.plugin.version_minor < 1) {
        return NULL;
    }
    return plugin;
}

@interface ShellExecWindowController () <NSTableViewDataSource, NSTableViewDelegate>

@property (nonatomic) NSTableView *tableView;
@property (nonatomic) NSButton *removeButton;
@property (nonatomic) NSButton *editButton;

// The commands shown in the table: NSValue with a Shx_action_t pointer, in the order of the plugin's list
@property (nonatomic) NSArray<NSValue *> *commands;

// The edit sheet. editedAction is NULL when a new command is being added.
@property (nonatomic) NSWindow *editSheet;
@property (nonatomic) Shx_action_t *editedAction;
@property (nonatomic) NSTextField *nameField;
@property (nonatomic) NSTextField *titleField;
@property (nonatomic) NSTextField *commandField;
@property (nonatomic) NSButton *singleCheck;
@property (nonatomic) NSButton *multipleCheck;
@property (nonatomic) NSButton *localCheck;
@property (nonatomic) NSButton *remoteCheck;
@property (nonatomic) NSButton *commonCheck;

@end

@implementation ShellExecWindowController

+ (BOOL)isAvailable {
    return shellexec_plugin () != NULL;
}

- (NSNibName)windowNibName {
    return @"";
}

#pragma mark - Window

- (void)loadWindow {
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskResizable;
    NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect (0, 0, 420, 360)
                                                   styleMask:styleMask
                                                     backing:NSBackingStoreBuffered
                                                       defer:NO];
    window.title = _(@"Custom Shell Commands");
    window.releasedWhenClosed = NO;
    window.minSize = NSMakeSize (320, 240);

    NSView *contentView = window.contentView;

    NSTableView *tableView = [NSTableView new];
    NSTableColumn *column = [[NSTableColumn alloc] initWithIdentifier:@"Title"];
    column.title = _(@"Title");
    column.resizingMask = NSTableColumnAutoresizingMask;
    [tableView addTableColumn:column];
    tableView.dataSource = self;
    tableView.delegate = self;
    tableView.target = self;
    tableView.doubleAction = @selector(editAction:);
    tableView.allowsMultipleSelection = NO;

    NSScrollView *scrollView = [NSScrollView new];
    scrollView.translatesAutoresizingMaskIntoConstraints = NO;
    scrollView.hasVerticalScroller = YES;
    scrollView.borderType = NSBezelBorder;
    scrollView.documentView = tableView;

    NSButton *addButton = [NSButton buttonWithTitle:_(@"Add") target:self action:@selector(addAction:)];
    NSButton *removeButton = [NSButton buttonWithTitle:_(@"Remove") target:self action:@selector(removeAction:)];
    NSButton *editButton = [NSButton buttonWithTitle:_(@"Edit") target:self action:@selector(editAction:)];
    NSButton *closeButton = [NSButton buttonWithTitle:_(@"Close") target:self action:@selector(closeAction:)];
    closeButton.keyEquivalent = @"\033";
    for (NSButton *button in @[ addButton, removeButton, editButton, closeButton ]) {
        button.translatesAutoresizingMaskIntoConstraints = NO;
        [contentView addSubview:button];
    }
    [contentView addSubview:scrollView];

    [NSLayoutConstraint activateConstraints:@[
        [addButton.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [addButton.topAnchor constraintEqualToAnchor:contentView.topAnchor constant:16],
        [removeButton.leadingAnchor constraintEqualToAnchor:addButton.trailingAnchor constant:8],
        [removeButton.topAnchor constraintEqualToAnchor:addButton.topAnchor],
        [editButton.leadingAnchor constraintEqualToAnchor:removeButton.trailingAnchor constant:8],
        [editButton.topAnchor constraintEqualToAnchor:addButton.topAnchor],

        [scrollView.leadingAnchor constraintEqualToAnchor:contentView.leadingAnchor constant:20],
        [scrollView.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [scrollView.topAnchor constraintEqualToAnchor:addButton.bottomAnchor constant:12],
        [scrollView.bottomAnchor constraintEqualToAnchor:closeButton.topAnchor constant:-12],

        [closeButton.trailingAnchor constraintEqualToAnchor:contentView.trailingAnchor constant:-20],
        [closeButton.bottomAnchor constraintEqualToAnchor:contentView.bottomAnchor constant:-20],
    ]];

    self.tableView = tableView;
    self.removeButton = removeButton;
    self.editButton = editButton;
    self.window = window;
    [window center];
}

- (void)showWindow:(id)sender {
    [self reloadCommands];
    [super showWindow:sender];
}

- (void)closeAction:(id)sender {
    [self.window close];
}

#pragma mark - Command list

- (void)reloadCommands {
    NSMutableArray<NSValue *> *commands = [NSMutableArray new];
    Shx_plugin_t *plugin = shellexec_plugin ();
    if (plugin != NULL) {
        for (DB_plugin_action_t *action = plugin->misc.plugin.get_actions (NULL); action != NULL;
             action = action->next) {
            [commands addObject:[NSValue valueWithPointer:action]];
        }
    }
    self.commands = commands;
    [self.tableView reloadData];
    [self updateButtons];
}

- (void)updateButtons {
    BOOL hasSelection = self.tableView.selectedRow >= 0;
    self.removeButton.enabled = hasSelection;
    self.editButton.enabled = hasSelection;
}

- (Shx_action_t *)selectedAction {
    NSInteger row = self.tableView.selectedRow;
    if (row < 0 || row >= (NSInteger)self.commands.count) {
        return NULL;
    }
    return (Shx_action_t *)self.commands[row].pointerValue;
}

- (NSInteger)numberOfRowsInTableView:(NSTableView *)tableView {
    return self.commands.count;
}

- (id)tableView:(NSTableView *)tableView objectValueForTableColumn:(NSTableColumn *)tableColumn row:(NSInteger)row {
    Shx_action_t *action = (Shx_action_t *)self.commands[row].pointerValue;
    return action->parent.title ? @(action->parent.title) : @"";
}

- (BOOL)tableView:(NSTableView *)tableView shouldEditTableColumn:(NSTableColumn *)tableColumn row:(NSInteger)row {
    return NO;
}

- (void)tableViewSelectionDidChange:(NSNotification *)notification {
    [self updateButtons];
}

- (void)saveAndNotify {
    shellexec_plugin ()->save_actions ();
    deadbeef->sendmessage (DB_EV_ACTIONSCHANGED, 0, 0, 0);
}

#pragma mark - Add, remove

- (BOOL)nameExists:(NSString *)name skipping:(Shx_action_t *)skip {
    const char *cname = name.UTF8String;
    DB_plugin_t **plugins = deadbeef->plug_get_list ();
    for (int i = 0; plugins[i]; i++) {
        if (!plugins[i]->get_actions) {
            continue;
        }
        for (DB_plugin_action_t *action = plugins[i]->get_actions (NULL); action; action = action->next) {
            if (action != (DB_plugin_action_t *)skip && action->name && !strcmp (action->name, cname)) {
                return YES;
            }
        }
    }
    return NO;
}

- (void)addAction:(id)sender {
    // A unique command ID
    NSString *name = @"new_cmd";
    for (int suffix = 0; [self nameExists:name skipping:NULL] && suffix < 1000; suffix++) {
        name = [NSString stringWithFormat:@"new_cmd%d", suffix];
    }
    if ([self nameExists:name skipping:NULL]) {
        return;
    }

    [self beginEditingAction:NULL];
    self.editSheet.title = _(@"Add Command");
    self.nameField.stringValue = name;
    self.titleField.stringValue = _(@"New Command");
    self.commandField.stringValue = @"";
    self.singleCheck.state = NSControlStateValueOn;
    self.multipleCheck.state = NSControlStateValueOff;
    self.localCheck.state = NSControlStateValueOn;
    self.remoteCheck.state = NSControlStateValueOff;
    self.commonCheck.state = NSControlStateValueOff;
}

- (void)removeAction:(id)sender {
    Shx_action_t *action = [self selectedAction];
    if (action == NULL) {
        return;
    }

    NSAlert *alert = [NSAlert new];
    alert.alertStyle = NSAlertStyleWarning;
    alert.messageText = _(@"Delete");
    alert.informativeText = _(@"This action will delete the selected shell command. Are you sure?");
    [alert addButtonWithTitle:_(@"Yes")];
    [alert addButtonWithTitle:_(@"No")];
    [alert beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse response) {
        if (response != NSAlertFirstButtonReturn) {
            return;
        }
        // The action may be gone by now, if the list was changed elsewhere
        Shx_action_t *selected = [self selectedAction];
        if (selected != action) {
            return;
        }
        NSInteger row = self.tableView.selectedRow;
        shellexec_plugin ()->action_remove (action);
        [self saveAndNotify];
        [self reloadCommands];
        NSInteger count = self.commands.count;
        if (count > 0) {
            [self.tableView selectRowIndexes:[NSIndexSet indexSetWithIndex:MIN (row, count - 1)]
                        byExtendingSelection:NO];
        }
    }];
}

#pragma mark - Edit sheet

- (NSTextField *)addLabel:(NSString *)text toView:(NSView *)view {
    NSTextField *label = [NSTextField labelWithString:text];
    label.translatesAutoresizingMaskIntoConstraints = NO;
    [view addSubview:label];
    return label;
}

- (NSTextField *)addFieldWithTooltip:(NSString *)tooltip toView:(NSView *)view {
    NSTextField *field = [NSTextField textFieldWithString:@""];
    field.translatesAutoresizingMaskIntoConstraints = NO;
    field.lineBreakMode = NSLineBreakByClipping;
    field.cell.scrollable = YES;
    field.toolTip = tooltip;
    [view addSubview:field];
    return field;
}

- (NSButton *)addCheckWithTitle:(NSString *)title tooltip:(NSString *)tooltip toView:(NSView *)view {
    NSButton *check = [NSButton checkboxWithTitle:title target:nil action:nil];
    check.translatesAutoresizingMaskIntoConstraints = NO;
    check.toolTip = tooltip;
    [view addSubview:check];
    return check;
}

- (void)beginEditingAction:(Shx_action_t *)action {
    self.editedAction = action;

    NSWindow *sheet = [[NSWindow alloc] initWithContentRect:NSMakeRect (0, 0, 480, 300)
                                                  styleMask:NSWindowStyleMaskTitled
                                                    backing:NSBackingStoreBuffered
                                                      defer:NO];
    sheet.releasedWhenClosed = NO;
    NSView *view = sheet.contentView;

    NSTextField *nameLabel = [self addLabel:_(@"ID:") toView:view];
    self.nameField = [self addFieldWithTooltip:_(@"Command ID, normally it should be something short, for example "
                                                 @"\"youtube_open\". It must be unique.")
                                        toView:view];
    NSTextField *titleLabel = [self addLabel:_(@"Title:") toView:view];
    self.titleField = [self addFieldWithTooltip:_(@"Free-form name, for example \"My Shell Command\"") toView:view];
    NSTextField *commandLabel = [self addLabel:_(@"Command:") toView:view];
    self.commandField = [self addFieldWithTooltip:_(@"Arbitrary shell command. Will be executed in the shell context "
                                                    @"which the main application was started from. Title formatting "
                                                    @"can be used. Example: xdg-open %D")
                                           toView:view];

    self.singleCheck = [self addCheckWithTitle:_(@"Single Tracks") tooltip:_(@"Works on single track.") toView:view];
    self.multipleCheck = [self addCheckWithTitle:_(@"Multiple Tracks")
                                         tooltip:_(@"Works on multiple tracks.")
                                          toView:view];
    self.localCheck = [self addCheckWithTitle:_(@"Local") tooltip:_(@"Works on local files.") toView:view];
    self.remoteCheck = [self addCheckWithTitle:_(@"Remote")
                                       tooltip:_(@"Works on remote files (e.g. http:// streams)")
                                        toView:view];
    self.commonCheck = [self addCheckWithTitle:_(@"Generic (Main Menu)")
                                       tooltip:_(@"Item should appear in the main menu")
                                        toView:view];

    NSTextField *hint = [NSTextField wrappingLabelWithString:
        _(@"If you want to add the command to main menu, make sure that title contains the menu path like this: "
          @"\"File/My Command\", where File is the menu name in the English version.")];
    hint.translatesAutoresizingMaskIntoConstraints = NO;
    hint.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];
    hint.textColor = NSColor.secondaryLabelColor;
    [view addSubview:hint];

    NSButton *cancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(editCancelAction:)];
    cancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    cancelButton.keyEquivalent = @"\033";
    NSButton *okButton = [NSButton buttonWithTitle:_(@"OK") target:self action:@selector(editOKAction:)];
    okButton.translatesAutoresizingMaskIntoConstraints = NO;
    okButton.keyEquivalent = @"\r";
    [view addSubview:cancelButton];
    [view addSubview:okButton];

    NSArray<NSTextField *> *labels = @[ nameLabel, titleLabel, commandLabel ];
    NSArray<NSTextField *> *fields = @[ self.nameField, self.titleField, self.commandField ];
    NSMutableArray<NSLayoutConstraint *> *constraints = [NSMutableArray new];
    for (NSUInteger i = 0; i < labels.count; i++) {
        NSTextField *label = labels[i];
        NSTextField *field = fields[i];
        [constraints addObjectsFromArray:@[
            [label.leadingAnchor constraintEqualToAnchor:view.leadingAnchor constant:20],
            [label.firstBaselineAnchor constraintEqualToAnchor:field.firstBaselineAnchor],
            [label.widthAnchor constraintEqualToAnchor:commandLabel.widthAnchor],
            [field.leadingAnchor constraintEqualToAnchor:commandLabel.trailingAnchor constant:8],
            [field.trailingAnchor constraintEqualToAnchor:view.trailingAnchor constant:-20],
            [field.topAnchor constraintEqualToAnchor:(i == 0 ? view.topAnchor : fields[i - 1].bottomAnchor)
                                            constant:(i == 0 ? 20 : 8)],
        ]];
    }

    [constraints addObjectsFromArray:@[
        [self.singleCheck.leadingAnchor constraintEqualToAnchor:self.nameField.leadingAnchor],
        [self.singleCheck.topAnchor constraintEqualToAnchor:self.commandField.bottomAnchor constant:16],
        [self.multipleCheck.leadingAnchor constraintEqualToAnchor:self.singleCheck.trailingAnchor constant:16],
        [self.multipleCheck.firstBaselineAnchor constraintEqualToAnchor:self.singleCheck.firstBaselineAnchor],

        [self.localCheck.leadingAnchor constraintEqualToAnchor:self.nameField.leadingAnchor],
        [self.localCheck.topAnchor constraintEqualToAnchor:self.singleCheck.bottomAnchor constant:8],
        [self.remoteCheck.leadingAnchor constraintEqualToAnchor:self.multipleCheck.leadingAnchor],
        [self.remoteCheck.firstBaselineAnchor constraintEqualToAnchor:self.localCheck.firstBaselineAnchor],

        [self.commonCheck.leadingAnchor constraintEqualToAnchor:self.nameField.leadingAnchor],
        [self.commonCheck.topAnchor constraintEqualToAnchor:self.localCheck.bottomAnchor constant:8],

        [hint.leadingAnchor constraintEqualToAnchor:view.leadingAnchor constant:20],
        [hint.trailingAnchor constraintEqualToAnchor:view.trailingAnchor constant:-20],
        [hint.topAnchor constraintEqualToAnchor:self.commonCheck.bottomAnchor constant:16],

        [okButton.trailingAnchor constraintEqualToAnchor:view.trailingAnchor constant:-20],
        [okButton.bottomAnchor constraintEqualToAnchor:view.bottomAnchor constant:-20],
        [okButton.topAnchor constraintGreaterThanOrEqualToAnchor:hint.bottomAnchor constant:16],
        [cancelButton.trailingAnchor constraintEqualToAnchor:okButton.leadingAnchor constant:-11],
        [cancelButton.firstBaselineAnchor constraintEqualToAnchor:okButton.firstBaselineAnchor],
    ]];
    [NSLayoutConstraint activateConstraints:constraints];

    self.editSheet = sheet;
    sheet.initialFirstResponder = self.titleField;
    [self.window beginSheet:sheet completionHandler:^(NSModalResponse returnCode) {
        [sheet orderOut:nil];
    }];
}

- (void)editAction:(id)sender {
    Shx_action_t *action = [self selectedAction];
    if (action == NULL) {
        return;
    }

    [self beginEditingAction:action];
    self.editSheet.title = _(@"Edit Command");
    self.nameField.stringValue = action->parent.name ? @(action->parent.name) : @"";
    self.titleField.stringValue = action->parent.title ? @(action->parent.title) : @"";
    self.commandField.stringValue = action->shcommand ? @(action->shcommand) : @"";
    self.singleCheck.state = (action->parent.flags & DB_ACTION_SINGLE_TRACK) ? NSControlStateValueOn : NSControlStateValueOff;
    self.multipleCheck.state = (action->parent.flags & DB_ACTION_MULTIPLE_TRACKS) ? NSControlStateValueOn : NSControlStateValueOff;
    self.localCheck.state = (action->shx_flags & SHX_ACTION_LOCAL_ONLY) ? NSControlStateValueOn : NSControlStateValueOff;
    self.remoteCheck.state = (action->shx_flags & SHX_ACTION_REMOTE_ONLY) ? NSControlStateValueOn : NSControlStateValueOff;
    self.commonCheck.state = (action->parent.flags & DB_ACTION_COMMON) ? NSControlStateValueOn : NSControlStateValueOff;
}

- (void)closeEditSheet {
    [self.window endSheet:self.editSheet];
    self.editSheet = nil;
    self.editedAction = NULL;
}

- (void)editCancelAction:(id)sender {
    [self closeEditSheet];
}

static NSString *
trimmed (NSString *string) {
    return [string stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
}

- (void)editOKAction:(id)sender {
    NSMutableArray<NSString *> *problems = [NSMutableArray new];
    NSString *name = trimmed (self.nameField.stringValue);
    NSString *title = trimmed (self.titleField.stringValue);
    NSString *command = trimmed (self.commandField.stringValue);

    if (name.length == 0 || [self nameExists:name skipping:self.editedAction]) {
        [problems addObject:_(@"ID must be non-empty and unique.\n")];
    }
    if (title.length == 0) {
        [problems addObject:_(@"Title must be non-empty.\n")];
    }
    if (command.length == 0) {
        [problems addObject:_(@"Shell Command must be non-empty.\n")];
    }
    if (problems.count != 0) {
        NSAlert *alert = [NSAlert new];
        alert.alertStyle = NSAlertStyleWarning;
        alert.messageText = _(@"Invalid Values");
        // The texts are the ones of gtkui, and end with a line break
        alert.informativeText = trimmed ([problems componentsJoinedByString:@""]);
        [alert beginSheetModalForWindow:self.editSheet completionHandler:nil];
        return;
    }

    Shx_plugin_t *plugin = shellexec_plugin ();
    Shx_action_t *action = self.editedAction;
    BOOL isNew = action == NULL;
    if (isNew) {
        action = plugin->action_add ();
    }

    // The plugin owns the strings, and frees them with the action
    free ((void *)action->parent.name);
    free ((void *)action->parent.title);
    free ((void *)action->shcommand);
    action->parent.name = strdup (name.UTF8String);
    action->parent.title = strdup (title.UTF8String);
    action->shcommand = strdup (command.UTF8String);

    uint32_t flags = action->parent.flags & ~(DB_ACTION_SINGLE_TRACK | DB_ACTION_MULTIPLE_TRACKS | DB_ACTION_COMMON);
    uint32_t shxFlags = action->shx_flags & ~(SHX_ACTION_LOCAL_ONLY | SHX_ACTION_REMOTE_ONLY);
    flags |= self.singleCheck.state == NSControlStateValueOn ? DB_ACTION_SINGLE_TRACK : 0;
    flags |= self.multipleCheck.state == NSControlStateValueOn ? DB_ACTION_MULTIPLE_TRACKS : 0;
    flags |= self.commonCheck.state == NSControlStateValueOn ? DB_ACTION_COMMON : 0;
    shxFlags |= self.localCheck.state == NSControlStateValueOn ? SHX_ACTION_LOCAL_ONLY : 0;
    shxFlags |= self.remoteCheck.state == NSControlStateValueOn ? SHX_ACTION_REMOTE_ONLY : 0;
    action->parent.flags = flags | DB_ACTION_ADD_MENU;
    action->shx_flags = shxFlags;

    [self closeEditSheet];
    [self saveAndNotify];
    [self reloadCommands];

    NSUInteger index = [self.commands indexOfObjectPassingTest:^BOOL(NSValue *value, NSUInteger idx, BOOL *stop) {
        return value.pointerValue == action;
    }];
    if (index != NSNotFound) {
        [self.tableView selectRowIndexes:[NSIndexSet indexSetWithIndex:index] byExtendingSelection:NO];
    }
}

@end
