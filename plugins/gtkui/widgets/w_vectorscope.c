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

#include <gtk/gtk.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../../../shared/vectorscope/vectorscope.h"
#include "../../../shared/visrender/vectorscope_render.h"
#include "../drawing.h"
#include "../gtkui.h"
#include "../support.h"
#ifdef DDB_WARN_DEPRECATED
#    undef DDB_WARN_DEPRECATED
#endif
#include "../widgets.h"
#include "w_vectorscope.h"

// Space around the plot
#define PlotMargin 8

// Height of the area below the plot, which has the correlation meter
#define MeterHeight 28
#define MeterBarHeight 6
#define MeterMaxWidth 240

// Number of draw timer ticks (3 seconds at 30 fps) to keep drawing after the playback stops,
// to let the trace fade out.
#define COOL_DOWN_TICKS 90

#define MAX_FRAME_DURATION 0.1
#define CORRELATION_SMOOTHING_TIME 0.15

#define MIN_GAIN 0.25
#define MAX_GAIN 8.0
#define MIN_PERSISTENCE_TIME 50
#define MAX_PERSISTENCE_TIME 2000
#define MAX_LINE_WIDTH 8

static const float gains[] = { 0.5f, 1.f, 2.f, 4.f };
static const int line_widths[] = { 0, 1, 2 };

typedef enum {
    MENU_MODE,
    MENU_GAIN,
    MENU_LINE_WIDTH,
    MENU_PERSISTENCE,
    MENU_GRATICULE,
    MENU_CORRELATION,
} menu_kind_t;

typedef struct {
    ddb_gtkui_widget_t base;
    ddb_gtkui_widget_extended_api_t exapi;
    GtkWidget *drawarea;
    guint drawtimer;

    intptr_t mutex;

    gboolean is_listening;
    ddb_vectorscope_t vectorscope;
    ddb_vectorscope_draw_data_t draw_data;

    // settings
    ddb_vectorscope_mode_t mode;
    float gain;
    gboolean persistence;
    int persistence_time; // ms
    int line_width; // pixels, 0 is auto
    gboolean show_graticule;
    gboolean show_correlation;
    gboolean use_custom_trace_color;
    // the custom colors are remembered while the "use custom" options are off, if they were ever chosen
    gboolean custom_trace_color_set;
    GdkColor custom_trace_color;
    gboolean use_custom_background_color;
    gboolean custom_background_color_set;
    GdkColor custom_background_color;

    // The persistence image: the trace is drawn over the faded previous frame.
    cairo_surface_t *surf;
    int surf_size;
    uint32_t surf_background; // the color of the last background fill
    gboolean surf_is_idle_cleared;
    uint32_t fade_step;
    ddb_vis_mask_t trace_mask;

    // The persistence image with the graticule over it, at the device resolution
    cairo_surface_t *graticule_surf;
    int graticule_surf_size;
    ddb_vis_mask_t graticule_mask;

    float background_color[3];
    float trace_color[3];
    float text_color[3];

    // Measures the time between draws. GTimer is used since g_get_monotonic_time requires glib 2.28, and GTK2 builds may be older.
    GTimer *frame_timer;
    int cool_down;
    float smoothed_correlation;

    gboolean updating_menu; // suppress menu event handlers
    GtkWidget *menu;
    GtkWidget *mode_items[2];
    GtkWidget *gain_items[sizeof (gains) / sizeof (gains[0])];
    GtkWidget *line_width_items[sizeof (line_widths) / sizeof (line_widths[0])];
    GtkWidget *persistence_item;
    GtkWidget *graticule_item;
    GtkWidget *correlation_item;
    GtkWidget *preferences_item;
} w_vectorscope_t;

static const char *mode_keys[2] = {
    "lissajous",
    "goniometer",
};

static const char *
_mode_title (ddb_vectorscope_mode_t mode) {
    switch (mode) {
    case DDB_VECTORSCOPE_LISSAJOUS:
        return _("Lissajous");
    case DDB_VECTORSCOPE_GONIOMETER:
        return _("Goniometer");
    }
    return "";
}

static void
_reset_settings_to_defaults (w_vectorscope_t *w) {
    w->mode = DDB_VECTORSCOPE_GONIOMETER;
    w->gain = 1;
    w->persistence = TRUE;
    w->persistence_time = 300;
    w->line_width = 0;
    w->show_graticule = TRUE;
    w->show_correlation = TRUE;
    w->use_custom_trace_color = FALSE;
    w->custom_trace_color_set = FALSE;
    w->use_custom_background_color = FALSE;
    w->custom_background_color_set = FALSE;
}

/// The number of device pixels in a logical pixel
static int
_scale_factor (w_vectorscope_t *w) {
#if GTK_CHECK_VERSION(3, 10, 0)
    int scale = gtk_widget_get_scale_factor (w->drawarea);
    return scale > 0 ? scale : 1;
#else
    return 1;
#endif
}

#pragma mark - Colors

static void
_update_colors (w_vectorscope_t *w) {
    GdkColor color;
    if (w->use_custom_background_color && w->custom_background_color_set) {
        color = w->custom_background_color;
    }
    else {
        gtkui_get_vis_custom_background_color (&color);
    }
    w->background_color[0] = color.red / 65535.f;
    w->background_color[1] = color.green / 65535.f;
    w->background_color[2] = color.blue / 65535.f;

    if (w->use_custom_trace_color && w->custom_trace_color_set) {
        color = w->custom_trace_color;
    }
    else {
        gtkui_get_vis_custom_base_color (&color);
    }
    w->trace_color[0] = color.red / 65535.f;
    w->trace_color[1] = color.green / 65535.f;
    w->trace_color[2] = color.blue / 65535.f;

    w->text_color[0] = 0.5f;
    w->text_color[1] = 0.5f;
    w->text_color[2] = 0.5f;
}

#pragma mark - Vis data

