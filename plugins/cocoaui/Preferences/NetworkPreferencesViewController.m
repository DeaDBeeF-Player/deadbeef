//
//  NetworkPreferencesViewController.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 2/23/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#import "DdbShared.h"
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
