//
//  PluginsPreferencesViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/24/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "FlippedClipView.h"
#import "Localization.h"
#import "PluginsPreferencesViewController.h"
#import "PreferencesPluginEntry.h"
#import "PropertySheetContentView.h"
#import "PropertySheetViewController.h"
#include <deadbeef/deadbeef.h>

extern DB_functions_t *deadbeef;

@interface PluginConfigPropertySheetDataSource : NSObject<PropertySheetDataSource> {
    DB_plugin_t *_plugin;
    BOOL _multipleChanges;
}
@end

@implementation PluginConfigPropertySheetDataSource
- (instancetype)initWithPlugin:(DB_plugin_t *)plugin {
    self = [super init];
    _plugin = plugin;
    return self;
}

- (NSString *)propertySheet:(PropertySheetViewController *)vc configForItem:(id)item {
    return _plugin->configdialog ? @(_plugin->configdialog) : nil;
}

- (NSString *)propertySheet:(PropertySheetViewController *)vc valueForKey:(NSString *)key def:(NSString *)def item:(id)item {
    char str[1000];
    deadbeef->conf_get_str (key.UTF8String, def.UTF8String, str, sizeof (str));
    return @(str);
}

- (void)propertySheet:(PropertySheetViewController *)vc setValue:(NSString *)value forKey:(NSString *)key item:(id)item {
    deadbeef->conf_set_str (key.UTF8String, value.UTF8String);
    if (!_multipleChanges) {
        deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
    }
}

- (void)propertySheetBeginChanges {
    _multipleChanges = YES;
}

- (void)propertySheetCommitChanges {
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
    _multipleChanges = NO;
}

@end

#pragma mark -

@interface PluginsPreferencesViewController () <NSTableViewDataSource, NSTableViewDelegate>

// Plugins properties
@property (nonatomic,weak) IBOutlet NSTextField *pluginUnselectedText;
@property (nonatomic,weak) IBOutlet NSTabView *pluginTabView;

@property (nonatomic) NSArray<PreferencesPluginEntry *> *pluginList;
@property (nonatomic) BOOL isShowingConfigurablePlugins;

@property (nonatomic,weak) IBOutlet NSTableView *pluginsTableView;
@property (nonatomic,weak) IBOutlet NSTextField *pluginVersion;
@property (nonatomic,weak) IBOutlet NSTextView *pluginDescription;
@property (nonatomic,weak) IBOutlet NSTextView *pluginLicense;

@property (nonatomic,strong) IBOutlet PropertySheetViewController *pluginConfViewController;

@property (nonatomic,weak) IBOutlet NSButton *wwwButton;

- (IBAction)pluginOpenWebsite:(id)sender;
- (IBAction)pluginConfResetDefaults:(id)sender;

@property (nonatomic) PluginConfigPropertySheetDataSource *pluginPropertySheetDataSource;
@property (nonatomic) NSURL *website;


@end

@implementation PluginsPreferencesViewController

