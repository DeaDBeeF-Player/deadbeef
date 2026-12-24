//
//  NetworkPreferencesViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/23/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "DdbShared.h"
#import "Localization.h"
#import "NetworkPreferencesViewController.h"
#include "ctmap.h"
#include <deadbeef/deadbeef.h>

extern DB_functions_t *deadbeef;

@interface ContentTypeMap : NSObject

- (instancetype)init NS_UNAVAILABLE;
- (instancetype)initWithContentType:(NSString *)contentType plugins:(NSString *)plugins;

@property (nonatomic) NSString *contentType;
@property (nonatomic) NSString *plugins;

@end

@implementation ContentTypeMap

- (instancetype)initWithContentType:(NSString *)contentType plugins:(NSString *)plugins {
    self = [super init];
    if (!self) {
        return nil;
    }

    _contentType = contentType;
    _plugins = plugins;

    return self;
}

@end

#pragma mark -

@interface NetworkPreferencesViewController () <NSTableViewDataSource, NSTableViewDelegate>

@property (weak) IBOutlet NSButton *enableNetworkProxyButton;
@property (weak) IBOutlet NSTextField *networkProxyAddressTextField;
@property (weak) IBOutlet NSTextField *networkProxyPortTextField;
@property (weak) IBOutlet NSPopUpButton *networkProxyTypePopupButton;
@property (weak) IBOutlet NSTextField *networkProxyUserNameTextField;
@property (weak) IBOutlet NSSecureTextField *networkProxyPasswordTextField;
@property (weak) IBOutlet NSTextField *networkProxyUserAgentTextField;

@property (weak) IBOutlet NSTableView *contentTypeMappingTableView;
@property (nonatomic) NSMutableArray<ContentTypeMap *> *contentTypeMappings;

@end

@implementation NetworkPreferencesViewController

