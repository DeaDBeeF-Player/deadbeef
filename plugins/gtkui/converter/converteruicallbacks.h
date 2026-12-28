#include <gtk/gtk.h>

void
on_converter_output_format_changed     (GtkComboBox     *combobox,
                                        gpointer         user_data);

void
on_converter_output_browse_clicked     (GtkButton       *button,
                                        gpointer         user_data);

void
on_output_folder_changed               (GtkEditable     *editable,
                                        gpointer         user_data);

void
on_numthreads_changed                  (GtkEditable     *editable,
                                        gpointer         user_data);

void
on_overwrite_action_changed            (GtkComboBox     *combobox,
                                        gpointer         user_data);

void
on_preserve_folders_toggled            (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_output_file_changed                 (GtkEditable     *editable,
                                        gpointer         user_data);

void
on_write_to_source_folder_toggled      (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_bypass_same_format_toggled          (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_retag_after_copy_toggled            (GtkToggleButton *togglebutton,
                                        gpointer         user_data);
