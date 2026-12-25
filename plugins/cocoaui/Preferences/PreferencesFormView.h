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

/// The controls of a page of the settings in two columns: right-aligned labels of a fixed width, and the fields, which fill
/// the rest of the width. Long texts of labels and checkboxes continue on further lines, so the layout doesn't depend on
/// the language. The views of the rows are owned by the form.
@interface PreferencesFormView : NSGridView

- (instancetype)init;

/// A row with a control and its label. A label has no colon at the end.
- (void)addRowWithLabel:(NSString *)label view:(NSView *)view;

/// A text field with a label, or without one, below what the row above has
- (NSTextField *)addTextFieldWithLabel:(nullable NSString *)label target:(id)target action:(SEL)action;

/// A popup button. An item which is too long doesn't make it wider.
- (NSPopUpButton *)addPopUpButtonWithLabel:(NSString *)label titles:(NSArray<NSString *> *)titles target:(id)target action:(SEL)action;

/// A combo box with a list of suggested values
- (NSComboBox *)addComboBoxWithLabel:(NSString *)label values:(NSArray<NSString *> *)values target:(id)target action:(SEL)action;

/// The same, for an option of the checkbox above: it's indented, and has its label above it
- (NSComboBox *)addDependentComboBoxWithLabel:(NSString *)label values:(NSArray<NSString *> *)values target:(id)target action:(SEL)action;

/// Enables or disables a combo box together with its label
- (void)setComboBox:(NSComboBox *)comboBox enabled:(BOOL)enabled;

/// A slider, with its value at the right.
/// @param widestValues The place for the value is as wide as the widest of these texts
/// @return The label for the value
- (NSTextField *)addSlider:(NSSlider *)slider label:(NSString *)label widestValues:(NSArray<NSString *> *)widestValues;

/// A checkbox in the second column, with its text beside it
- (NSButton *)addCheckboxWithTitle:(NSString *)title target:(id)target action:(SEL)action;

/// The same, for an option of the checkbox in the row above: it's indented
- (NSButton *)addDependentCheckboxWithTitle:(NSString *)title target:(id)target action:(SEL)action;

/// A bold title across both columns
- (void)addHeaderWithTitle:(NSString *)title;

/// A line across both columns
- (void)addSeparator;

@end

NS_ASSUME_NONNULL_END
