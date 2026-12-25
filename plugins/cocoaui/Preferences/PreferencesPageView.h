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

#import <Cocoa/Cocoa.h>

@class PreferencesFormView;

NS_ASSUME_NONNULL_BEGIN

/// The root view of a page of the settings which is as high as its form needs
@interface PreferencesPageView : NSView

/// The page has only the form
- (instancetype)initWithForm:(PreferencesFormView *)form;

/// The page has another view below the form, as wide as both columns together. It keeps the height which it has now.
- (instancetype)initWithForm:(PreferencesFormView *)form viewBelow:(NSView *)viewBelow;

/// The page has a tab view, and the form is in its first tab. The other tabs get the same size.
- (instancetype)initWithForm:(PreferencesFormView *)form tabLabel:(NSString *)tabLabel;

/// To add the other tabs. nil if the page has no tabs.
@property (nonatomic, readonly, nullable) NSTabView *tabView;

/// Takes this width, or more if a tab needs it, and the height which the form needs then
- (void)sizeToFitWidth:(CGFloat)width;

@end

NS_ASSUME_NONNULL_END
