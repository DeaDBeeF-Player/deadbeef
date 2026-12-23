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
#import "KeyboardShortcutConverter.h"

@interface KeyboardShortcutConverterTests : XCTestCase

@property (nonatomic) KeyboardShortcutConverter *converter;
@property (nonatomic) NSString *forwardDelete;

@end

@implementation KeyboardShortcutConverterTests

- (void)setUp {
    self.converter = [KeyboardShortcutConverter new];
    self.forwardDelete = [NSString stringWithFormat:@"%C", (unichar)NSDeleteFunctionKey];
}

- (void)test_menuItemKeyEquivalent_recordedBackspace_isBackspaceCharacter {
    XCTAssertEqualObjects([self.converter menuItemKeyEquivalentFromKeyEquivalent:@"\x7f"], @"\b");
}

- (void)test_menuItemKeyEquivalent_otherKeys_areUnchanged {
    for (NSString *key in @[@"", @"\b", @"a", @" ", @"\r", self.forwardDelete]) {
        XCTAssertEqualObjects([self.converter menuItemKeyEquivalentFromKeyEquivalent:key], key);
    }
}

- (void)test_displayString_bothBackspaceCharacters_haveTheSameSymbol {
    XCTAssertEqualObjects([self.converter keyCombinationDisplayStringFromKeyEquivalent:@"\x7f" modifierMask:0], @"⌫");
    XCTAssertEqualObjects([self.converter keyCombinationDisplayStringFromKeyEquivalent:@"\b" modifierMask:0], @"⌫");
}

- (void)test_displayString_backspaceWithCommand_hasModifierSymbol {
    XCTAssertEqualObjects([self.converter keyCombinationDisplayStringFromKeyEquivalent:@"\b" modifierMask:NSEventModifierFlagCommand], @"⌘⌫");
}

- (void)test_displayString_forwardDelete_differsFromBackspace {
    XCTAssertEqualObjects([self.converter keyCombinationDisplayStringFromKeyEquivalent:self.forwardDelete modifierMask:NSEventModifierFlagFunction], @"⌦");
}

- (void)test_displayString_functionKeys_areNamedF1ToF35 {
    for (int i = 0; i < 35; i++) {
        NSString *key = [NSString stringWithFormat:@"%C", (unichar)(NSF1FunctionKey + i)];
        NSString *name = [NSString stringWithFormat:@"F%d", i + 1];
        XCTAssertEqualObjects([self.converter keyCombinationDisplayStringFromKeyEquivalent:key modifierMask:NSEventModifierFlagFunction], name);
    }
}

- (void)test_displayString_f13WithCommand_hasModifierSymbol {
    NSString *f13 = [NSString stringWithFormat:@"%C", (unichar)NSF13FunctionKey];
    XCTAssertEqualObjects([self.converter keyCombinationDisplayStringFromKeyEquivalent:f13 modifierMask:NSEventModifierFlagCommand | NSEventModifierFlagFunction], @"⌘F13");
}

- (void)test_displayString_insertAfterF35_isNotNamedAsFunctionKey {
    NSString *insert = [NSString stringWithFormat:@"%C", (unichar)NSInsertFunctionKey];
    XCTAssertEqualObjects([self.converter keyCombinationDisplayStringFromKeyEquivalent:insert modifierMask:0], insert);
}

@end