static void
_vectorscope_audio_listener (void *ctx, const ddb_audio_data_t *data) {
    w_vectorscope_t *w = ctx;

    deadbeef->mutex_lock (w->mutex);
    ddb_vectorscope_process (&w->vectorscope, data->fmt->samplerate, data->fmt->channels, data->data, data->nframes);
    deadbeef->mutex_unlock (w->mutex);
}

static void
_vectorscope_update_listening (w_vectorscope_t *w) {
    gboolean is_visible = gtk_widget_get_mapped (w->drawarea);
    if (w->is_listening && !is_visible) {
        deadbeef->vis_waveform_unlisten (w);
        w->is_listening = FALSE;
    }
    else if (!w->is_listening && is_visible) {
        deadbeef->vis_waveform_listen (w, _vectorscope_audio_listener);
        w->is_listening = TRUE;
    }
}

static void
_vectorscope_unmap (GtkWidget *self, gpointer user_data) {
    _vectorscope_update_listening (user_data);
}

#pragma mark - Widget

void
w_vectorscope_destroy (ddb_gtkui_widget_t *widget) {
    w_vectorscope_t *w = (w_vectorscope_t *)widget;
    deadbeef->vis_waveform_unlisten (widget);
    if (w->drawtimer) {
        g_source_remove (w->drawtimer);
        w->drawtimer = 0;
    }
    if (w->surf) {
        cairo_surface_destroy (w->surf);
        w->surf = NULL;
    }
    if (w->graticule_surf) {
        cairo_surface_destroy (w->graticule_surf);
        w->graticule_surf = NULL;
    }
    ddb_vis_mask_dealloc (&w->trace_mask);
    ddb_vis_mask_dealloc (&w->graticule_mask);

    ddb_vectorscope_dealloc (&w->vectorscope);
    ddb_vectorscope_draw_data_dealloc (&w->draw_data);

    if (w->mutex) {
        deadbeef->mutex_free (w->mutex);
        w->mutex = 0;
    }

    if (w->frame_timer != NULL) {
        g_timer_destroy (w->frame_timer);
        w->frame_timer = NULL;
    }
}

static gboolean
_vectorscope_draw_cb (void *data) {
    w_vectorscope_t *w = data;
    gtk_widget_queue_draw (w->drawarea);
    return TRUE;
}

void
w_vectorscope_init (ddb_gtkui_widget_t *widget) {
    w_vectorscope_t *w = (w_vectorscope_t *)widget;
    if (w->drawtimer) {
        g_source_remove (w->drawtimer);
        w->drawtimer = 0;
    }
    w->drawtimer = g_timeout_add (33, _vectorscope_draw_cb, w);
}

#pragma mark - Drawing

typedef struct {
    // center and half of the side of the plot square, in widget coordinates
    double cx;
    double cy;
    double half;
} plot_t;

static plot_t
_plot_for_allocation (w_vectorscope_t *w, GtkAllocation a) {
    double available_height = a.height - (w->show_correlation ? MeterHeight : 0);
    double half = fmin (a.width, available_height) / 2 - PlotMargin;
    plot_t plot = { .cx = a.width / 2.0, .cy = available_height / 2.0, .half = half > 0 ? half : 0 };
    return plot;
}

static uint32_t
_background_pixel (w_vectorscope_t *w) {
    return ddb_vis_rgb (w->background_color[0], w->background_color[1], w->background_color[2]);
}

/// The background of the widget, with the same rounding as in the pixel buffers, to avoid a visible plot square
static void
_set_source_background (w_vectorscope_t *w, cairo_t *cr) {
    uint32_t pixel = _background_pixel (w);
    cairo_set_source_rgb (cr, ((pixel >> 16) & 0xff) / 255.0, ((pixel >> 8) & 0xff) / 255.0, (pixel & 0xff) / 255.0);
}

/// Direct access to the pixels of an image surface. Call cairo_surface_flush before, and cairo_surface_mark_dirty after.
static ddb_vis_surface_t
_vis_surface (cairo_surface_t *surf) {
    ddb_vis_surface_t surface = {
        .pixels = (uint32_t *)cairo_image_surface_get_data (surf),
        .width = cairo_image_surface_get_width (surf),
        .height = cairo_image_surface_get_height (surf),
        .stride = cairo_image_surface_get_stride (surf),
    };
    if (surface.pixels == NULL) {
        surface.width = surface.height = 0;
    }
    return surface;
}

static void
_surface_fill_background (w_vectorscope_t *w) {
    cairo_surface_flush (w->surf);
    ddb_vis_surface_t image = _vis_surface (w->surf);
    w->surf_background = _background_pixel (w);
    ddb_vis_fill (&image, w->surf_background);
    cairo_surface_mark_dirty (w->surf);
}

static void
_surface_ensure (w_vectorscope_t *w, int size) {
    if (w->surf != NULL && w->surf_size == size) {
        return;
    }
    if (w->surf != NULL) {
        cairo_surface_destroy (w->surf);
    }
    w->surf = cairo_image_surface_create (CAIRO_FORMAT_RGB24, size, size);
    w->surf_size = size;
    _surface_fill_background (w);
}

/// Fade the previous frame towards the background, and draw the trace over it
static void
_surface_draw_trace (w_vectorscope_t *w, double fade) {
    int scale = _scale_factor (w);
    ddb_vectorscope_render_params_t params = {
        .background_color = _background_pixel (w),
        .trace_color = ddb_vis_rgb (w->trace_color[0], w->trace_color[1], w->trace_color[2]),
        .line_width = w->line_width > 0 ? (float)w->line_width / scale : 1,
        .opacity = w->persistence ? 0.85f : 1.f,
        .fade = (float)fade,
        .fade_step = w->fade_step++,
    };

    cairo_surface_flush (w->surf);
    ddb_vis_surface_t image = _vis_surface (w->surf);
    ddb_vectorscope_render_trace (&image, &w->draw_data, &params, &w->trace_mask);
    cairo_surface_mark_dirty (w->surf);
}