- (void)loadView {
    NSView *root = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 703, 349)];
    root.identifier = @"Plugins";

    // Left sidebar: plugins table
    NSScrollView *tableScrollView = [[NSScrollView alloc] initWithFrame:NSZeroRect];
    tableScrollView.translatesAutoresizingMaskIntoConstraints = NO;
    tableScrollView.borderType = NSBezelBorder;
    tableScrollView.hasVerticalScroller = YES;
    tableScrollView.hasHorizontalScroller = YES;
    tableScrollView.autohidesScrollers = YES;

    NSTableView *tableView = [[NSTableView alloc] initWithFrame:NSZeroRect];
    tableView.headerView = nil;
    tableView.columnAutoresizingStyle = NSTableViewNoColumnAutoresizing;
    tableView.usesAlternatingRowBackgroundColors = YES;
    tableView.allowsColumnReordering = NO;
    tableView.allowsColumnResizing = NO;
    tableView.allowsMultipleSelection = NO;
    tableView.rowHeight = 17;
    tableView.rowSizeStyle = NSTableViewRowSizeStyleCustom;
    tableView.intercellSpacing = NSMakeSize(3, 2);

    NSTableColumn *nameCol = [[NSTableColumn alloc] initWithIdentifier:@"PluginName"];
    nameCol.editable = NO;
    nameCol.width = 180;
    nameCol.minWidth = 40;
    nameCol.maxWidth = 1000;
    nameCol.resizingMask = NSTableColumnAutoresizingMask | NSTableColumnUserResizingMask;
    [tableView addTableColumn:nameCol];

    tableScrollView.documentView = tableView;
    self.pluginsTableView = tableView;

    // Right placeholder text
    NSTextField *unselectedText = [NSTextField labelWithString:_(@"Select a plugin from the sidebar.")];
    unselectedText.translatesAutoresizingMaskIntoConstraints = NO;
    self.pluginUnselectedText = unselectedText;

    // Right tab view
    NSTabView *tabView = [[NSTabView alloc] initWithFrame:NSZeroRect];
    tabView.translatesAutoresizingMaskIntoConstraints = NO;
    self.pluginTabView = tabView;

    // --- Tab 1: Configuration ---
    NSView *configView = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 449, 279)];

    NSScrollView *confScrollView = [[NSScrollView alloc] initWithFrame:NSZeroRect];
    confScrollView.translatesAutoresizingMaskIntoConstraints = NO;
    confScrollView.borderType = NSLineBorder;
    confScrollView.hasVerticalScroller = YES;
    confScrollView.hasHorizontalScroller = NO;
    confScrollView.autohidesScrollers = YES;

    FlippedClipView *clipView = [[FlippedClipView alloc] initWithFrame:NSMakeRect(0, 0, 431, 229)];
    clipView.drawsBackground = NO;
    clipView.copiesOnScroll = NO;
    confScrollView.contentView = clipView;

    PropertySheetContentView *contentView = [[PropertySheetContentView alloc] initWithFrame:NSMakeRect(0, 0, 431, 229)];
    contentView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    confScrollView.documentView = contentView;

    PropertySheetViewController *confVC = [PropertySheetViewController new];
    confVC.view = confScrollView;
    confVC.contentView = contentView;
    self.pluginConfViewController = confVC;

    NSButton *resetButton = [NSButton buttonWithTitle:_(@"Reset to Defaults") target:self action:@selector(pluginConfResetDefaults:)];
    resetButton.translatesAutoresizingMaskIntoConstraints = NO;

    [configView addSubview:confScrollView];
    [configView addSubview:resetButton];

    [NSLayoutConstraint activateConstraints:@[
        [confScrollView.topAnchor constraintEqualToAnchor:configView.topAnchor constant:8],
        [confScrollView.leadingAnchor constraintEqualToAnchor:configView.leadingAnchor constant:8],
        [confScrollView.trailingAnchor constraintEqualToAnchor:configView.trailingAnchor constant:-8],
        [resetButton.topAnchor constraintEqualToAnchor:confScrollView.bottomAnchor constant:8],
        [resetButton.trailingAnchor constraintEqualToAnchor:confScrollView.trailingAnchor],
        [resetButton.bottomAnchor constraintEqualToAnchor:configView.bottomAnchor constant:-8],
    ]];

    NSTabViewItem *configTab = [[NSTabViewItem alloc] initWithIdentifier:@"2"];
    configTab.label = _(@"Configuration");
    configTab.view = configView;
    [tabView addTabViewItem:configTab];

    // --- Tab 2: Info ---
    NSView *infoView = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 449, 279)];

    NSTextField *versionLabel = [NSTextField labelWithString:_(@"Version:")];
    versionLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [versionLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *versionField = [NSTextField textFieldWithString:@""];
    versionField.translatesAutoresizingMaskIntoConstraints = NO;
    versionField.editable = NO;
    versionField.selectable = YES;
    self.pluginVersion = versionField;

    NSButton *wwwButton = [NSButton buttonWithTitle:@"WWW" target:self action:@selector(pluginOpenWebsite:)];
    wwwButton.translatesAutoresizingMaskIntoConstraints = NO;
    [wwwButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];
    self.wwwButton = wwwButton;

    NSScrollView *descScroll = [NSTextView scrollableTextView];
    descScroll.translatesAutoresizingMaskIntoConstraints = NO;
    descScroll.borderType = NSBezelBorder;
    descScroll.hasHorizontalScroller = NO;
    NSTextView *descTextView = descScroll.documentView;
    descTextView.editable = NO;
    descTextView.selectable = YES;
    descTextView.richText = NO;
    descTextView.verticallyResizable = YES;
    descTextView.horizontallyResizable = NO;
    descTextView.textColor = NSColor.textColor;
    descTextView.backgroundColor = NSColor.textBackgroundColor;
    self.pluginDescription = descTextView;

    [infoView addSubview:versionLabel];
    [infoView addSubview:versionField];
    [infoView addSubview:wwwButton];
    [infoView addSubview:descScroll];

    [NSLayoutConstraint activateConstraints:@[
        [versionField.topAnchor constraintEqualToAnchor:infoView.topAnchor constant:8],
        [versionLabel.leadingAnchor constraintEqualToAnchor:infoView.leadingAnchor constant:8],
        [versionLabel.firstBaselineAnchor constraintEqualToAnchor:versionField.firstBaselineAnchor],
        [versionField.leadingAnchor constraintEqualToAnchor:versionLabel.trailingAnchor constant:8],
        [wwwButton.leadingAnchor constraintEqualToAnchor:versionField.trailingAnchor constant:8],
        [wwwButton.centerYAnchor constraintEqualToAnchor:versionField.centerYAnchor],
        [wwwButton.trailingAnchor constraintEqualToAnchor:infoView.trailingAnchor constant:-8],

        [descScroll.topAnchor constraintEqualToAnchor:versionField.bottomAnchor constant:11],
        [descScroll.leadingAnchor constraintEqualToAnchor:versionLabel.leadingAnchor],
        [descScroll.trailingAnchor constraintEqualToAnchor:wwwButton.trailingAnchor],
        [descScroll.bottomAnchor constraintEqualToAnchor:infoView.bottomAnchor constant:-8],
    ]];

    NSTabViewItem *infoTab = [[NSTabViewItem alloc] initWithIdentifier:@"1"];
    infoTab.label = _(@"Info");
    infoTab.view = infoView;
    [tabView addTabViewItem:infoTab];

    // --- Tab 3: License ---
    NSView *licenseView = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 449, 279)];

    NSScrollView *licScroll = [NSTextView scrollableTextView];
    licScroll.translatesAutoresizingMaskIntoConstraints = NO;
    licScroll.borderType = NSBezelBorder;
    licScroll.hasHorizontalScroller = NO;
    NSTextView *licTextView = licScroll.documentView;
    licTextView.editable = NO;
    licTextView.selectable = YES;
    licTextView.richText = NO;
    licTextView.verticallyResizable = YES;
    licTextView.horizontallyResizable = NO;
    licTextView.textColor = NSColor.textColor;
    licTextView.backgroundColor = NSColor.textBackgroundColor;
    self.pluginLicense = licTextView;

    [licenseView addSubview:licScroll];
    [NSLayoutConstraint activateConstraints:@[
        [licScroll.topAnchor constraintEqualToAnchor:licenseView.topAnchor constant:8],
        [licScroll.leadingAnchor constraintEqualToAnchor:licenseView.leadingAnchor constant:8],
        [licScroll.trailingAnchor constraintEqualToAnchor:licenseView.trailingAnchor constant:-8],
        [licScroll.bottomAnchor constraintEqualToAnchor:licenseView.bottomAnchor constant:-8],
    ]];

    NSTabViewItem *licenseTab = [[NSTabViewItem alloc] initWithIdentifier:@"License"];
    licenseTab.label = _(@"License");
    licenseTab.view = licenseView;
    [tabView addTabViewItem:licenseTab];

    [root addSubview:tableScrollView];
    [root addSubview:unselectedText];
    [root addSubview:tabView];

    [NSLayoutConstraint activateConstraints:@[
        [tableScrollView.topAnchor constraintEqualToAnchor:root.topAnchor constant:20],
        [tableScrollView.leadingAnchor constraintEqualToAnchor:root.leadingAnchor constant:20],
        [tableScrollView.bottomAnchor constraintEqualToAnchor:root.bottomAnchor constant:-20],
        [tableScrollView.widthAnchor constraintEqualToConstant:200],

        [tabView.topAnchor constraintEqualToAnchor:root.topAnchor constant:20],
        [tabView.leadingAnchor constraintEqualToAnchor:tableScrollView.trailingAnchor constant:8],
        [tabView.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-20],
        [tabView.bottomAnchor constraintEqualToAnchor:tableScrollView.bottomAnchor],
        [tabView.widthAnchor constraintGreaterThanOrEqualToConstant:455],

        [unselectedText.centerXAnchor constraintEqualToAnchor:tabView.centerXAnchor],
        [unselectedText.centerYAnchor constraintEqualToAnchor:tabView.centerYAnchor],
    ]];

    self.view = root;
}

