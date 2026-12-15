//
//  SidebarSplitViewController.m
//  SplitViewApp
//
//  Created by Oleksiy Yakovenko on 7/6/20.
//

#import "SidebarSplitViewController.h"
#import "SidebarSplitViewItem.h"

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

@end