/// Paint the persistence image with the graticule over it
static void
_draw_plot_with_graticule (w_vectorscope_t *w, cairo_t *cr, plot_t plot) {
    int scale = _scale_factor (w);
    // the graticule of an odd sized plot reaches half a pixel outside of the image, hence 1 pixel of padding
    double x = floor (plot.cx - plot.half) - 1;
    double y = floor (plot.cy - plot.half) - 1;
    int size = (w->surf_size + 2) * scale;

    if (w->graticule_surf == NULL || w->graticule_surf_size != size) {
        if (w->graticule_surf != NULL) {
            cairo_surface_destroy (w->graticule_surf);
        }
        w->graticule_surf = cairo_image_surface_create (CAIRO_FORMAT_RGB24, size, size);
        w->graticule_surf_size = size;
    }

    cairo_t *frame_cr = cairo_create (w->graticule_surf);
    _set_source_background (w, frame_cr);
    cairo_paint (frame_cr);
    cairo_scale (frame_cr, scale, scale);
    cairo_set_source_surface (frame_cr, w->surf, 1, 1);
    cairo_paint (frame_cr);
    cairo_destroy (frame_cr);

    cairo_surface_flush (w->graticule_surf);
    ddb_vis_surface_t frame = _vis_surface (w->graticule_surf);
    ddb_vectorscope_render_graticule (
        &frame,
        (float)((floor (plot.cx) - x) * scale),
        (float)((floor (plot.cy) - y) * scale),
        (float)(plot.half * scale),
        (float)scale,
        &w->graticule_mask);
    cairo_surface_mark_dirty (w->graticule_surf);

    cairo_save (cr);
    cairo_translate (cr, x, y);
    cairo_scale (cr, 1.0 / scale, 1.0 / scale);
    cairo_set_source_surface (cr, w->graticule_surf, 0, 0);
    cairo_paint (cr);
    cairo_restore (cr);
}

typedef enum {
    LabelPositionTop,
    LabelPositionRight,
    LabelPositionTopLeft,
    LabelPositionTopRight,
} label_position_t;

static void
_draw_label (w_vectorscope_t *w, cairo_t *cr, const char *text, label_position_t position, plot_t plot) {
    cairo_text_extents_t extents;
    cairo_text_extents (cr, text, &extents);

    const double inset = 4;
    double left = plot.cx - plot.half;
    double right = plot.cx + plot.half;
    double top = plot.cy - plot.half;

    // the text is positioned by its baseline
    double x;
    double y;
    switch (position) {
    case LabelPositionTop:
        x = plot.cx - extents.x_advance / 2;
        y = top + inset + extents.height;
        break;
    case LabelPositionRight:
        x = right - inset - extents.x_advance;
        y = plot.cy + extents.height / 2;
        break;
    case LabelPositionTopLeft:
        x = left + inset;
        y = top + inset + extents.height;
        break;
    case LabelPositionTopRight:
    default:
        x = right - inset - extents.x_advance;
        y = top + inset + extents.height;
        break;
    }
    cairo_move_to (cr, x, y);
    cairo_show_text (cr, text);
}

static void
_draw_labels (w_vectorscope_t *w, cairo_t *cr, plot_t plot) {
    cairo_set_source_rgb (cr, w->text_color[0], w->text_color[1], w->text_color[2]);
    cairo_set_font_size (cr, 10);

    switch (w->mode) {
    case DDB_VECTORSCOPE_LISSAJOUS:
        // L is on the X axis, R is on the Y axis, the diagonals are the mono (L=R) and the side (L=-R) signals
        _draw_label (w, cr, "R", LabelPositionTop, plot);
        _draw_label (w, cr, "L", LabelPositionRight, plot);
        _draw_label (w, cr, "S", LabelPositionTopLeft, plot);
        _draw_label (w, cr, "M", LabelPositionTopRight, plot);
        break;
    case DDB_VECTORSCOPE_GONIOMETER:
        // M is vertical, S is horizontal, and L and R are on the diagonals
        _draw_label (w, cr, "M", LabelPositionTop, plot);
        _draw_label (w, cr, "S", LabelPositionRight, plot);
        _draw_label (w, cr, "L", LabelPositionTopLeft, plot);
        _draw_label (w, cr, "R", LabelPositionTopRight, plot);
        break;
    }
}

static void
_draw_correlation_meter (w_vectorscope_t *w, cairo_t *cr, GtkAllocation a, plot_t plot) {
    double width = fmin (plot.half * 2, MeterMaxWidth);
    if (width <= 0) {
        return;
    }
    double x = plot.cx - width / 2;
    double y = a.height - MeterHeight / 2.0 - MeterBarHeight / 2.0;

    // the track
    cairo_set_source_rgba (cr, 1, 1, 1, 0.12);
    cairo_rectangle (cr, x, y, width, MeterBarHeight);
    cairo_fill (cr);

    // the value is drawn from the center of the track
    double center_x = plot.cx;
    double value_x = center_x + w->smoothed_correlation * width / 2;
    if (w->smoothed_correlation >= 0) {
        cairo_set_source_rgba (cr, 0.3, 0.85, 0.4, 0.9);
    }
    else {
        cairo_set_source_rgba (cr, 0.95, 0.3, 0.3, 0.9);
    }
    cairo_rectangle (cr, fmin (center_x, value_x), y, fabs (value_x - center_x), MeterBarHeight);
    cairo_fill (cr);

    // center tick
    cairo_set_source_rgba (cr, 1, 1, 1, 0.5);
    cairo_rectangle (cr, floor (center_x), y - 2, 1, MeterBarHeight + 4);
    cairo_fill (cr);

    // labels
    cairo_set_source_rgb (cr, w->text_color[0], w->text_color[1], w->text_color[2]);
    cairo_set_font_size (cr, 10);
    cairo_text_extents_t extents;

    cairo_text_extents (cr, "-1", &extents);
    cairo_move_to (cr, x - 4 - extents.x_advance, y + MeterBarHeight / 2.0 + extents.height / 2);
    cairo_show_text (cr, "-1");

    cairo_move_to (cr, x + width + 4, y + MeterBarHeight / 2.0 + extents.height / 2);
    cairo_show_text (cr, "+1");

    cairo_text_extents (cr, "0", &extents);
    cairo_move_to (cr, center_x - extents.x_advance / 2, y + MeterBarHeight + 2 + extents.height + 2);
    cairo_show_text (cr, "0");
}

