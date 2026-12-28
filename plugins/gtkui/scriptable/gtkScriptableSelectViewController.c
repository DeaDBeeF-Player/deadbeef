/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2023 Oleksiy Yakovenko and other contributors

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

#include <gtk/gtk.h>
#include <stdlib.h>
#include <string.h>
#include "support.h"
#include "../../../shared/scriptable/scriptable_localized.h"
#include "gtkScriptableSelectViewController.h"
#include "gtkScriptableListEditWindowController.h"

struct gtkScriptableSelectViewController_t {
    scriptableItem_t *scriptable;
    GtkWidget *view;
    GtkWidget *comboBox;
    GtkWidget *editButton;

    gboolean is_reloading;

    /// The selected item, to find it again after it was renamed.
    /// It may be deleted already, so it can only be compared with the items of the list.
    scriptableItem_t *selected_item;

    /// Index of the selected item when the menu was opened, to notice that the user has chosen it again
    int active_at_popup;

    gtkScriptableListEditWindowController_t *editListWindowController;
    gtkScriptableListEditWindowControllerDelegate_t list_edit_window_delegate;

    gtkScriptableSelectViewControllerDelegate_t *delegate;
    void *context;

    scriptableModel_t *model;
    scriptableModelAPI_t *model_api;
    int64_t model_listener_id;

    /// When true: ignore model notifications
    int updating_model;
};

static void
_selection_did_change (GtkComboBox *self, gpointer user_data);

static void
_popup_shown_did_change (GObject *object, GParamSpec *pspec, gpointer user_data);

static void
_edit_did_activate (GtkButton *self, gpointer user_data);

static void
_list_edit_window_did_close (gtkScriptableListEditWindowController_t *controller, void *context);

static void
_reload_data (gtkScriptableSelectViewController_t *self);

static void
_scriptable_did_change (
    gtkScriptableListEditWindowController_t *view_controller,
    gtkScriptableChange_t change_type,
    void *context);

static void
_reload_data (gtkScriptableSelectViewController_t *self);

static scriptableItem_t *
_get_selected_item (gtkScriptableSelectViewController_t *self);

gtkScriptableSelectViewController_t *
gtkScriptableSelectViewControllerNew (void) {
    gtkScriptableSelectViewController_t *self = calloc (1, sizeof (gtkScriptableSelectViewController_t));

    GtkWidget *hbox = gtk_hbox_new (FALSE, 8);
    gtk_widget_show (hbox);
    GtkWidget *comboBox = gtk_combo_box_text_new ();
    gtk_widget_show (comboBox);
    GtkWidget *button = gtk_button_new ();
    gtk_widget_show (button);

#if GTK_CHECK_VERSION(3, 0, 0)
    const char *edit_image = "text-editor-symbolic";
#else
    const char *edit_image = "gtk-edit";
#endif
    GtkWidget *image = gtk_image_new_from_icon_name (edit_image, GTK_ICON_SIZE_BUTTON);
    gtk_button_set_image (GTK_BUTTON (button), image);

    gtk_box_pack_start (GTK_BOX (hbox), comboBox, TRUE, TRUE, 0);
    gtk_box_pack_start (GTK_BOX (hbox), button, FALSE, TRUE, 0);

    self->view = hbox;
    self->comboBox = comboBox;
    self->editButton = button;

    g_signal_connect ((gpointer)comboBox, "changed", G_CALLBACK (_selection_did_change), self);

    g_signal_connect ((gpointer)comboBox, "notify::popup-shown", G_CALLBACK (_popup_shown_did_change), self);

    g_signal_connect ((gpointer)button, "clicked", G_CALLBACK (_edit_did_activate), self);

    g_object_ref (hbox);

    self->list_edit_window_delegate.window_did_close = _list_edit_window_did_close;
    self->list_edit_window_delegate.scriptable_did_change = _scriptable_did_change;

    return self;
}

void
gtkScriptableSelectViewControllerFree (gtkScriptableSelectViewController_t *self) {
    gtkScriptableSelectViewControllerSetModel (self, NULL);
    g_object_unref (self->view);
    free (self);
}

void
gtkScriptableSelectViewControllerSetScriptable (
    gtkScriptableSelectViewController_t *self,
    scriptableItem_t *scriptable) {
    self->scriptable = scriptable;
    gtkScriptableSelectViewControllerLoad (self);
}

void
gtkScriptableSelectViewControllerSetDelegate (
    gtkScriptableSelectViewController_t *self,
    gtkScriptableSelectViewControllerDelegate_t *delegate,
    void *context) {
    self->delegate = delegate;
    self->context = context;
}

