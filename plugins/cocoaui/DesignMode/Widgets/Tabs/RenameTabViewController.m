//
//  RenameTabViewController.m
//  deadbeef
//
//  Created by Oleksiy Yakovenko on 18/11/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import "Localization.h"
#import "RenameTabViewController.h"

@interface RenameTabViewController ()

@property (weak) IBOutlet NSTextField *nameTextField;

@end

@implementation RenameTabViewController

- (void)loadView {
    NSView *rootView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 219, 65)];

    NSTextField *nameTextField = [NSTextField textFieldWithString:@""];
    nameTextField.translatesAutoresizingMaskIntoConstraints = NO;
    nameTextField.lineBreakMode = NSLineBreakByClipping;
    nameTextField.cell.scrollable = YES;
    nameTextField.cell.sendsActionOnEndEditing = YES;
    [nameTextField setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *doneButton = [NSButton buttonWithTitle:_(@"Done") target:self action:@selector(doneAction:)];
    doneButton.translatesAutoresizingMaskIntoConstraints = NO;
    doneButton.keyEquivalent = @"\r";
    [doneButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    [rootView addSubview:nameTextField];
    [rootView addSubview:doneButton];

    [NSLayoutConstraint activateConstraints:@[
        [nameTextField.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor constant:8],
        [nameTextField.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-8],
        [nameTextField.topAnchor constraintEqualToAnchor:rootView.topAnchor constant:8],
        [nameTextField.widthAnchor constraintGreaterThanOrEqualToConstant:203],

        [doneButton.topAnchor constraintEqualToAnchor:nameTextField.bottomAnchor constant:8],
        [doneButton.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-8],
        [doneButton.bottomAnchor constraintEqualToAnchor:rootView.bottomAnchor constant:-8],
    ]];

    self.nameTextField = nameTextField;
    self.view = rootView;
}

- (void)viewDidLoad {
    [super viewDidLoad];

    self.nameTextField.stringValue = self.name;
}

- (IBAction)doneAction:(id)sender {
    self.name = self.nameTextField.stringValue;

    [self.delegate renameTabDone:self withName:self.name];
    if (self.popover == nil) {
        [NSApp endSheet:self.view.window returnCode:NSModalResponseOK];
    }
    else {
        [self.popover close];
    }
}

@end