static gboolean
_vectorscope_draw (GtkWidget *widget, cairo_t *cr, gpointer user_data) {
    w_vectorscope_t *w = user_data;

    _vectorscope_update_listening (w);
    _update_colors (w);

    _set_source_background (w, cr);
    cairo_paint (cr);

    GtkAllocation a;
    gtk_widget_get_allocation (widget, &a);

    plot_t plot = _plot_for_allocation (w, a);
    int size = (int)(plot.half * 2);
    if (size < 8) {
        return FALSE;
    }
    // the integer sized plot, centered
    plot.half = size / 2.0;

    _surface_ensure (w, size);

    double dt = g_timer_elapsed (w->frame_timer, NULL);
    g_timer_start (w->frame_timer);
    if (dt > MAX_FRAME_DURATION) {
        dt = MAX_FRAME_DURATION;
    }

    gboolean is_playing = deadbeef->get_output ()->state () == DDB_PLAYBACK_STATE_PLAYING;
    if (is_playing) {
        w->cool_down = COOL_DOWN_TICKS;
    }
    else if (w->cool_down > 0) {
        w->cool_down -= 1;
    }

    deadbeef->mutex_lock (w->mutex);
    w->vectorscope.mode = w->mode;
    w->vectorscope.gain = w->gain;
    if (!is_playing) {
        // The last received samples would stay on screen otherwise: let the trace fade out
        ddb_vectorscope_clear (&w->vectorscope);
    }
    ddb_vectorscope_get_draw_data (&w->vectorscope, &w->draw_data);
    deadbeef->mutex_unlock (w->mutex);

    if (w->cool_down > 0) {
        double fade = 1;
        if (w->persistence) {
            double tau = (w->persistence_time > 1 ? w->persistence_time : 1) / 1000.0;
            fade = 1 - exp (-dt / tau);
        }
        _surface_draw_trace (w, fade);
        w->surf_is_idle_cleared = FALSE;

        double smoothing = 1 - exp (-dt / CORRELATION_SMOOTHING_TIME);
        w->smoothed_correlation += (w->draw_data.correlation - w->smoothed_correlation) * smoothing;
    }
    else if (!w->surf_is_idle_cleared || w->surf_background != _background_pixel (w)) {
        // whatever is left of the afterglow is gone, or the background color has changed
        _surface_fill_background (w);
        w->smoothed_correlation = 0;
        w->surf_is_idle_cleared = TRUE;
    }

    if (w->show_graticule) {
        _draw_plot_with_graticule (w, cr, plot);
        _draw_labels (w, cr, plot);
    }
    else {
        cairo_set_source_surface (cr, w->surf, floor (plot.cx - plot.half), floor (plot.cy - plot.half));
        cairo_paint (cr);
    }
    if (w->show_correlation) {
        _draw_correlation_meter (w, cr, a, plot);
    }

    return FALSE;
}

#if !GTK_CHECK_VERSION(3, 0, 0)
static gboolean
_vectorscope_expose_event (GtkWidget *widget, GdkEventExpose *event, gpointer user_data) {
    cairo_t *cr = gdk_cairo_create (gtk_widget_get_window (widget));
    gboolean res = _vectorscope_draw (widget, cr, user_data);
    cairo_destroy (cr);
    return res;
}
#endif

#pragma mark - Menu

static void
_vectorscope_menu_update (w_vectorscope_t *w) {
    w->updating_menu = TRUE;
    for (int i = 0; i < 2; i++) {
        gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (w->mode_items[i]), w->mode == (ddb_vectorscope_mode_t)i);
    }
    for (size_t i = 0; i < sizeof (gains) / sizeof (gains[0]); i++) {
        gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (w->gain_items[i]), fabsf (w->gain - gains[i]) < 0.001f);
    }
    for (size_t i = 0; i < sizeof (line_widths) / sizeof (line_widths[0]); i++) {
        gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (w->line_width_items[i]), w->line_width == line_widths[i]);
    }
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (w->persistence_item), w->persistence);
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (w->graticule_item), w->show_graticule);
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (w->correlation_item), w->show_correlation);
    w->updating_menu = FALSE;
}

static gboolean
_vectorscope_button_press (GtkWidget *self, GdkEventButton *event, gpointer user_data) {
    if (w_get_design_mode ()) {
        return FALSE;
    }
    w_vectorscope_t *w = user_data;

    if (event->type == GDK_BUTTON_PRESS && event->button == 3) {
        _vectorscope_menu_update (w);
        gtk_menu_popup_at_pointer (GTK_MENU (w->menu), NULL);
    }
    return TRUE;
}

typedef struct {
    w_vectorscope_t *w;
    GtkWidget *mode_combo;
    GtkWidget *gain_spin;
    GtkWidget *persistence_check;
    GtkWidget *persistence_time_spin;
    GtkWidget *line_width_scale;
    GtkWidget *line_width_label;
    GtkWidget *graticule_check;
    GtkWidget *correlation_check;
    GtkWidget *trace_color_check;
    GtkWidget *trace_color_button;
    GtkWidget *background_color_check;
    GtkWidget *background_color_button;
    gboolean updating;
    gboolean changed;
} preferences_ctx_t;

static void
_preferences_update_line_width_label (preferences_ctx_t *ctx) {
    char text[32];
    if (ctx->w->line_width > 0) {
        snprintf (text, sizeof (text), _("%d px"), ctx->w->line_width);
    }
    else {
        // Auto is 1 logical pixel: show what it comes to on this display
        snprintf (text, sizeof (text), _("Auto (%d px)"), _scale_factor (ctx->w));
    }
    gtk_label_set_text (GTK_LABEL (ctx->line_width_label), text);
}

