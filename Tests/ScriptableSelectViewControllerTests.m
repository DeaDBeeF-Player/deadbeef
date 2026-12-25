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
#import "ScriptableNodeEditorWindowController.h"
#import "ScriptableSelectViewController.h"
#include "scriptable/scriptable.h"

// The editor isn't opened here: the tests change the list with the data source, as the editor does
@implementation ScriptableNodeEditorWindowController
@end

@interface ScriptableSelectViewController (Tests) <ScriptableItemDelegate>
@end

/// Tests which item is selected after the list was changed in the editor.
@interface ScriptableSelectViewControllerTests : XCTestCase <ScriptableSelectDelegate>

@property (nonatomic) scriptableItem_t *list;
@property (nonatomic) ScriptableTableDataSource *dataSource;
@property (nonatomic) ScriptableSelectViewController *controller;
@property (nonatomic) NSMutableArray<NSString *> *selectedAtChange; // the item which is selected when the delegate is told

@end

@implementation ScriptableSelectViewControllerTests

- (void)setUp {
    self.list = scriptableItemAlloc();
    for (NSString *name in @[@"a", @"b", @"c"]) {
        scriptableItemAddSubItem(self.list, [self itemWithName:name]);
    }
    self.selectedAtChange = [NSMutableArray new];
    self.dataSource = [ScriptableTableDataSource dataSourceWithScriptable:self.list];
    self.controller = [ScriptableSelectViewController new];
    (void)self.controller.view;
    self.controller.dataSource = self.dataSource;
    self.controller.delegate = self;
    self.dataSource.delegate = self.controller;
}

- (void)tearDown {
    self.controller = nil;
    self.dataSource = nil;
    scriptableItemFree(self.list);
    self.list = NULL;
}

- (scriptableItem_t *)itemWithName:(NSString *)name {
    scriptableItem_t *item = scriptableItemAlloc();
    scriptableItemSetPropertyValueForKey(item, name.UTF8String, "name");
    return item;
}

- (NSString *)selectedName {
    scriptableItem_t *item = self.controller.selectedItem;
    return item != NULL ? @(scriptableItemPropertyValueForKey(item, "name")) : @"(none)";
}

- (void)select:(NSInteger)index {
    [self.controller selectItem:[self.dataSource itemAtIndex:index]];
}

- (void)scriptableSelectItemSelected:(scriptableItem_t *)item {
}

- (void)scriptableItemDidChange:(scriptableItem_t *)scriptable change:(ScriptableItemChange)change {
    [self.selectedAtChange addObject:self.selectedName];
}

- (void)test_removeSelected_lastOfList_selectsPrevious {
    [self select:2];
    [self.dataSource removeItemAtIndex:2];
    XCTAssertEqualObjects(self.selectedAtChange, @[@"b"]);
    XCTAssertEqual(self.controller.indexOfSelectedItem, 1);
}

- (void)test_removeSelected_middleOfList_selectsNext {
    [self select:1];
    [self.dataSource removeItemAtIndex:1];
    XCTAssertEqualObjects(self.selectedAtChange, @[@"c"]);
}

- (void)test_removeAll_selectsNothing {
    [self select:2];
    for (int i = 0; i < 3; i++) {
        [self.dataSource removeItemAtIndex:0];
    }
    NSArray *expected = @[@"c", @"c", @"(none)"];
    XCTAssertEqualObjects(self.selectedAtChange, expected);
    XCTAssertEqual(self.controller.indexOfSelectedItem, -1);
}

- (void)test_removeOther_beforeSelected_keepsSelected {
    [self select:1];
    [self.dataSource removeItemAtIndex:0];
    XCTAssertEqualObjects(self.selectedAtChange, @[@"b"]);
}

- (void)test_insert_beforeSelected_keepsSelected {
    [self select:1];
    [self.dataSource insertItem:[self itemWithName:@"new"] atIndex:0];
    XCTAssertEqualObjects(self.selectedAtChange, @[@"b"]);
}

- (void)test_rename_selected_keepsSelected {
    [self select:1];
    scriptableItemSetPropertyValueForKey([self.dataSource itemAtIndex:1], "renamed", "name");
    [self.controller scriptableItemDidChange:self.list change:ScriptableItemChangeUpdate];
    XCTAssertEqualObjects(self.selectedAtChange, @[@"renamed"]);
}

- (void)test_selectedItem_listChangedBySomethingElse_isNullPastItsEnd {
    [self select:2];
    self.dataSource.delegate = nil;
    [self.dataSource removeItemAtIndex:2];
    XCTAssertTrue(self.controller.selectedItem == NULL);
}

@end
