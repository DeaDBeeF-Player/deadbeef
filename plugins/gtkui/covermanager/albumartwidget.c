/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2021 Oleksiy Yakovenko and other contributors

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
#include <string.h>
#include <stdlib.h>
#include <deadbeef/deadbeef.h>
#include "../support.h"
#include "../../artwork/artwork.h"
#include "albumartwidget.h"
#include "covermanager.h"
#include "gobjcache.h"
#include "../gtkui.h"

#define min(x, y) ((x) < (y) ? (x) : (y))

extern DB_functions_t *deadbeef;
extern int design_mode;

typedef enum {
    MODE_SELECTED,
    MODE_PLAYING,
    MODE_PLAYING_OR_SELECTED,
} albumart_mode_t;

typedef struct {
    ddb_gtkui_widget_t base;
    ddb_gtkui_widget_extended_api_t exapi;
    ddb_artwork_plugin_t *plugin;
    GtkWidget *drawing_area;
    GdkPixbuf *image;
    int64_t source_id;
    guint throttle_id;
    int64_t request_index;

    albumart_mode_t mode;

    gboolean updating_menu; // suppress menu event handlers
    GtkWidget *menu;
    GtkWidget *mode_playing_track;
    GtkWidget *mode_selected_track;
    GtkWidget *mode_playing_or_selected_track;
} w_albumart_t;

// The data of the drawing area which points to the w_albumart_t, while it exists
static const char _owner_key[] = "albumart";

static void
_release_image (w_albumart_t *w) {
    if (w->image != NULL) {
        gobj_unref (w->image);
        w->image = NULL;
    }
}

static void
_receive_cover (w_albumart_t *w, GdkPixbuf *img, GtkAllocation available_size) {
    _release_image (w);
    if (img != NULL) {
        covermanager_t *cm = covermanager_shared ();
        GtkAllocation original_size = { 0 };
        original_size.width = gdk_pixbuf_get_width (img);
        original_size.height = gdk_pixbuf_get_height (img);
        GtkAllocation desired_size = covermanager_desired_size_for_image_size (cm, original_size, available_size);
        w->image = covermanager_create_scaled_image (cm, img, desired_size);
    }
    gtk_widget_queue_draw (w->drawing_area);
}

static gboolean
_update (w_albumart_t *w) {
    if (w->plugin == NULL) {
        return FALSE;
    }

    w->throttle_id = 0;

    GtkAllocation frame;
    gtk_widget_get_allocation (GTK_WIDGET (w->drawing_area), &frame);

    if (frame.width == 0 || frame.height == 0) {
        return FALSE;
    }

    ddb_playItem_t *it = NULL;
    switch (w->mode) {
    case MODE_PLAYING_OR_SELECTED: {
        it = deadbeef->streamer_get_playing_track_safe ();
        if(it != NULL) {
            break;
        }
        // intentional fallthrough otherwise
    }
    case MODE_SELECTED: {
        int cursor = deadbeef->pl_get_cursor (PL_MAIN);
        if (cursor != -1) {
            ddb_playlist_t *plt = deadbeef->plt_get_curr ();
            if (plt == NULL) {
                gtk_widget_queue_draw (w->drawing_area);
                return FALSE;
            }
            it = deadbeef->plt_get_item_for_idx (plt, cursor, PL_MAIN);
            deadbeef->plt_unref (plt);
            plt = NULL;
        }
    } break;
    case MODE_PLAYING: {
        it = deadbeef->streamer_get_playing_track_safe ();
    } break;
    }

    if (it == NULL) {
        _release_image (w);
        gtk_widget_queue_draw (w->drawing_area);
        return FALSE;
    }
    w->plugin->cancel_queries_with_source_id (w->source_id);

    GtkAllocation availableSize = { 0 };
    availableSize.width = frame.width;
    availableSize.height = frame.height;

    int64_t currentIndex = w->request_index++;

    covermanager_t *cm = covermanager_shared ();

    // The widget can be destroyed before the cover is loaded. The drawing area then stays alive until the block runs,
    // but the pointer to the widget is removed from it, see _destroy.
    GtkWidget *drawing_area = g_object_ref (w->drawing_area);

    GdkPixbuf *image = covermanager_cover_for_track (cm, it, w->source_id, ^(GdkPixbuf *img) {
        w_albumart_t *owner = g_object_get_data (G_OBJECT (drawing_area), _owner_key);
        if (owner != NULL && currentIndex == owner->request_index - 1) {
            _receive_cover (owner, img, availableSize);
        }
        g_object_unref (drawing_area);
    });

    deadbeef->pl_item_unref (it);
    it = NULL;

    if (image != NULL) {
        // The block won't be called
        g_object_unref (drawing_area);

        _receive_cover (w, image, availableSize);
        gobj_unref (image);
    }

    gtk_widget_queue_draw (w->drawing_area);

    return FALSE;
}