static void
_preferences_update_controls (preferences_ctx_t *ctx) {
    w_vectorscope_t *w = ctx->w;
    ctx->updating = TRUE;
    gtk_combo_box_set_active (GTK_COMBO_BOX (ctx->mode_combo), w->mode);
    gtk_spin_button_set_value (GTK_SPIN_BUTTON (ctx->gain_spin), w->gain);
    gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (ctx->persistence_check), w->persistence);
    gtk_spin_button_set_value (GTK_SPIN_BUTTON (ctx->persistence_time_spin), w->persistence_time);
    gtk_widget_set_sensitive (ctx->persistence_time_spin, w->persistence);
    gtk_range_set_value (GTK_RANGE (ctx->line_width_scale), w->line_width);
    _preferences_update_line_width_label (ctx);
    gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (ctx->graticule_check), w->show_graticule);
    gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (ctx->correlation_check), w->show_correlation);

    // the colors that are used when no custom color is chosen
    GdkColor color;
    if (w->custom_trace_color_set) {
        color = w->custom_trace_color;
    }
    else {
        gtkui_get_vis_custom_base_color (&color);
    }
    gtk_color_button_set_color (GTK_COLOR_BUTTON (ctx->trace_color_button), &color);
    gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (ctx->trace_color_check), w->use_custom_trace_color);
    gtk_widget_set_sensitive (ctx->trace_color_button, w->use_custom_trace_color);

    if (w->custom_background_color_set) {
        color = w->custom_background_color;
    }
    else {
        gtkui_get_vis_custom_background_color (&color);
    }
    gtk_color_button_set_color (GTK_COLOR_BUTTON (ctx->background_color_button), &color);
    gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (ctx->background_color_check), w->use_custom_background_color);
    gtk_widget_set_sensitive (ctx->background_color_button, w->use_custom_background_color);
    ctx->updating = FALSE;
}

static void
_preferences_mode_changed (GtkComboBox *combo, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    int index = gtk_combo_box_get_active (combo);
    if (ctx->updating || index < 0) {
        return;
    }
    ctx->w->mode = (ddb_vectorscope_mode_t)index;
    ctx->changed = TRUE;
}

static void
_preferences_gain_changed (GtkSpinButton *spin, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    if (ctx->updating) {
        return;
    }
    ctx->w->gain = (float)gtk_spin_button_get_value (spin);
    ctx->changed = TRUE;
}

static void
_preferences_persistence_toggled (GtkToggleButton *check, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    if (ctx->updating) {
        return;
    }
    ctx->w->persistence = gtk_toggle_button_get_active (check);
    gtk_widget_set_sensitive (ctx->persistence_time_spin, ctx->w->persistence);
    ctx->changed = TRUE;
}

static void
_preferences_persistence_time_changed (GtkSpinButton *spin, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    if (ctx->updating) {
        return;
    }
    ctx->w->persistence_time = gtk_spin_button_get_value_as_int (spin);
    ctx->changed = TRUE;
}

static void
_preferences_line_width_changed (GtkRange *range, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    if (ctx->updating) {
        return;
    }
    ctx->w->line_width = (int)lround (gtk_range_get_value (range));
    _preferences_update_line_width_label (ctx);
    ctx->changed = TRUE;
}

static void
_preferences_graticule_toggled (GtkToggleButton *check, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    if (ctx->updating) {
        return;
    }
    ctx->w->show_graticule = gtk_toggle_button_get_active (check);
    ctx->changed = TRUE;
}

static void
_preferences_correlation_toggled (GtkToggleButton *check, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    if (ctx->updating) {
        return;
    }
    ctx->w->show_correlation = gtk_toggle_button_get_active (check);
    ctx->changed = TRUE;
}

static void
_preferences_trace_color_toggled (GtkToggleButton *check, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    if (ctx->updating) {
        return;
    }
    ctx->w->use_custom_trace_color = gtk_toggle_button_get_active (check);
    gtk_widget_set_sensitive (ctx->trace_color_button, ctx->w->use_custom_trace_color);
    ctx->changed = TRUE;
}

static void
_preferences_trace_color_set (GtkColorButton *button, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    if (ctx->updating) {
        return;
    }
    gtk_color_button_get_color (button, &ctx->w->custom_trace_color);
    ctx->w->custom_trace_color_set = TRUE;
    ctx->changed = TRUE;
}

static void
_preferences_background_color_toggled (GtkToggleButton *check, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    if (ctx->updating) {
        return;
    }
    ctx->w->use_custom_background_color = gtk_toggle_button_get_active (check);
    gtk_widget_set_sensitive (ctx->background_color_button, ctx->w->use_custom_background_color);
    ctx->changed = TRUE;
}

static void
_preferences_background_color_set (GtkColorButton *button, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    if (ctx->updating) {
        return;
    }
    gtk_color_button_get_color (button, &ctx->w->custom_background_color);
    ctx->w->custom_background_color_set = TRUE;
    ctx->changed = TRUE;
}

static GtkWidget *
_preferences_row (GtkWidget *first, GtkWidget *second, int spacing) {
    GtkWidget *hbox = gtk_hbox_new (FALSE, spacing);
    gtk_box_pack_start (GTK_BOX (hbox), first, FALSE, FALSE, 0);
    gtk_box_pack_start (GTK_BOX (hbox), second, FALSE, FALSE, 0);
    return hbox;
}

