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
#import "PlaylistHeaderView.h"

@interface PlaylistHeaderView (Tests)
@property (nonatomic,readonly) NSColor *separatorColor;
@property (nonatomic,readonly) NSDictionary *titleAttributes;
@end

@interface PlaylistHeaderViewTests : XCTestCase
@end

@implementation PlaylistHeaderViewTests

/// The brightness of a color as it's drawn with an appearance. The color is asked for with the appearance, as when drawing.
- (CGFloat)brightnessWithAppearance:(NSAppearanceName)name color:(NSColor *(^)(void))color {
    __block CGFloat brightness = -1;
    [[NSAppearance appearanceNamed:name] performAsCurrentDrawingAppearance:^{
        brightness = [color() colorUsingColorSpace:NSColorSpace.sRGBColorSpace].brightnessComponent;
    }];
    return brightness;
}

- (void)test_titleColor_ThemeChanges_FollowsTheTheme {
    PlaylistHeaderView *view = [[PlaylistHeaderView alloc] initWithFrame:NSMakeRect (0, 0, 200, 20)];
    NSColor *(^color)(void) = ^{
        return (NSColor *)view.titleAttributes[NSForegroundColorAttributeName];
    };

    XCTAssertLessThan ([self brightnessWithAppearance:NSAppearanceNameAqua color:color], 0.3);
    XCTAssertGreaterThan ([self brightnessWithAppearance:NSAppearanceNameDarkAqua color:color], 0.7);
    XCTAssertLessThan ([self brightnessWithAppearance:NSAppearanceNameAqua color:color], 0.3);
}

- (void)test_separatorColor_ThemeChanges_FollowsTheTheme {
    __block PlaylistHeaderView *view;
    [[NSAppearance appearanceNamed:NSAppearanceNameAqua] performAsCurrentDrawingAppearance:^{
        view = [[PlaylistHeaderView alloc] initWithFrame:NSMakeRect (0, 0, 200, 20)];
    }];
    NSColor *(^color)(void) = ^{
        return view.separatorColor;
    };

    CGFloat light = [self brightnessWithAppearance:NSAppearanceNameAqua color:color];
    CGFloat dark = [self brightnessWithAppearance:NSAppearanceNameDarkAqua color:color];
    XCTAssertGreaterThan (dark, light + 0.1);
}

@end