static void
_throttled_update (w_albumart_t *w) {
    if (w->plugin == NULL) {
        return;
    }
    if (w->throttle_id != 0) {
        g_source_remove (w->throttle_id);
    }
    w->throttle_id = g_timeout_add (10, (gboolean (*) (void *))_update, w);
}

static gboolean
_size_did_change (GtkWidget *self, GdkEventConfigure *event, w_albumart_t *w) {
    _throttled_update (w);
    return FALSE;
}

static gboolean
_throttled_update_cb (void *user_data) {
    _throttled_update (user_data);
    return FALSE;
}

static int
_message (ddb_gtkui_widget_t *base, uint32_t id, uintptr_t ctx, uint32_t p1, uint32_t p2) {
    w_albumart_t *w = (w_albumart_t *)base;
    if (w->plugin == NULL) {
        return FALSE;
    }
    switch (id) {
    case DB_EV_PLAYLISTCHANGED:
    case DB_EV_PLAYLISTSWITCHED:
    case DB_EV_CURSOR_MOVED:
        g_idle_add (_throttled_update_cb, w);
        break;
    }
    return 0;
}

static gboolean
_draw_event (GtkWidget *widget, cairo_t *cr, gpointer user_data) {
    w_albumart_t *w = user_data;
    if (w->plugin == NULL) {
        return FALSE;
    }

    GtkAllocation a;
    gtk_widget_get_allocation (widget, &a);

#if !GTK_CHECK_VERSION(3, 0, 0)
    gtk_paint_flat_box (gtk_widget_get_style (widget), gtk_widget_get_window (widget), GTK_STATE_NORMAL, GTK_SHADOW_NONE, &a, widget, NULL, 0, 0, a.width, a.height);
#else
    GtkStyleContext *context = gtk_widget_get_style_context (widget);
    gtk_render_background (context, cr, 0, 0, a.width, a.height);
#endif

    if (a.width < 8 || a.height < 8) {
        return TRUE;
    }

    if (w->image == NULL) {
        return TRUE;
    }

    const int pw = gdk_pixbuf_get_width (w->image);
    const int ph = gdk_pixbuf_get_height (w->image);
    cairo_rectangle (cr, 0, 0, a.width, a.height);
    if (pw > a.width || ph > a.height || (pw < a.width && ph < a.height)) {
        const double scale = min (a.width / (double)pw, a.height / (double)ph);
        cairo_translate (cr, (a.width - a.width * scale) / 2., (a.height - a.height * scale) / 2.);
        cairo_scale (cr, scale, scale);
        cairo_pattern_set_filter (cairo_get_source (cr), CAIRO_FILTER_FAST);
    }
    gdk_cairo_set_source_pixbuf (cr, w->image, (a.width - pw) / 2., (a.height - ph) / 2.);
    cairo_fill (cr);

    return TRUE;
}