static gboolean
_vectorscope_show_preferences (w_vectorscope_t *w) {
    GtkWidget *dlg = gtk_dialog_new_with_buttons (
        _("Vectorscope Preferences"),
        GTK_WINDOW (mainwin),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        _("Reset to Defaults"),
        GTK_RESPONSE_REJECT,
        _("Done"),
        GTK_RESPONSE_OK,
        NULL);
    gtk_window_set_resizable (GTK_WINDOW (dlg), FALSE);
    gtk_dialog_set_default_response (GTK_DIALOG (dlg), GTK_RESPONSE_OK);

    preferences_ctx_t ctx = { .w = w };

    ctx.mode_combo = gtk_combo_box_text_new ();
    for (int i = 0; i < 2; i++) {
        gtk_combo_box_text_append_text (GTK_COMBO_BOX_TEXT (ctx.mode_combo), _mode_title ((ddb_vectorscope_mode_t)i));
    }

    ctx.gain_spin = gtk_spin_button_new_with_range (MIN_GAIN, MAX_GAIN, 0.25);
    gtk_spin_button_set_digits (GTK_SPIN_BUTTON (ctx.gain_spin), 2);

    ctx.persistence_check = gtk_check_button_new_with_label (_("Enabled"));
    ctx.persistence_time_spin = gtk_spin_button_new_with_range (MIN_PERSISTENCE_TIME, MAX_PERSISTENCE_TIME, 10);

    // 0 is Auto, the rest is the width in pixels
    ctx.line_width_scale = gtk_hscale_new_with_range (0, MAX_LINE_WIDTH, 1);
    gtk_scale_set_draw_value (GTK_SCALE (ctx.line_width_scale), FALSE);
    gtk_widget_set_size_request (ctx.line_width_scale, 140, -1);
    for (int i = 0; i <= MAX_LINE_WIDTH; i++) {
        gtk_scale_add_mark (GTK_SCALE (ctx.line_width_scale), i, GTK_POS_BOTTOM, NULL);
    }
    ctx.line_width_label = gtk_label_new ("");
    gtk_misc_set_alignment (GTK_MISC (ctx.line_width_label), 0, 0.5);
    gtk_widget_set_size_request (ctx.line_width_label, 90, -1);

    ctx.graticule_check = gtk_check_button_new_with_label (_("Graticule"));
    ctx.correlation_check = gtk_check_button_new_with_label (_("Correlation meter"));

    ctx.trace_color_check = gtk_check_button_new_with_label (_("Use custom"));
    ctx.trace_color_button = gtk_color_button_new ();
    ctx.background_color_check = gtk_check_button_new_with_label (_("Use custom"));
    ctx.background_color_button = gtk_color_button_new ();

    _preferences_update_controls (&ctx);

    // connect after the initial state is set, so that opening the dialog doesn't count as a change
    g_signal_connect (ctx.mode_combo, "changed", G_CALLBACK (_preferences_mode_changed), &ctx);
    g_signal_connect (ctx.gain_spin, "value-changed", G_CALLBACK (_preferences_gain_changed), &ctx);
    g_signal_connect (ctx.persistence_check, "toggled", G_CALLBACK (_preferences_persistence_toggled), &ctx);
    g_signal_connect (ctx.persistence_time_spin, "value-changed", G_CALLBACK (_preferences_persistence_time_changed), &ctx);
    g_signal_connect (ctx.line_width_scale, "value-changed", G_CALLBACK (_preferences_line_width_changed), &ctx);
    g_signal_connect (ctx.graticule_check, "toggled", G_CALLBACK (_preferences_graticule_toggled), &ctx);
    g_signal_connect (ctx.correlation_check, "toggled", G_CALLBACK (_preferences_correlation_toggled), &ctx);
    g_signal_connect (ctx.trace_color_check, "toggled", G_CALLBACK (_preferences_trace_color_toggled), &ctx);
    g_signal_connect (ctx.trace_color_button, "color-set", G_CALLBACK (_preferences_trace_color_set), &ctx);
    g_signal_connect (ctx.background_color_check, "toggled", G_CALLBACK (_preferences_background_color_toggled), &ctx);
    g_signal_connect (ctx.background_color_button, "color-set", G_CALLBACK (_preferences_background_color_set), &ctx);

    GtkWidget *table = gtk_table_new (8, 2, FALSE);
    gtk_table_set_row_spacings (GTK_TABLE (table), 6);
    gtk_table_set_col_spacings (GTK_TABLE (table), 12);

    struct {
        const char *label;
        GtkWidget *control;
    } rows[] = {
        { _("Mode:"), ctx.mode_combo },
        { _("Gain:"), ctx.gain_spin },
        { _("Persistence:"), ctx.persistence_check },
        { _("Persistence time (ms):"), ctx.persistence_time_spin },
        { _("Line width:"), _preferences_row (ctx.line_width_scale, ctx.line_width_label, 6) },
        { _("Show:"), _preferences_row (ctx.graticule_check, ctx.correlation_check, 12) },
        { _("Trace color:"), _preferences_row (ctx.trace_color_check, ctx.trace_color_button, 8) },
        { _("Background color:"), _preferences_row (ctx.background_color_check, ctx.background_color_button, 8) },
    };
    for (int i = 0; i < 8; i++) {
        GtkWidget *label = gtk_label_new (rows[i].label);
        gtk_misc_set_alignment (GTK_MISC (label), 1, 0.5);
        gtk_table_attach (GTK_TABLE (table), label, 0, 1, i, i + 1, GTK_FILL, GTK_FILL, 0, 0);
        gtk_table_attach (GTK_TABLE (table), rows[i].control, 1, 2, i, i + 1, GTK_FILL, GTK_FILL, 0, 0);
    }

    GtkWidget *vbox = gtk_dialog_get_content_area (GTK_DIALOG (dlg));
    gtk_container_set_border_width (GTK_CONTAINER (dlg), 8);
    gtk_box_pack_start (GTK_BOX (vbox), table, FALSE, FALSE, 0);
    gtk_widget_show_all (dlg);

    // Reset keeps the dialog open
    gint response;
    do {
        response = gtk_dialog_run (GTK_DIALOG (dlg));
        if (response == GTK_RESPONSE_REJECT) {
            _reset_settings_to_defaults (w);
            _preferences_update_controls (&ctx);
            ctx.changed = TRUE;
        }
    } while (response == GTK_RESPONSE_REJECT);

    gtk_widget_destroy (dlg);
    return ctx.changed;
}