- (void)loadView {
    NSView *root = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 520, 334)];
    root.identifier = @"Network";

    NSTabView *tabView = [[NSTabView alloc] initWithFrame:NSZeroRect];
    tabView.translatesAutoresizingMaskIntoConstraints = NO;
    [root addSubview:tabView];

    // --- Tab 1: General ---
    NSView *generalView = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 474, 264)];

    NSButton *enableProxy = [NSButton checkboxWithTitle:_(@"Enable proxy server") target:self action:@selector(enableNetworkProxyAction:)];
    enableProxy.translatesAutoresizingMaskIntoConstraints = NO;
    self.enableNetworkProxyButton = enableProxy;

    NSTextField *addressLabel = [NSTextField labelWithString:_(@"Proxy server address:")];
    addressLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [addressLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *addressField = [NSTextField textFieldWithString:@""];
    addressField.translatesAutoresizingMaskIntoConstraints = NO;
    addressField.target = self;
    addressField.action = @selector(networkProxyAddressAction:);
    self.networkProxyAddressTextField = addressField;

    NSTextField *portLabel = [NSTextField labelWithString:_(@"Proxy server port:")];
    portLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [portLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *portField = [NSTextField textFieldWithString:@""];
    portField.translatesAutoresizingMaskIntoConstraints = NO;
    portField.usesSingleLineMode = YES;
    NSNumberFormatter *portFormatter = [NSNumberFormatter new];
    portFormatter.formatterBehavior = NSNumberFormatterBehavior10_4;
    portFormatter.localizesFormat = NO;
    portFormatter.usesGroupingSeparator = NO;
    portFormatter.minimumIntegerDigits = 1;
    portFormatter.maximumIntegerDigits = 42;
    portFormatter.minimum = @0;
    portFormatter.maximum = @65535;
    portField.formatter = portFormatter;
    portField.target = self;
    portField.action = @selector(networkProxyPortAction:);
    self.networkProxyPortTextField = portField;

    NSTextField *typeLabel = [NSTextField labelWithString:_(@"Proxy type:")];
    typeLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [typeLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSPopUpButton *typePopup = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    typePopup.translatesAutoresizingMaskIntoConstraints = NO;
    [typePopup addItemsWithTitles:@[@"HTTP", @"HTTP_1_0", @"SOCKS4", @"SOCKS5", @"SOCKS4A", @"SOCKS5_HOSTNAME"]];
    typePopup.target = self;
    typePopup.action = @selector(networkProxyTypeAction:);
    self.networkProxyTypePopupButton = typePopup;

    NSTextField *userLabel = [NSTextField labelWithString:_(@"Proxy username:")];
    userLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [userLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *userField = [NSTextField textFieldWithString:@""];
    userField.translatesAutoresizingMaskIntoConstraints = NO;
    userField.target = self;
    userField.action = @selector(networkProxyUserNameAction:);
    self.networkProxyUserNameTextField = userField;

    NSTextField *passLabel = [NSTextField labelWithString:_(@"Proxy password:")];
    passLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [passLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSSecureTextField *passField = [[NSSecureTextField alloc] initWithFrame:NSZeroRect];
    passField.translatesAutoresizingMaskIntoConstraints = NO;
    passField.bezeled = YES;
    passField.bezelStyle = NSTextFieldSquareBezel;
    passField.editable = YES;
    passField.selectable = YES;
    passField.usesSingleLineMode = YES;
    passField.cell.scrollable = YES;
    passField.cell.sendsActionOnEndEditing = YES;
    passField.target = self;
    passField.action = @selector(networkProxyPasswordAction:);
    self.networkProxyPasswordTextField = passField;

    NSBox *separator = [[NSBox alloc] initWithFrame:NSZeroRect];
    separator.translatesAutoresizingMaskIntoConstraints = NO;
    separator.boxType = NSBoxSeparator;

    NSTextField *uaLabel = [NSTextField labelWithString:_(@"HTTP user agent:")];
    uaLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [uaLabel setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal];

    NSTextField *uaField = [NSTextField textFieldWithString:@""];
    uaField.translatesAutoresizingMaskIntoConstraints = NO;
    uaField.target = self;
    uaField.action = @selector(networkProxyUserAgentAction:);
    self.networkProxyUserAgentTextField = uaField;

    for (NSView *v in @[
        enableProxy, addressLabel, addressField, portLabel, portField,
        typeLabel, typePopup, userLabel, userField, passLabel, passField,
        separator, uaLabel, uaField
    ]) {
        [generalView addSubview:v];
    }

    [NSLayoutConstraint activateConstraints:@[
        [enableProxy.topAnchor constraintEqualToAnchor:generalView.topAnchor constant:8],
        [enableProxy.trailingAnchor constraintEqualToAnchor:generalView.trailingAnchor constant:-8],

        [addressField.topAnchor constraintEqualToAnchor:enableProxy.bottomAnchor constant:8],
        [addressLabel.leadingAnchor constraintEqualToAnchor:generalView.leadingAnchor constant:8],
        [addressLabel.firstBaselineAnchor constraintEqualToAnchor:addressField.firstBaselineAnchor],
        [addressField.leadingAnchor constraintEqualToAnchor:addressLabel.trailingAnchor constant:18],
        [addressField.leadingAnchor constraintEqualToAnchor:enableProxy.leadingAnchor],
        [addressField.trailingAnchor constraintEqualToAnchor:enableProxy.trailingAnchor],

        [portField.topAnchor constraintEqualToAnchor:addressField.bottomAnchor constant:8],
        [portLabel.leadingAnchor constraintEqualToAnchor:addressLabel.leadingAnchor],
        [portLabel.firstBaselineAnchor constraintEqualToAnchor:portField.firstBaselineAnchor],
        [portField.leadingAnchor constraintEqualToAnchor:addressField.leadingAnchor],
        [portField.trailingAnchor constraintEqualToAnchor:addressField.trailingAnchor],

        [typePopup.topAnchor constraintEqualToAnchor:portField.bottomAnchor constant:8],
        [typeLabel.leadingAnchor constraintEqualToAnchor:addressLabel.leadingAnchor],
        [typeLabel.firstBaselineAnchor constraintEqualToAnchor:typePopup.firstBaselineAnchor],
        [typePopup.leadingAnchor constraintEqualToAnchor:portField.leadingAnchor],
        [typePopup.trailingAnchor constraintEqualToAnchor:portField.trailingAnchor],

        [userField.topAnchor constraintEqualToAnchor:typePopup.bottomAnchor constant:8],
        [userLabel.leadingAnchor constraintEqualToAnchor:addressLabel.leadingAnchor],
        [userLabel.firstBaselineAnchor constraintEqualToAnchor:userField.firstBaselineAnchor],
        [userField.leadingAnchor constraintEqualToAnchor:typePopup.leadingAnchor],
        [userField.trailingAnchor constraintEqualToAnchor:typePopup.trailingAnchor],

        [passField.topAnchor constraintEqualToAnchor:userField.bottomAnchor constant:8],
        [passLabel.leadingAnchor constraintEqualToAnchor:addressLabel.leadingAnchor],
        [passLabel.firstBaselineAnchor constraintEqualToAnchor:passField.firstBaselineAnchor],
        [passField.leadingAnchor constraintEqualToAnchor:userField.leadingAnchor],
        [passField.trailingAnchor constraintEqualToAnchor:userField.trailingAnchor],

        [separator.topAnchor constraintEqualToAnchor:passField.bottomAnchor constant:8],
        [separator.leadingAnchor constraintEqualToAnchor:addressLabel.leadingAnchor],
        [separator.trailingAnchor constraintEqualToAnchor:passField.trailingAnchor],

        [uaField.topAnchor constraintEqualToAnchor:separator.bottomAnchor constant:8],
        [uaLabel.leadingAnchor constraintEqualToAnchor:addressLabel.leadingAnchor],
        [uaLabel.firstBaselineAnchor constraintEqualToAnchor:uaField.firstBaselineAnchor],
        [uaField.leadingAnchor constraintEqualToAnchor:passField.leadingAnchor],
        [uaField.trailingAnchor constraintEqualToAnchor:passField.trailingAnchor],
    ]];

    NSTabViewItem *generalTab = [[NSTabViewItem alloc] initWithIdentifier:@"General"];
    generalTab.label = _(@"General");
    generalTab.view = generalView;
    [tabView addTabViewItem:generalTab];

    // --- Tab 2: Content Types ---
    NSView *ctView = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 474, 264)];

    NSTextField *infoLabel = [NSTextField wrappingLabelWithString:_(@"This table defines the binding between network stream content types and DeaDBeeF decoder plugins. For example, mp3 files can have content type \"audio/x-mpeg\", and need to be decoded by DeaDBeeF's own \"stdmpg\" plugin, or \"ffmpeg\" plugin.")];
    infoLabel.translatesAutoresizingMaskIntoConstraints = NO;
    infoLabel.font = [NSFont labelFontOfSize:11];

    NSScrollView *scrollView = [[NSScrollView alloc] initWithFrame:NSZeroRect];
    scrollView.translatesAutoresizingMaskIntoConstraints = NO;
    scrollView.borderType = NSLineBorder;
    scrollView.hasVerticalScroller = YES;
    scrollView.hasHorizontalScroller = YES;
    scrollView.autohidesScrollers = YES;

    NSTableView *tableView = [[NSTableView alloc] initWithFrame:NSZeroRect];
    tableView.columnAutoresizingStyle = NSTableViewLastColumnOnlyAutoresizingStyle;
    tableView.allowsColumnSelection = YES;
    tableView.rowHeight = 17;
    tableView.rowSizeStyle = NSTableViewRowSizeStyleCustom;
    tableView.intercellSpacing = NSMakeSize(3, 2);
    tableView.dataSource = self;
    tableView.delegate = self;

    NSTableColumn *ctCol = [[NSTableColumn alloc] initWithIdentifier:@"contentType"];
    ctCol.title = _(@"Content-Type");
    ctCol.width = 116;
    ctCol.minWidth = 40;
    ctCol.maxWidth = 1000;
    ctCol.resizingMask = NSTableColumnAutoresizingMask | NSTableColumnUserResizingMask;
    [tableView addTableColumn:ctCol];

    NSTableColumn *pluginsCol = [[NSTableColumn alloc] initWithIdentifier:@"plugins"];
    pluginsCol.title = _(@"Plugins");
    pluginsCol.width = 278;
    pluginsCol.minWidth = 40;
    pluginsCol.maxWidth = 1000;
    pluginsCol.resizingMask = NSTableColumnAutoresizingMask | NSTableColumnUserResizingMask;
    [tableView addTableColumn:pluginsCol];

    scrollView.documentView = tableView;
    self.contentTypeMappingTableView = tableView;

    NSButton *barBg = [[NSButton alloc] initWithFrame:NSZeroRect];
    barBg.translatesAutoresizingMaskIntoConstraints = NO;
    barBg.title = @"";
    barBg.bezelStyle = NSBezelStyleSmallSquare;
    barBg.bordered = YES;
    barBg.enabled = NO;

    NSSegmentedControl *addRemove = [NSSegmentedControl segmentedControlWithImages:@[
        [NSImage imageNamed:NSImageNameAddTemplate],
        [NSImage imageNamed:NSImageNameRemoveTemplate],
    ] trackingMode:NSSegmentSwitchTrackingMomentary target:self action:@selector(segmentedControlAction:)];
    addRemove.translatesAutoresizingMaskIntoConstraints = NO;
    addRemove.segmentStyle = NSSegmentStyleSmallSquare;
    [addRemove setWidth:30 forSegment:0];
    [addRemove setWidth:30 forSegment:1];
    [addRemove setToolTip:_(@"Add") forSegment:0];
    [addRemove setToolTip:_(@"Remove") forSegment:1];

    NSSegmentedControl *resetControl = [NSSegmentedControl segmentedControlWithLabels:@[_(@"Reset")] trackingMode:NSSegmentSwitchTrackingMomentary target:self action:@selector(resetContentTypeMapping:)];
    resetControl.translatesAutoresizingMaskIntoConstraints = NO;
    resetControl.segmentStyle = NSSegmentStyleSmallSquare;
    [resetControl setWidth:52 forSegment:0];

    [ctView addSubview:infoLabel];
    [ctView addSubview:scrollView];
    [ctView addSubview:barBg];
    [ctView addSubview:addRemove];
    [ctView addSubview:resetControl];

    [NSLayoutConstraint activateConstraints:@[
        [infoLabel.topAnchor constraintEqualToAnchor:ctView.topAnchor constant:3],
        [infoLabel.leadingAnchor constraintEqualToAnchor:ctView.leadingAnchor constant:17],
        [infoLabel.trailingAnchor constraintEqualToAnchor:ctView.trailingAnchor constant:-17],

        [scrollView.topAnchor constraintEqualToAnchor:infoLabel.bottomAnchor constant:8],
        [scrollView.leadingAnchor constraintEqualToAnchor:infoLabel.leadingAnchor],
        [scrollView.trailingAnchor constraintEqualToAnchor:infoLabel.trailingAnchor],

        [barBg.topAnchor constraintEqualToAnchor:scrollView.bottomAnchor constant:-1],
        [barBg.leadingAnchor constraintEqualToAnchor:scrollView.leadingAnchor],
        [barBg.trailingAnchor constraintEqualToAnchor:scrollView.trailingAnchor],
        [barBg.heightAnchor constraintEqualToConstant:23],
        [barBg.bottomAnchor constraintEqualToAnchor:ctView.bottomAnchor constant:-20],

        [addRemove.leadingAnchor constraintEqualToAnchor:barBg.leadingAnchor],
        [addRemove.topAnchor constraintEqualToAnchor:barBg.topAnchor],
        [addRemove.bottomAnchor constraintEqualToAnchor:barBg.bottomAnchor],

        [resetControl.trailingAnchor constraintEqualToAnchor:barBg.trailingAnchor],
        [resetControl.topAnchor constraintEqualToAnchor:barBg.topAnchor],
        [resetControl.bottomAnchor constraintEqualToAnchor:barBg.bottomAnchor],
    ]];

    NSTabViewItem *ctTab = [[NSTabViewItem alloc] initWithIdentifier:@"ContentTypes"];
    ctTab.label = _(@"Content Types");
    ctTab.view = ctView;
    [tabView addTabViewItem:ctTab];

    [NSLayoutConstraint activateConstraints:@[
        [tabView.topAnchor constraintEqualToAnchor:root.topAnchor constant:20],
        [tabView.leadingAnchor constraintEqualToAnchor:root.leadingAnchor constant:20],
        [tabView.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-20],
        [tabView.bottomAnchor constraintEqualToAnchor:root.bottomAnchor constant:-20],
    ]];

    self.view = root;
}

- (void)viewDidLoad {
    [super viewDidLoad];

    // network
    self.enableNetworkProxyButton.state = deadbeef->conf_get_int ("network.proxy", 0) ? NSControlStateValueOn : NSControlStateValueOff;
    self.networkProxyAddressTextField.stringValue = conf_get_nsstr ("network.proxy.address", "");
    self.networkProxyPortTextField.integerValue = deadbeef->conf_get_int ("network.proxy.port", 8080);

    NSInteger networkProxyType = 0;
    NSString *t = conf_get_nsstr ("network.proxy.type", "HTTP");
    const char *type = t.UTF8String;
    if (!strcasecmp (type, "HTTP")) {
        networkProxyType = 0;
    }
    else if (!strcasecmp (type, "HTTP_1_0")) {
        networkProxyType = 1;
    }
    else if (!strcasecmp (type, "SOCKS4")) {
        networkProxyType = 2;
    }
    else if (!strcasecmp (type, "SOCKS5")) {
        networkProxyType = 3;
    }
    else if (!strcasecmp (type, "SOCKS4A")) {
        networkProxyType = 4;
    }
    else if (!strcasecmp (type, "SOCKS5_HOSTNAME")) {
        networkProxyType = 5;
    }
    [self.networkProxyTypePopupButton selectItemAtIndex:networkProxyType];

    self.networkProxyUserNameTextField.stringValue = conf_get_nsstr ("network.proxy.username", "");
    self.networkProxyPasswordTextField.stringValue = conf_get_nsstr ("network.proxy.password", "");
    self.networkProxyUserAgentTextField.stringValue = conf_get_nsstr ("network.http_user_agent", "");

    // Content-type mapping
    [self initContentTypeMapping];
}

- (void)saveContentTypeMapping {
    char mapstr[2048] = "";
    int s = sizeof (mapstr);
    char *p = mapstr;

    for (ContentTypeMap *m in self.contentTypeMappings) {
        const char *ct = m.contentType ? m.contentType.UTF8String : "";
        const char *plugins = m.plugins ? m.plugins.UTF8String : "";
        int l = snprintf (p, s, "\"%s\" {%s} ", ct, plugins);
        p += l;
        s -= l;
        if (s <= 0) {
            break;
        }
    }

    deadbeef->conf_set_str ("network.ctmapping", mapstr);
    deadbeef->conf_save ();

    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)resetContentTypeMapping:(id)sender {
    deadbeef->conf_set_str ("network.ctmapping", DDB_DEFAULT_CTMAPPING);
    [self initContentTypeMapping];
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)segmentedControlAction:(NSSegmentedControl *)sender {
    NSInteger selectedSegment = sender.selectedSegment;

    switch (selectedSegment) {
    case 0: {
        ContentTypeMap *map = [[ContentTypeMap alloc] initWithContentType:@"" plugins:@""];
        [self.contentTypeMappings addObject:map];
        [self.contentTypeMappingTableView reloadData];
        NSInteger newRow = self.contentTypeMappings.count - 1;
        [self.contentTypeMappingTableView selectRowIndexes:[NSIndexSet indexSetWithIndex:newRow] byExtendingSelection:NO];
        [self.contentTypeMappingTableView scrollRowToVisible:newRow];
        [self saveContentTypeMapping];
        break;
    }
    case 1: {
        NSIndexSet *selectedRows = self.contentTypeMappingTableView.selectedRowIndexes;
        if (selectedRows.count > 0) {
            [self.contentTypeMappings removeObjectsAtIndexes:selectedRows];
            [self.contentTypeMappingTableView reloadData];
            [self saveContentTypeMapping];
        }
        break;
    }
    }
}

- (IBAction)contentTypeCellAction:(NSTextField *)sender {
    NSInteger row = [self.contentTypeMappingTableView rowForView:sender];
    if (row < 0 || row >= (NSInteger)self.contentTypeMappings.count) {
        return;
    }
    self.contentTypeMappings[row].contentType = sender.stringValue;
    [self saveContentTypeMapping];
}

- (IBAction)pluginsCellAction:(NSTextField *)sender {
    NSInteger row = [self.contentTypeMappingTableView rowForView:sender];
    if (row < 0 || row >= (NSInteger)self.contentTypeMappings.count) {
        return;
    }
    self.contentTypeMappings[row].plugins = sender.stringValue;
    [self saveContentTypeMapping];
}

- (void)initContentTypeMapping {
    self.contentTypeMappings = [NSMutableArray new];

    char ctmap_str[2048];
    deadbeef->conf_get_str ("network.ctmapping", DDB_DEFAULT_CTMAPPING, ctmap_str, sizeof (ctmap_str));
    ddb_ctmap_t *ctmap = ddb_ctmap_init_from_string (ctmap_str);
    if (ctmap) {
        ddb_ctmap_t *m = ctmap;
        while (m) {
            NSString *plugins = @"";
            for (int i = 0; m->plugins[i]; i++) {
                if (i != 0) {
                    plugins = [plugins stringByAppendingString:@" "];
                }
                plugins = [plugins stringByAppendingString:@(m->plugins[i])];
            }

            ContentTypeMap *map = [[ContentTypeMap alloc] initWithContentType:@(m->ct) plugins:plugins];
            [self.contentTypeMappings addObject:map];

            m = m->next;
        }

        ddb_ctmap_free (ctmap);
    }

    [self.contentTypeMappingTableView reloadData];
}

#pragma mark - NSTableViewDataSource

- (NSInteger)numberOfRowsInTableView:(NSTableView *)tableView {
    return self.contentTypeMappings.count;
}

#pragma mark - NSTableViewDelegate

- (NSView *)tableView:(NSTableView *)tableView viewForTableColumn:(NSTableColumn *)tableColumn row:(NSInteger)row {
    NSTableCellView *cellView = [tableView makeViewWithIdentifier:tableColumn.identifier owner:self];
    if (cellView == nil) {
        cellView = [[NSTableCellView alloc] initWithFrame:NSMakeRect(0, 0, tableColumn.width, 17)];
        cellView.identifier = tableColumn.identifier;
        NSTextField *tf = [[NSTextField alloc] initWithFrame:cellView.bounds];
        tf.autoresizingMask = NSViewWidthSizable | NSViewMinYMargin;
        tf.bordered = NO;
        tf.drawsBackground = NO;
        tf.editable = YES;
        tf.selectable = YES;
        tf.lineBreakMode = NSLineBreakByTruncatingTail;
        tf.cell.sendsActionOnEndEditing = YES;
        tf.font = [NSFont systemFontOfSize:NSFont.systemFontSize];
        tf.target = self;
        if ([tableColumn.identifier isEqualToString:@"contentType"]) {
            tf.action = @selector(contentTypeCellAction:);
        }
        else if ([tableColumn.identifier isEqualToString:@"plugins"]) {
            tf.action = @selector(pluginsCellAction:);
        }
        cellView.textField = tf;
        [cellView addSubview:tf];
    }
    ContentTypeMap *map = self.contentTypeMappings[row];
    if ([tableColumn.identifier isEqualToString:@"contentType"]) {
        cellView.textField.stringValue = map.contentType ?: @"";
    }
    else if ([tableColumn.identifier isEqualToString:@"plugins"]) {
        cellView.textField.stringValue = map.plugins ?: @"";
    }
    return cellView;
}

#pragma mark - Proxy actions

- (IBAction)enableNetworkProxyAction:(NSButton *)sender {
    deadbeef->conf_set_int ("network.proxy", sender.state == NSControlStateValueOn);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)networkProxyAddressAction:(NSTextField *)sender {
    deadbeef->conf_set_str ("network.proxy.address", (sender.stringValue ?: @"").UTF8String);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)networkProxyPortAction:(NSTextField *)sender {
    NSInteger port = sender.integerValue;
    deadbeef->conf_set_int ("network.proxy.port", (int)(port ?: 8080));
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)networkProxyTypeAction:(NSPopUpButton *)sender {
    const char *type = NULL;
    switch (sender.indexOfSelectedItem) {
    case 0:
        type = "HTTP";
        break;
    case 1:
        type = "HTTP_1_0";
        break;
    case 2:
        type = "SOCKS4";
        break;
    case 3:
        type = "SOCKS5";
        break;
    case 4:
        type = "SOCKS4A";
        break;
    case 5:
        type = "SOCKS5_HOSTNAME";
        break;
    default:
        type = "HTTP";
        break;
    }

    deadbeef->conf_set_str ("network.proxy.type", type);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)networkProxyUserNameAction:(NSTextField *)sender {
    deadbeef->conf_set_str ("network.proxy.username", (sender.stringValue ?: @"").UTF8String);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)networkProxyPasswordAction:(NSSecureTextField *)sender {
    deadbeef->conf_set_str ("network.proxy.password", (sender.stringValue ?: @"").UTF8String);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

- (IBAction)networkProxyUserAgentAction:(NSTextField *)sender {
    deadbeef->conf_set_str ("network.http_user_agent", (sender.stringValue ?: @"").UTF8String);
    deadbeef->sendmessage (DB_EV_CONFIGCHANGED, 0, 0, 0);
}

@end