- (void)viewDidLoad {
    [super viewDidLoad];

    // Do view setup here.
    [self initPluginList];

    // plugin list context menu
    NSMenu *menu = [NSMenu new];

    [menu addItemWithTitle:_(@"Copy Report") action:@selector(copyReport:) keyEquivalent:@""];
    [menu addItemWithTitle:_(@"Only show plugins with configuration") action:@selector(toggleShowConfigurablePlugins:) keyEquivalent:@""];

    menu.autoenablesItems = NO;

    self.pluginsTableView.menu = menu;
}

- (void)initPluginList {
    NSMutableArray *pluginsArray = [NSMutableArray new];

    DB_plugin_t **plugins = deadbeef->plug_get_list();

    for (int i = 0; plugins[i]; i++) {
        if (!plugins[i]->configdialog && self.isShowingConfigurablePlugins) {
            continue;
        }
        PreferencesPluginEntry *entry = [PreferencesPluginEntry new];
        entry.plugin = plugins[i];
        [pluginsArray addObject:entry];
    }

    self.pluginList = [pluginsArray sortedArrayUsingComparator:^NSComparisonResult(PreferencesPluginEntry * _Nonnull obj1, PreferencesPluginEntry * _Nonnull obj2) {
        return strcasecmp (obj1.plugin->name, obj2.plugin->name);
    }];

    self.pluginsTableView.dataSource = self;
    self.pluginsTableView.delegate = self;
    self.pluginInfo = -1;
}