static void
_update_current_from_model (gtkScriptableSelectViewController_t *self) {
    if (self->model == NULL) {
        return;
    }
    char *preset = self->model_api->get_active_name (self->model);
    scriptableItem_t *currentPreset = scriptableItemSubItemForName (self->scriptable, preset);
    if (currentPreset != NULL) {
        gtkScriptableSelectViewControllerSelectItem (self, currentPreset);
    }
    free (preset);
}

static void
_model_listener (struct scriptableModel_t *model, void *user_data) {
    gtkScriptableSelectViewController_t *self = user_data;
    if (self->updating_model) {
        return;
    }

    _update_current_from_model (self);
}

void
gtkScriptableSelectViewControllerSetModel (gtkScriptableSelectViewController_t *self, scriptableModel_t *model) {
    if (self->model != NULL) {
        self->model_api->remove_listener (self->model, self->model_listener_id);
        self->model_listener_id = 0;
        self->model_api = NULL;
    }
    self->model = model;
    if (model != NULL) {
        self->model_api = scriptableModelGetAPI (model);
        self->model_listener_id = self->model_api->add_listener (model, _model_listener, self);

        _update_current_from_model (self);
    }
}

void
gtkScriptableSelectViewControllerLoad (gtkScriptableSelectViewController_t *self) {
    _reload_data (self);
}

GtkWidget *
gtkScriptableSelectViewControllerGetView (gtkScriptableSelectViewController_t *self) {
    return self->view;
}

void
gtkScriptableSelectViewControllerSelectItem (gtkScriptableSelectViewController_t *self, scriptableItem_t *item) {
    int index = scriptableItemIndexOfChild (self->scriptable, item);
    if (index != -1) {
        gtk_combo_box_set_active (GTK_COMBO_BOX (self->comboBox), index);
    }
}

int
gtkScriptableSelectViewControllerIndexOfSelectedItem (gtkScriptableSelectViewController_t *self) {
    return gtk_combo_box_get_active (GTK_COMBO_BOX (self->comboBox));
}

static void
_apply_active_selection_to_model (scriptableItem_t *item, gtkScriptableSelectViewController_t *self) {
    if (self->model == NULL) {
        return;
    }
    const char *name = "";
    if (item != NULL) {
        name = scriptableItemPropertyValueForKey (item, "name");
    }
    self->updating_model = 1;
    self->model_api->set_active_name (self->model, name);
    self->updating_model = 0;
}

static scriptableItem_t *
_get_selected_item (gtkScriptableSelectViewController_t *self) {
    scriptableItem_t *item = NULL;

    int active = gtk_combo_box_get_active (GTK_COMBO_BOX (self->comboBox));
    if (active >= 0) {
        item = scriptableItemChildAtIndex (self->scriptable, active);
    }
    return item;
}

static void
_selection_did_change (GtkComboBox *comboBox, gpointer user_data) {
    gtkScriptableSelectViewController_t *self = user_data;
    if (self->is_reloading) {
        return;
    }
    scriptableItem_t *item = _get_selected_item (self);
    self->selected_item = item;

    if (self->delegate == NULL) {
        return;
    }

    _apply_active_selection_to_model (item, self);

    if (self->delegate != NULL && self->delegate->selection_did_change != NULL) {
        self->delegate->selection_did_change (self, item, self->context);
    }
}

static void
_menu_item_did_activate (GtkMenuItem *menu_item, gpointer user_data) {
    gtkScriptableSelectViewController_t *self = user_data;
    int active = gtk_combo_box_get_active (GTK_COMBO_BOX (self->comboBox));
    if (active == -1 || active != self->active_at_popup) {
        return; // "changed" was emitted
    }
    if (self->delegate == NULL || self->delegate->selection_did_repeat == NULL) {
        return;
    }

    scriptableItem_t *item = _get_selected_item (self);
    _apply_active_selection_to_model (item, self);
    self->delegate->selection_did_repeat (self, item, self->context);
}

// GtkComboBox doesn't emit "changed" when the user chooses the item which is selected already. Its menu items are
// activated then as well, but not when the menu is closed without a choice.
// With a theme which shows a list instead of a menu (appears-as-list) there are no menu items, and only "changed" works.
static void
_popup_shown_did_change (GObject *object, GParamSpec *pspec, gpointer user_data) {
    gtkScriptableSelectViewController_t *self = user_data;

    gboolean shown = FALSE;
    g_object_get (object, "popup-shown", &shown, NULL);
    if (!shown) {
        return; // comes before the activation of the chosen item
    }

    self->active_at_popup = gtk_combo_box_get_active (GTK_COMBO_BOX (self->comboBox));

    // The items are created again when the list changes
    for (GList *menu = gtk_menu_get_for_attach_widget (self->comboBox); menu != NULL; menu = menu->next) {
        GList *menu_items = gtk_container_get_children (GTK_CONTAINER (menu->data));
        for (GList *menu_item = menu_items; menu_item != NULL; menu_item = menu_item->next) {
            // The handler must be called after the one of GtkComboBox, which selects the item
            g_signal_handlers_disconnect_by_func (menu_item->data, _menu_item_did_activate, self);
            g_signal_connect_after (menu_item->data, "activate", G_CALLBACK (_menu_item_did_activate), self);
        }
        g_list_free (menu_items);
    }
}