static void
_vectorscope_menu_activate (GtkWidget *self, gpointer user_data) {
    w_vectorscope_t *w = user_data;

    if (w->updating_menu) {
        return;
    }

    if (self == w->preferences_item) {
        if (!_vectorscope_show_preferences (w)) {
            return;
        }
    }
    else {
        menu_kind_t kind = (menu_kind_t)GPOINTER_TO_INT (g_object_get_data (G_OBJECT (self), "menu-kind"));
        int value = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (self), "menu-value"));
        gboolean active = gtk_check_menu_item_get_active (GTK_CHECK_MENU_ITEM (self));

        // radio items are also "activated" when they get unchecked
        if (kind == MENU_MODE || kind == MENU_GAIN || kind == MENU_LINE_WIDTH) {
            if (!active) {
                return;
            }
        }

        switch (kind) {
        case MENU_MODE:
            w->mode = (ddb_vectorscope_mode_t)value;
            break;
        case MENU_GAIN:
            w->gain = gains[value];
            break;
        case MENU_LINE_WIDTH:
            w->line_width = line_widths[value];
            break;
        case MENU_PERSISTENCE:
            w->persistence = active;
            break;
        case MENU_GRATICULE:
            w->show_graticule = active;
            break;
        case MENU_CORRELATION:
            w->show_correlation = active;
            break;
        }
    }
    w_save_with_action (_("Change Vectorscope Settings"));
}

static GtkWidget *
_vectorscope_add_item (w_vectorscope_t *w, GtkWidget *menu, const char *title, menu_kind_t kind, int value, gboolean radio) {
    GtkWidget *item = gtk_check_menu_item_new_with_mnemonic (title);
    gtk_check_menu_item_set_draw_as_radio (GTK_CHECK_MENU_ITEM (item), radio);
    g_object_set_data (G_OBJECT (item), "menu-kind", GINT_TO_POINTER (kind));
    g_object_set_data (G_OBJECT (item), "menu-value", GINT_TO_POINTER (value));
    g_signal_connect (item, "activate", G_CALLBACK (_vectorscope_menu_activate), w);
    gtk_widget_show (item);
    gtk_menu_shell_append (GTK_MENU_SHELL (menu), item);
    return item;
}

static GtkWidget *
_vectorscope_add_submenu (GtkWidget *menu, const char *title) {
    GtkWidget *item = gtk_menu_item_new_with_mnemonic (title);
    gtk_widget_show (item);
    GtkWidget *submenu = gtk_menu_new ();
    gtk_menu_item_set_submenu (GTK_MENU_ITEM (item), submenu);
    gtk_menu_shell_append (GTK_MENU_SHELL (menu), item);
    return submenu;
}

#pragma mark - Serialization

static gboolean
_is_true (const char *value) {
    return !strcmp (value, "1");
}

static void
_vectorscope_deserialize_from_keyvalues (ddb_gtkui_widget_t *widget, const char **keyvalues) {
    w_vectorscope_t *w = (w_vectorscope_t *)widget;

    _reset_settings_to_defaults (w);

    for (int i = 0; keyvalues[i]; i += 2) {
        // values of non-string json types are passed as NULL
        if (keyvalues[i + 1] == NULL) {
            continue;
        }
        if (!strcmp (keyvalues[i], "mode")) {
            for (int m = 0; m < 2; m++) {
                if (!strcmp (keyvalues[i + 1], mode_keys[m])) {
                    w->mode = (ddb_vectorscope_mode_t)m;
                    break;
                }
            }
        }
        else if (!strcmp (keyvalues[i], "gain")) {
            double value = atof (keyvalues[i + 1]);
            if (value >= 0.1 && value <= 32) {
                w->gain = (float)value;
            }
        }
        else if (!strcmp (keyvalues[i], "persistence")) {
            w->persistence = _is_true (keyvalues[i + 1]);
        }
        else if (!strcmp (keyvalues[i], "persistenceTime")) {
            int value = atoi (keyvalues[i + 1]);
            if (value >= 10 && value <= 5000) {
                w->persistence_time = value;
            }
        }
        else if (!strcmp (keyvalues[i], "lineWidth")) {
            int value = atoi (keyvalues[i + 1]);
            if (value >= 0 && value <= MAX_LINE_WIDTH) {
                w->line_width = value;
            }
        }
        else if (!strcmp (keyvalues[i], "showGraticule")) {
            w->show_graticule = _is_true (keyvalues[i + 1]);
        }
        else if (!strcmp (keyvalues[i], "showCorrelation")) {
            w->show_correlation = _is_true (keyvalues[i + 1]);
        }
        else if (!strcmp (keyvalues[i], "useCustomTraceColor")) {
            w->use_custom_trace_color = _is_true (keyvalues[i + 1]);
        }
        else if (!strcmp (keyvalues[i], "customTraceColor")) {
            w->custom_trace_color_set = w_vis_color_from_string (keyvalues[i + 1], &w->custom_trace_color);
        }
        else if (!strcmp (keyvalues[i], "useCustomBackgroundColor")) {
            w->use_custom_background_color = _is_true (keyvalues[i + 1]);
        }
        else if (!strcmp (keyvalues[i], "customBackgroundColor")) {
            w->custom_background_color_set = w_vis_color_from_string (keyvalues[i + 1], &w->custom_background_color);
        }
    }
}

static char *
_number_string (const char *format, double value) {
    char temp[32];
    snprintf (temp, sizeof (temp), format, value);
    return strdup (temp);
}

