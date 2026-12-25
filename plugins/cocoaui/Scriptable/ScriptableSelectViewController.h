//
//  ScriptableSelectViewController.h
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 4/24/19.
//  Copyright © 2019 Oleksiy Yakovenko. All rights reserved.
//

#import <Cocoa/Cocoa.h>
#include "scriptable/scriptable.h"
#include "scriptable/scriptable_model.h"
#import "ScriptableTableDataSource.h"
#import "ScriptableProtocols.h"

NS_ASSUME_NONNULL_BEGIN

@protocol ScriptableSelectDelegate

- (void)scriptableSelectItemSelected:(scriptableItem_t *)item;
- (void)scriptableItemDidChange:(scriptableItem_t *_Nonnull)scriptable change:(ScriptableItemChange)change;

@end

@interface ScriptableSelectViewController : NSViewController

@property (nonatomic,strong) IBOutlet ScriptableTableDataSource *dataSource;
@property (nonatomic,weak) NSObject<ScriptableSelectDelegate> *delegate;
@property (nonatomic,weak) NSObject<ScriptableErrorViewer> *errorViewer;
@property (nonatomic) scriptableModel_t *scriptableModel;

@property (nonatomic,readonly) NSInteger indexOfSelectedItem;

/// NULL if nothing is selected, or if the list was changed by something else since the last reload, and is shorter now.
@property (nonatomic,readonly,nullable) scriptableItem_t *selectedItem;

/// Keeps the selected item. If it was removed, its neighbour gets selected, without telling the delegate.
- (void)reloadData;
- (void)selectItem:(scriptableItem_t *)item;

@end

NS_ASSUME_NONNULL_END