- (void)copyReport:(NSMenuItem *)sender {
    NSString *report = @"";

    DB_plugin_t **plugins = deadbeef->plug_get_list ();
    int i;
    for (i = 0; plugins[i]; i++) {
        const char *path = deadbeef->plug_get_path_for_plugin_ptr (plugins[i]);
        NSString *strPath = path ? @(path) : @"(builtin)";
        NSString *name = @(plugins[i]->name);

        report = [report stringByAppendingFormat:@"%@: %@ (%d.%d)\n", strPath, name, plugins[i]->version_major, plugins[i]->version_minor];
    }

    [NSPasteboard.generalPasteboard clearContents];
    [NSPasteboard.generalPasteboard setString:report forType:NSStringPboardType];
}

- (void)toggleShowConfigurablePlugins:(NSMenuItem *)sender {
    self.isShowingConfigurablePlugins = !self.isShowingConfigurablePlugins;
    sender.state = self.isShowingConfigurablePlugins ? NSControlStateValueOn : NSControlStateValueOff;
    [self initPluginList];
    [self.pluginsTableView reloadData];
}

- (IBAction)pluginOpenWebsite:(id)sender {
    if (self.website) {
        [NSWorkspace.sharedWorkspace openURL:self.website];
    }
}

- (IBAction)pluginConfResetDefaults:(id)sender {
    [_pluginConfViewController reset];
}