#if !GTK_CHECK_VERSION(3, 0, 0)
static gboolean
_expose_event (GtkWidget *widget, GdkEventExpose *event, gpointer user_data) {
    cairo_t *cr = gdk_cairo_create (gtk_widget_get_window (widget));
    gboolean res = _draw_event (widget, cr, user_data);
    cairo_destroy (cr);
    return res;
}
#endif

static void
_menu_update (w_albumart_t *s) {
    s->updating_menu = TRUE;
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (s->mode_playing_track), s->mode == MODE_PLAYING);
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (s->mode_selected_track), s->mode == MODE_SELECTED);
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (s->mode_playing_or_selected_track), s->mode == MODE_PLAYING_OR_SELECTED);
    s->updating_menu = FALSE;
}

static gboolean
_button_press (GtkWidget *self, GdkEventButton *event, gpointer user_data) {
    if (design_mode) {
        return FALSE;
    }
    w_albumart_t *s = user_data;

    if (event->type == GDK_BUTTON_PRESS && event->button == 3) {
        _menu_update (s);
        gtk_menu_popup_at_pointer (GTK_MENU (s->menu), NULL);
    }
    return TRUE;
}

static void
_menu_activate (GtkWidget *self, gpointer user_data) {
    w_albumart_t *s = user_data;

    if (s->updating_menu) {
        return;
    }

    if (self == s->mode_playing_track) {
        s->mode = MODE_PLAYING;
        _update (s);
    }
    else if (self == s->mode_selected_track) {
        s->mode = MODE_SELECTED;
        _update (s);
    }
    else if (self == s->mode_playing_or_selected_track) {
        s->mode = MODE_PLAYING_OR_SELECTED;
        _update (s);
    }
}

static void
_deserialize_from_keyvalues (ddb_gtkui_widget_t *widget, const char **keyvalues) {
    w_albumart_t *s = (w_albumart_t *)widget;

    s->mode = MODE_SELECTED;

    for (int i = 0; keyvalues[i]; i += 2) {
        if (!strcmp (keyvalues[i], "mode")) {
            if (!strcmp (keyvalues[i + 1], "playing")) {
                s->mode = MODE_PLAYING;
            }
            else if (!strcmp (keyvalues[i + 1], "playing_or_selected")) {
                s->mode = MODE_PLAYING_OR_SELECTED;
            }
        }
    }
}

static char const **
_serialize_to_keyvalues (ddb_gtkui_widget_t *widget) {
    w_albumart_t *s = (w_albumart_t *)widget;

    char const **keyvalues = calloc (3, sizeof (char *));

    keyvalues[0] = "mode";
    switch (s->mode) {
    case MODE_SELECTED:
        keyvalues[1] = "selected";
        break;
    case MODE_PLAYING:
        keyvalues[1] = "playing";
        break;
    case MODE_PLAYING_OR_SELECTED:
        keyvalues[1] = "playing_or_selected";
        break;
    }
    return keyvalues;
}

static void
_free_serialized_keyvalues (ddb_gtkui_widget_t *w, char const **keyvalues) {
    free (keyvalues);
}

// Called on the main thread, after the covermanager has dropped its cached covers.
static void
_covermanager_did_reset (void *user_data) {
    w_albumart_t *w = (w_albumart_t *)user_data;
    _throttled_update (w);
}

static void
_destroy (ddb_gtkui_widget_t *base) {
    w_albumart_t *w = (w_albumart_t *)base;
    if (w->plugin != NULL) {
        covermanager_remove_listener (covermanager_shared (), _covermanager_did_reset, w);
    }
    // The idle callbacks of the messages, and the throttled update: each call removes one of them
    while (g_source_remove_by_user_data (w)) {
    }
    w->throttle_id = 0;

    // Has the handlers which use the widget
    gtk_widget_destroy (w->menu);
    w->menu = NULL;

    // The blocks which still wait for a cover can keep the drawing area, but they must not find the widget
    g_signal_handlers_disconnect_matched (w->drawing_area, G_SIGNAL_MATCH_DATA, 0, 0, NULL, NULL, w);
    g_object_set_data (G_OBJECT (w->drawing_area), _owner_key, NULL);
    g_object_unref (w->drawing_area);
    w->drawing_area = NULL;

    _release_image (w);
}

