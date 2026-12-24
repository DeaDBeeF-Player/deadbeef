//
/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2022 Oleksiy Yakovenko and other contributors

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



#import "ChiptuneVoicesViewController.h"
#import "Localization.h"

@interface ChiptuneVoicesViewController ()

@property (weak) IBOutlet NSButton *voice1;
@property (weak) IBOutlet NSButton *voice2;
@property (weak) IBOutlet NSButton *voice3;
@property (weak) IBOutlet NSButton *voice4;
@property (weak) IBOutlet NSButton *voice5;
@property (weak) IBOutlet NSButton *voice6;
@property (weak) IBOutlet NSButton *voice7;
@property (weak) IBOutlet NSButton *voice8;

@property (nonatomic) NSArray<NSButton *> *voiceButtons;

@end

@implementation ChiptuneVoicesViewController

- (void)loadView {
    NSView *rootView = [[NSView alloc] initWithFrame:NSMakeRect (0, 0, 429, 298)];

    NSTextField *label = [NSTextField labelWithString:_(@"Voices:")];
    label.translatesAutoresizingMaskIntoConstraints = NO;
    [label setContentHuggingPriority:251 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [label setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];

    NSMutableArray<NSView *> *arrangedViews = [NSMutableArray arrayWithObject:label];
    NSMutableArray<NSButton *> *buttons = [NSMutableArray arrayWithCapacity:8];
    for (NSInteger i = 0; i < 8; i++) {
        NSButton *button = [NSButton checkboxWithTitle:@"" target:self action:@selector(voiceToggled:)];
        button.translatesAutoresizingMaskIntoConstraints = NO;
        button.tag = i;
        button.state = NSControlStateValueOn;
        [button setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationVertical];
        [arrangedViews addObject:button];
        [buttons addObject:button];
    }

    NSStackView *stackView = [NSStackView stackViewWithViews:arrangedViews];
    stackView.translatesAutoresizingMaskIntoConstraints = NO;
    stackView.orientation = NSUserInterfaceLayoutOrientationHorizontal;
    stackView.alignment = NSLayoutAttributeCenterY;
    stackView.distribution = NSStackViewDistributionFillProportionally;
    stackView.detachesHiddenViews = YES;

    [rootView addSubview:stackView];

    [NSLayoutConstraint activateConstraints:@[
        [stackView.topAnchor constraintEqualToAnchor:rootView.topAnchor constant:8],
        [stackView.leadingAnchor constraintEqualToAnchor:rootView.leadingAnchor constant:8],
        [stackView.trailingAnchor constraintEqualToAnchor:rootView.trailingAnchor constant:-8],
        [stackView.bottomAnchor constraintLessThanOrEqualToAnchor:rootView.bottomAnchor constant:-8],
    ]];

    self.voice1 = buttons[0];
    self.voice2 = buttons[1];
    self.voice3 = buttons[2];
    self.voice4 = buttons[3];
    self.voice5 = buttons[4];
    self.voice6 = buttons[5];
    self.voice7 = buttons[6];
    self.voice8 = buttons[7];
    self.view = rootView;
}

- (void)viewDidLoad {
    [super viewDidLoad];

    self.voiceButtons = @[
        self.voice1,
        self.voice2,
        self.voice3,
        self.voice4,
        self.voice5,
        self.voice6,
        self.voice7,
        self.voice8,
    ];

    [self.delegate voicesViewDidLoad];
}

- (void)setVoice:(int)voice enabled:(BOOL)enabled {
    self.voiceButtons[voice].state = enabled ? NSControlStateValueOn : NSControlStateValueOff;
}

- (IBAction)voiceToggled:(NSButton *)sender {
    [self.delegate voiceDidToggle:sender.tag];
}

@end
