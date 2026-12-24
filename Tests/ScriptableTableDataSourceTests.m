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
#import "ScriptableTableDataSource.h"
#include <deadbeef/common.h>
#include "scriptable/scriptable.h"
#include "scriptable/scriptable_dsp.h"

/// Tests that the delegate is told about each change exactly once, when the list already has it.
@interface ScriptableTableDataSourceTests : XCTestCase <ScriptableItemDelegate>

@property (nonatomic) scriptableItem_t *list;
@property (nonatomic) ScriptableTableDataSource *dataSource;
@property (nonatomic) NSMutableArray<NSString *> *notifications;

@end

@implementation ScriptableTableDataSourceTests

- (void)setUp {
    self.list = scriptableItemAlloc();
    scriptableItemAddSubItem(self.list, [self itemWithName:"a"]);
    scriptableItemAddSubItem(self.list, [self itemWithName:"b"]);
    self.notifications = [NSMutableArray new];
    self.dataSource = [ScriptableTableDataSource dataSourceWithScriptable:self.list];
    self.dataSource.delegate = self;
}

- (void)tearDown {
    self.dataSource = nil;
    scriptableItemFree(self.list);
    self.list = NULL;
}

- (scriptableItem_t *)itemWithName:(const char *)name {
    scriptableItem_t *item = scriptableItemAlloc();
    scriptableItemSetPropertyValueForKey(item, name, "name");
    return item;
}

- (void)scriptableItemDidChange:(scriptableItem_t *)scriptable change:(ScriptableItemChange)change {
    NSMutableString *text = [NSMutableString stringWithFormat:@"%d:", (int)change];
    for (scriptableItem_t *c = scriptableItemChildren(scriptable); c; c = scriptableItemNext(c)) {
        [text appendFormat:@" %s", scriptableItemPropertyValueForKey(c, "name")];
    }
    [self.notifications addObject:text];
}

- (NSString *)change:(ScriptableItemChange)change names:(NSString *)names {
    return [NSString stringWithFormat:@"%d: %@", (int)change, names];
}

- (void)test_removeItem_notifiesOnceAfterRemoval {
    [self.dataSource removeItemAtIndex:0];
    XCTAssertEqualObjects(self.notifications, @[[self change:ScriptableItemChangeDelete names:@"b"]]);
}

- (void)test_removeItem_invalidIndex_doesNotNotify {
    [self.dataSource removeItemAtIndex:2];
    XCTAssertEqual(self.notifications.count, 0);
}

- (void)test_insertItem_notifiesOnceAfterInsertion {
    [self.dataSource insertItem:[self itemWithName:"c"] atIndex:1];
    XCTAssertEqualObjects(self.notifications, @[[self change:ScriptableItemChangeCreate names:@"a c b"]]);
}

- (void)test_duplicateItem_notifiesOnceAfterInsertion {
    [self.dataSource duplicateItem:[self.dataSource itemAtIndex:0] atIndex:1];
    XCTAssertEqualObjects(self.notifications, @[[self change:ScriptableItemChangeCreate names:@"a a (Copy) b"]]);
}

- (void)test_duplicateItem_dspPresets_savesCopyAndKeepsOriginal {
    // the presets are in a temporary folder of the test
    NSFileManager *fileManager = NSFileManager.defaultManager;
    NSString *folder = [NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString];
    NSString *dspFolder = [folder stringByAppendingPathComponent:@"presets/dsp"];
    XCTAssertTrue([fileManager createDirectoryAtPath:dspFolder withIntermediateDirectories:YES attributes:nil error:NULL]);
    XCTAssertTrue([fileManager createFileAtPath:[dspFolder stringByAppendingPathComponent:@"Test.txt"] contents:NSData.data attributes:nil]);
    NSString *savedConfDir = @(dbconfdir);
    strlcpy(dbconfdir, folder.UTF8String, sizeof (dbconfdir));

    scriptableDspInit(deadbeef);
    scriptableItem_t *root = scriptableItemAlloc();
    scriptableDspLoadPresets(root);
    ScriptableTableDataSource *presets = [ScriptableTableDataSource dataSourceWithScriptable:scriptableDspRoot(root)];
    XCTAssertEqual([presets numberOfRowsInTableView:[NSTableView new]], 2);

    [presets duplicateItem:[presets itemAtIndex:1] atIndex:2];
    [presets duplicateItem:[presets itemAtIndex:0] atIndex:1]; // the built-in, read-only one

    NSArray *files = [[fileManager contentsOfDirectoryAtPath:dspFolder error:NULL] sortedArrayUsingSelector:@selector(compare:)];
    NSArray *expectedFiles = @[@"Pass-through (Copy).txt", @"Test (Copy).txt", @"Test.txt"];
    XCTAssertEqualObjects(files, expectedFiles);

    scriptableItemFree(root);
    strlcpy(dbconfdir, savedConfDir.UTF8String, sizeof (dbconfdir));
    [fileManager removeItemAtPath:folder error:NULL];
}

@end