static void
_list_edit_window_did_close (gtkScriptableListEditWindowController_t *controller, void *context) {
    gtkScriptableSelectViewController_t *self = context;

    if (self->editListWindowController != NULL) {
        gtkScriptableListEditWindowControllerFree (self->editListWindowController);
        self->editListWindowController = NULL;
    }
}

static void
_edit_did_activate (GtkButton *button, gpointer user_data) {
    gtkScriptableSelectViewController_t *self = user_data;

    if (self->editListWindowController != NULL) {
        gtkScriptableListEditWindowControllerFree (self->editListWindowController);
        self->editListWindowController = NULL;
    }

    if (!(scriptableItemFlags (self->scriptable) & SCRIPTABLE_FLAG_IS_LIST)) {
        // This item can't be anything else than a list
        return;
    }

    self->editListWindowController = gtkScriptableListEditWindowControllerNew ();
    gtkScriptableListEditWindowControllerSetScriptable (self->editListWindowController, self->scriptable);

    char *title = gtkScriptableEditDialogTitleForItem (self->scriptable);
    gtkScriptableListEditWindowControllerSetTitle (self->editListWindowController, title);
    free (title);
    gtkScriptableListEditWindowControllerSetDelegate (
        self->editListWindowController,
        &self->list_edit_window_delegate,
        self);

    gtkScriptableListEditWindowControllerRunModal (
        self->editListWindowController,
        GTK_WINDOW (gtk_widget_get_toplevel (self->view)));
}

static void
_scriptable_did_change (
    gtkScriptableListEditWindowController_t *view_controller,
    gtkScriptableChange_t change_type,
    void *context) {
    gtkScriptableSelectViewController_t *self = context;

    // The names in the list are the same when a property was changed
    if (change_type != ScriptableItemChangeProperty) {
        _reload_data (self);

        // The selected item may have a new name, or another one is selected because it was deleted.
        // That's not a choice of the user, so selection_did_change is not called.
        _apply_active_selection_to_model (_get_selected_item (self), self);
    }

    if (self->delegate != NULL && self->delegate->scriptable_did_change != NULL) {
        self->delegate->scriptable_did_change (self, change_type, self->context);
    }
}

static void
_reload_data (gtkScriptableSelectViewController_t *self) {
    self->is_reloading = TRUE;

    GtkTreeModel *model = gtk_combo_box_get_model (GTK_COMBO_BOX (self->comboBox));

    char *selected_text = NULL;

    GtkTreeIter iter;
    gboolean res = gtk_combo_box_get_active_iter (GTK_COMBO_BOX (self->comboBox), &iter);
    if (res) {
        gtk_tree_model_get (model, &iter, 0, &selected_text, -1);
        if (selected_text != NULL) {
            selected_text = strdup (selected_text);
        }
    }

    gtk_list_store_clear (GTK_LIST_STORE (model));

    if (self->scriptable == NULL) {
        self->selected_item = NULL;
        self->is_reloading = FALSE;
        free (selected_text);
        return;
    }

    int active = -1;
    int renamed = -1;

    int index = 0;
    for (scriptableItem_t *item = scriptableItemChildren (self->scriptable); item != NULL;
         item = scriptableItemNext (item), index++) {
        char *name = scriptableItemLocalizedFormattedName (item);
        gtk_combo_box_text_append_text (GTK_COMBO_BOX_TEXT (self->comboBox), name);

        if (selected_text != NULL && !strcmp (selected_text, name)) {
            active = index;
        }
        if (item == self->selected_item) {
            renamed = index;
        }

        free (name);
    }
    free (selected_text);
    selected_text = NULL;

    // No item has the name anymore: the selected item was renamed
    if (active == -1) {
        active = renamed;
    }

    // Selected item was deleted, select the first one
    if (active == -1 && index != 0) {
        active = 0;
    }

    if (active != -1) {
        gtk_combo_box_set_active (GTK_COMBO_BOX (self->comboBox), active);
    }
    self->selected_item = _get_selected_item (self);
    self->is_reloading = FALSE;
}
