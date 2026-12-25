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

NS_ASSUME_NONNULL_BEGIN

/// A checkbox with its text beside it, which continues on further lines if it's too long for the width of the view.
/// (NSButton doesn't ask for the height of a title of several lines.)
@interface WrappingCheckbox : NSStackView

/// The checkbox itself, with the state, the target and the action. What is set on it also applies to the text: the text of
/// a disabled checkbox is grey, and its tooltip shows over the text too.
@property (nonatomic, readonly) NSButton *button;

- (instancetype)initWithTitle:(NSString *)title target:(nullable id)target action:(nullable SEL)action;

@end

NS_ASSUME_NONNULL_END
