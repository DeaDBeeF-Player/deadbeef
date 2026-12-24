//
//  SidebarSplitViewController.m
//  SplitViewApp
//
//  Created by Oleksiy Yakovenko on 7/6/20.
//

#import <objc/runtime.h>
#import "Localization.h"
#import "SidebarSplitViewController.h"
#import "SidebarSplitViewItem.h"

#ifndef __APPLE__
// ApeKitten implements the method, but doesn't declare it
@interface NSSplitViewController (MenuValidation)
- (BOOL)validateMenuItem:(NSMenuItem *)menuItem;
@end
#endif

@interface SidebarSplitViewController ()

@property (nonatomic,readwrite) MainContentViewController* bodyViewController;
@property (nonatomic) id trackingItem;

@end


@implementation SidebarSplitViewController

- (void)loadView {
    if (self.splitView) {
        self.view = self.splitView;
    }
    else {
        [super loadView];
    }
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.splitView.wantsLayer = YES;
    self.splitView.vertical = YES;
    self.splitView.dividerStyle = NSSplitViewDividerStyleThin;

    NSSplitViewItem* sidebarItem = [NSSplitViewItem sidebarWithViewController:self.sidebarViewController];
    [self addSplitViewItem:sidebarItem];

    self.bodyViewController = [MainContentViewController new];

    NSSplitViewItem* bodyItem = [NSSplitViewItem splitViewItemWithViewController:self.bodyViewController];
    [self addSplitViewItem:bodyItem];

    self.splitView.autosaveName = @"MainWindowSplitView";
}

#ifndef __APPLE__
// ApeKitten sets the English title of the item, depending on the state of the sidebar
- (BOOL)validateMenuItem:(NSMenuItem *)menuItem {
    BOOL valid = [super validateMenuItem:menuItem];
    if (valid && sel_isEqual (menuItem.action, @selector(toggleSidebar:))) {
        NSSplitViewItem *sidebarItem = self.splitViewItems.firstObject;
        menuItem.title = sidebarItem.collapsed ? _(@"Show Sidebar") : _(@"Hide Sidebar");
    }
    return valid;
}
#endif

@end