// All the values are allocated, see _vectorscope_free_serialized_keyvalues
static char const **
_vectorscope_serialize_to_keyvalues (ddb_gtkui_widget_t *widget) {
    w_vectorscope_t *w = (w_vectorscope_t *)widget;

    char const **keyvalues = calloc (11 * 2 + 1, sizeof (char *));

    int n = 0;
    keyvalues[n++] = "mode";
    keyvalues[n++] = strdup (mode_keys[w->mode]);
    keyvalues[n++] = "gain";
    keyvalues[n++] = _number_string ("%g", w->gain);
    keyvalues[n++] = "persistence";
    keyvalues[n++] = strdup (w->persistence ? "1" : "0");
    keyvalues[n++] = "persistenceTime";
    keyvalues[n++] = _number_string ("%.0f", w->persistence_time);
    keyvalues[n++] = "lineWidth";
    keyvalues[n++] = _number_string ("%.0f", w->line_width);
    keyvalues[n++] = "showGraticule";
    keyvalues[n++] = strdup (w->show_graticule ? "1" : "0");
    keyvalues[n++] = "showCorrelation";
    keyvalues[n++] = strdup (w->show_correlation ? "1" : "0");
    keyvalues[n++] = "useCustomTraceColor";
    keyvalues[n++] = strdup (w->use_custom_trace_color ? "1" : "0");
    if (w->custom_trace_color_set) {
        keyvalues[n++] = "customTraceColor";
        keyvalues[n++] = w_vis_color_to_string (&w->custom_trace_color);
    }
    keyvalues[n++] = "useCustomBackgroundColor";
    keyvalues[n++] = strdup (w->use_custom_background_color ? "1" : "0");
    if (w->custom_background_color_set) {
        keyvalues[n++] = "customBackgroundColor";
        keyvalues[n++] = w_vis_color_to_string (&w->custom_background_color);
    }

    return keyvalues;
}

static void
_vectorscope_free_serialized_keyvalues (ddb_gtkui_widget_t *widget, char const **keyvalues) {
    // the keys are static strings, the values are allocated
    for (int i = 0; keyvalues[i]; i += 2) {
        free ((char *)keyvalues[i + 1]);
    }
    free (keyvalues);
}

#pragma mark - Create

ddb_gtkui_widget_t *
w_vectorscope_create (void) {
    w_vectorscope_t *w = calloc (1, sizeof (w_vectorscope_t));

    w->base.widget = gtk_event_box_new ();
    w->base.init = w_vectorscope_init;
    w->base.destroy = w_vectorscope_destroy;
    w->exapi._size = sizeof (ddb_gtkui_widget_extended_api_t);
    w->exapi.deserialize_from_keyvalues = _vectorscope_deserialize_from_keyvalues;
    w->exapi.serialize_to_keyvalues = _vectorscope_serialize_to_keyvalues;
    w->exapi.free_serialized_keyvalues = _vectorscope_free_serialized_keyvalues;
    w->drawarea = gtk_drawing_area_new ();
    gtk_widget_show (w->drawarea);
    gtk_container_add (GTK_CONTAINER (w->base.widget), w->drawarea);
#if !GTK_CHECK_VERSION(3, 0, 0)
    g_signal_connect_after ((gpointer)w->drawarea, "expose_event", G_CALLBACK (_vectorscope_expose_event), w);
#else
    g_signal_connect_after ((gpointer)w->drawarea, "draw", G_CALLBACK (_vectorscope_draw), w);
#endif

    g_signal_connect ((gpointer)w->drawarea, "unmap", G_CALLBACK (_vectorscope_unmap), w);
    g_signal_connect ((gpointer)w->base.widget, "button-press-event", G_CALLBACK (_vectorscope_button_press), w);

    w_override_signals (w->base.widget, w);

    w->menu = gtk_menu_new ();

    GtkWidget *mode_menu = _vectorscope_add_submenu (w->menu, _("Mode"));
    for (int i = 0; i < 2; i++) {
        w->mode_items[i] = _vectorscope_add_item (w, mode_menu, _mode_title ((ddb_vectorscope_mode_t)i), MENU_MODE, i, TRUE);
    }

    GtkWidget *gain_menu = _vectorscope_add_submenu (w->menu, _("Gain"));
    static const char *gain_titles[] = { "0.5x", "1x", "2x", "4x" };
    for (size_t i = 0; i < sizeof (gains) / sizeof (gains[0]); i++) {
        w->gain_items[i] = _vectorscope_add_item (w, gain_menu, gain_titles[i], MENU_GAIN, (int)i, TRUE);
    }

    GtkWidget *line_width_menu = _vectorscope_add_submenu (w->menu, _("Line Width"));
    w->line_width_items[0] = _vectorscope_add_item (w, line_width_menu, _("Auto"), MENU_LINE_WIDTH, 0, TRUE);
    w->line_width_items[1] = _vectorscope_add_item (w, line_width_menu, _("1 px"), MENU_LINE_WIDTH, 1, TRUE);
    w->line_width_items[2] = _vectorscope_add_item (w, line_width_menu, _("2 px"), MENU_LINE_WIDTH, 2, TRUE);

    GtkWidget *separator_item = gtk_separator_menu_item_new ();
    gtk_widget_show (separator_item);
    gtk_menu_shell_append (GTK_MENU_SHELL (w->menu), separator_item);

    w->persistence_item = _vectorscope_add_item (w, w->menu, _("Persistence"), MENU_PERSISTENCE, 0, FALSE);
    w->graticule_item = _vectorscope_add_item (w, w->menu, _("Graticule"), MENU_GRATICULE, 0, FALSE);
    w->correlation_item = _vectorscope_add_item (w, w->menu, _("Correlation Meter"), MENU_CORRELATION, 0, FALSE);

    separator_item = gtk_separator_menu_item_new ();
    gtk_widget_show (separator_item);
    gtk_menu_shell_append (GTK_MENU_SHELL (w->menu), separator_item);

    w->preferences_item = gtk_menu_item_new_with_mnemonic (_("Preferences"));
    gtk_widget_show (w->preferences_item);
    g_signal_connect ((gpointer)w->preferences_item, "activate", G_CALLBACK (_vectorscope_menu_activate), w);
    gtk_menu_shell_append (GTK_MENU_SHELL (w->menu), w->preferences_item);

    _reset_settings_to_defaults (w);

    ddb_vectorscope_init (&w->vectorscope);

    w->mutex = deadbeef->mutex_create ();
    w->frame_timer = g_timer_new ();

    _vectorscope_update_listening (w);
    return (ddb_gtkui_widget_t *)w;
}
