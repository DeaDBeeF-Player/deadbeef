//
//  RenamePlaylistViewController.m
//  deadbeef
//
//  Created by Oleksiy Yakovenko on 21/11/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#import "Localization.h"
#import "RenamePlaylistViewController.h"

@interface RenamePlaylistViewController ()

@property (weak) IBOutlet NSTextField *nameTextField;

@end

@implementation RenamePlaylistViewController

- (void)loadView {
    NSView *rootView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 276, 65)];

    NSTextField *label = [NSTextField labelWithString:_(@"Rename playlist:")];
    label.translatesAutoresizingMaskIntoConstraints = NO;
    [label setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [label setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSTextField *nameTextField = [NSTextField textFieldWithString:@""];
    nameTextField.translatesAutoresizingMaskIntoConstraints = NO;
    nameTextField.lineBreakMode = NSLineBreakByClipping;
    nameTextField.cell.scrollable = YES;
    nameTextField.cell.sendsActionOnEndEditing = YES;
    [nameTextField setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *okButton = [NSButton buttonWithTitle:_(@"OK") target:self action:@selector(okAction:)];
    okButton.translatesAutoresizingMaskIntoConstraints = NO;
    okButton.keyEquivalent = @"\r";
    [okButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSButton *cancelButton = [NSButton buttonWithTitle:_(@"Cancel") target:self action:@selector(cancelAction:)];
    cancelButton.translatesAutoresizingMaskIntoConstraints = NO;
    cancelButton.keyEquivalent = @"\033";
    [cancelButton setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    [rootView addSubview:label];
    [rootView addSubview:nameTextField];
    [rootView addSubview:cancelButton];
    [rootView addSubview:okButton];

    [NSLayoutConstraint activateConstraints:@[
        [label.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor constant:8],
        [nameTextField.leadingAnchor constraintEqualToAnchor:label.trailingAnchor constant:8],
        [nameTextField.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-8],
        [nameTextField.topAnchor constraintEqualToAnchor:rootView.topAnchor constant:8],
        [nameTextField.firstBaselineAnchor constraintEqualToAnchor:label.firstBaselineAnchor],
        [nameTextField.widthAnchor constraintGreaterThanOrEqualToConstant:152],

        [okButton.topAnchor constraintEqualToAnchor:nameTextField.bottomAnchor constant:8],
        [okButton.trailingAnchor constraintEqualToAnchor:nameTextField.trailingAnchor],
        [okButton.bottomAnchor constraintEqualToAnchor:rootView.bottomAnchor constant:-8],
        [okButton.leadingAnchor constraintEqualToAnchor:cancelButton.trailingAnchor constant:14],
        [cancelButton.bottomAnchor constraintEqualToAnchor:okButton.bottomAnchor],
    ]];

    self.nameTextField = nameTextField;
    self.view = rootView;
}

- (void)viewDidLoad {
    [super viewDidLoad];

    self.nameTextField.stringValue = self.name;
}

- (IBAction)cancelAction:(id)sender {
    [self.popover close];
}

- (IBAction)okAction:(id)sender {
    self.name = self.nameTextField.stringValue;
    [self.delegate renamePlaylist:self doneWithName:self.nameTextField.stringValue];
    [self.popover close];
}

@end