- (void)initPluginConfiguration:(NSInteger)idx {
    DB_plugin_t *p = self.pluginList[idx].plugin;

    self.pluginPropertySheetDataSource = [[PluginConfigPropertySheetDataSource alloc] initWithPlugin:p];

    _pluginConfViewController.labelFontSize = 10;
    _pluginConfViewController.contentFontSize = 11;
    _pluginConfViewController.unitSpacing = 4;
    _pluginConfViewController.autoAlignLabels = NO;
    _pluginConfViewController.labelFixedWidth = 120;
    _pluginConfViewController.dataSource = self.pluginPropertySheetDataSource;

    self.wwwButton.toolTip = nil;
    if (p->website
        && (!strncmp (p->website, "http://", 7)
            || !strncmp (p->website, "https://", 8))) {
        NSString *urlString = @(p->website);
        self.wwwButton.toolTip = urlString;
        self.website = [NSURL URLWithString:urlString];
    }
}

- (void)setPluginInfo:(NSInteger)idx {
    NSString *version = @"";
    NSString *description = @"";
    NSString *license = @"";

    if (idx != -1) {
        _pluginUnselectedText.hidden = YES;
        _pluginTabView.hidden = NO;
        DB_plugin_t *p = self.pluginList[idx].plugin;
        version = [NSString stringWithFormat:@"%d.%d", p->version_major, p->version_minor];
        if (p->descr) {
            description = @(p->descr);
        }
        if (p->copyright) {
            license = @(p->copyright);
        }

        [self initPluginConfiguration:idx];
    }
    else {
        _pluginUnselectedText.hidden = NO;
        _pluginTabView.hidden = YES;
    }

    _pluginVersion.stringValue = version;
    NSAttributedString *str = [[NSAttributedString alloc] initWithString:description attributes:@{NSForegroundColorAttributeName:NSColor.controlTextColor}];
    _pluginDescription.textStorage.attributedString = str;
    _pluginDescription.string = description;
    _pluginLicense.string = license;
}

#pragma mark - NSTableViewDataSource
- (NSInteger)numberOfRowsInTableView:(NSTableView *)aTableView {
    return self.pluginList.count;
}

- (NSView *)tableView:(NSTableView *)tableView viewForTableColumn:(NSTableColumn *)tableColumn row:(NSInteger)row {
    NSTableCellView *view = [tableView makeViewWithIdentifier:tableColumn.identifier owner:self];
    if (view == nil) {
        view = [[NSTableCellView alloc] initWithFrame:NSMakeRect(0, 0, tableColumn.width, 17)];
        view.identifier = tableColumn.identifier;
        NSTextField *tf = [NSTextField labelWithString:@""];
        tf.frame = view.bounds;
        tf.autoresizingMask = NSViewWidthSizable | NSViewMinYMargin | NSViewMaxYMargin;
        tf.lineBreakMode = NSLineBreakByTruncatingTail;
        view.textField = tf;
        [view addSubview:tf];
    }
    NSString *pluginName = @(self.pluginList[row].plugin->name);

    view.textField.stringValue = pluginName;

    const char *plugindir = deadbeef->get_system_dir (DDB_SYS_DIR_PLUGIN);
    const char *pluginpath = deadbeef->plug_get_path_for_plugin_ptr (self.pluginList[row].plugin);
    if (!pluginpath) {
        pluginpath = plugindir;
    }
    BOOL isSystemPlugin = strstr(pluginpath, plugindir) != NULL;
    if (!isSystemPlugin) {
        view.textField.font = [NSFontManager.sharedFontManager convertFont:[NSFont systemFontOfSize:NSFont.systemFontSize] toHaveTrait:NSBoldFontMask];
    }
    else {
        view.textField.font = [NSFont systemFontOfSize:NSFont.systemFontSize];
    }

    return view;
}


#pragma mark - NSTableViewDelegate

- (void)tableViewSelectionDidChange:(NSNotification *)aNotification {
    self.pluginInfo = _pluginsTableView.selectedRow;
}


@end