ddb_gtkui_widget_t *
w_albumart_create (void) {
    w_albumart_t *w = malloc (sizeof (w_albumart_t));
    memset (w, 0, sizeof (w_albumart_t));

    w->base.widget = gtk_event_box_new ();
    w->base.message = _message;
    w->base.destroy = _destroy;
    w->drawing_area = g_object_ref_sink (gtk_drawing_area_new ()); // released in _destroy
    g_object_set_data (G_OBJECT (w->drawing_area), _owner_key, w);
    w->exapi._size = sizeof (ddb_gtkui_widget_extended_api_t);
    w->exapi.deserialize_from_keyvalues = _deserialize_from_keyvalues;
    w->exapi.serialize_to_keyvalues = _serialize_to_keyvalues;
    w->exapi.free_serialized_keyvalues = _free_serialized_keyvalues;
    gtk_widget_show (GTK_WIDGET (w->drawing_area));
    gtk_container_add (GTK_CONTAINER (w->base.widget), GTK_WIDGET (w->drawing_area));
    w_override_signals (w->base.widget, w);

    g_signal_connect (G_OBJECT (w->drawing_area), "configure-event", G_CALLBACK (_size_did_change), w);
#if !GTK_CHECK_VERSION(3, 0, 0)
    g_signal_connect_after ((gpointer)w->drawing_area, "expose_event", G_CALLBACK (_expose_event), w);
#else
    g_signal_connect_after ((gpointer)w->drawing_area, "draw", G_CALLBACK (_draw_event), w);
#endif
    w->plugin = (ddb_artwork_plugin_t *)deadbeef->plug_get_for_id ("artwork2");
    if (w->plugin != NULL) {
        w->source_id = w->plugin->allocate_source_id ();
        covermanager_add_listener (covermanager_shared (), _covermanager_did_reset, w);
    }

    g_signal_connect ((gpointer)w->base.widget, "button-press-event", G_CALLBACK (_button_press), w);

    w->menu = gtk_menu_new ();

    w->mode_playing_track = gtk_check_menu_item_new_with_mnemonic (_ ("Playing Track"));
    gtk_check_menu_item_set_draw_as_radio (GTK_CHECK_MENU_ITEM (w->mode_playing_track), TRUE);
    gtk_widget_show (w->mode_playing_track);

    w->mode_selected_track = gtk_check_menu_item_new_with_mnemonic (_ ("Selected Track"));
    gtk_check_menu_item_set_draw_as_radio (GTK_CHECK_MENU_ITEM (w->mode_selected_track), TRUE);
    gtk_widget_show (w->mode_selected_track);

    w->mode_playing_or_selected_track = gtk_check_menu_item_new_with_label (_ ("Playing or Selected Track"));
    gtk_check_menu_item_set_draw_as_radio (GTK_CHECK_MENU_ITEM (w->mode_playing_or_selected_track), TRUE);
    gtk_widget_show (w->mode_playing_or_selected_track);

    gtk_menu_shell_insert (GTK_MENU_SHELL (w->menu), w->mode_playing_track, 0);
    gtk_menu_shell_insert (GTK_MENU_SHELL (w->menu), w->mode_selected_track, 1);
    gtk_menu_shell_insert (GTK_MENU_SHELL (w->menu), w->mode_playing_or_selected_track, 2);

    g_signal_connect ((gpointer)w->mode_playing_track, "activate", G_CALLBACK (_menu_activate), w);
    g_signal_connect ((gpointer)w->mode_selected_track, "activate", G_CALLBACK (_menu_activate), w);
    g_signal_connect ((gpointer)w->mode_playing_or_selected_track, "activate", G_CALLBACK (_menu_activate), w);

    return (ddb_gtkui_widget_t *)w;
}
