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
#include "../../../shared/spectrogram/spectrogram.h"
#include "../drawing.h"
#include "../gtkui.h"
#include "../support.h"
#ifdef DDB_WARN_DEPRECATED
#    undef DDB_WARN_DEPRECATED
#endif
#include "../widgets.h"
#include "w_spectrogram.h"

// Space around the spectrogram image, for the labels
#define SpectrogramLeftMargin 40
#define SpectrogramRightMargin 44
#define SpectrogramVerticalMargin 8

#define LegendBarWidth 8
#define LegendBarGap 6
#define LegendGradientColorCount 32

#define LEVEL_COUNT 256

// Number of draw timer ticks (3 seconds at 30 fps) to keep drawing after the playback stops,
// to fill the history with silence.
#define COOL_DOWN_TICKS 90

#define MAX_FRAME_DURATION 0.1

#define DEFAULT_SCROLL_SPEED 100
#define MIN_SCROLL_SPEED 10
#define MAX_SCROLL_SPEED 400
#define MIN_DB_BOUND -200
#define MAX_DB_BOUND 60
#define MIN_FREQUENCY_BOUND 1
#define MAX_FREQUENCY_BOUND 192000

static const int scroll_speeds[] = { 50, 100, 200, 400 };

typedef enum {
    MENU_PALETTE,
    MENU_SCALE,
    MENU_SCROLL_SPEED,
} menu_kind_t;

typedef struct {
    ddb_gtkui_widget_t base;
    ddb_gtkui_widget_extended_api_t exapi;
    GtkWidget *drawarea;
    guint drawtimer;

    intptr_t mutex;

    gboolean is_listening;
    ddb_spectrogram_t spectrogram;
    ddb_spectrogram_draw_data_t draw_data;
    ddb_waveformat_t fmt;
    ddb_audio_data_t input_data;

    // settings
    ddb_spectrogram_palette_t palette;
    int scroll_speed; // pixels per second
    int db_lower_bound;
    int db_upper_bound;
    int min_frequency;
    int max_frequency;
    gboolean logarithmic_scale;
    gboolean use_custom_background_color;
    // the custom color is remembered while the "use custom" option is off, if it was ever chosen
    gboolean custom_background_color_set;
    GdkColor custom_background_color;

    // History of the levels, 0..255, in a ring buffer of columns.
    // Row 0 is the lowest frequency. The size is the size of the image.
    uint8_t *levels;
    int history_width;
    int history_height;
    // index of the column, which is overwritten by the next appended column, i.e. the oldest column
    int write_column;
    uint8_t *column_buffer;
    int column_buffer_size;

    // The image is rendered from the history, whenever it changes
    cairo_surface_t *surf;
    gboolean image_is_dirty;

    // level to color
    uint32_t palette_lut[LEVEL_COUNT];
    gboolean palette_lut_is_valid;
    ddb_spectrogram_palette_t palette_lut_palette;
    uint32_t palette_lut_background;

    float background_color[3];
    float grid_color[3];

    // Measures the time between draws. GTimer is used since g_get_monotonic_time requires glib 2.28, and GTK2 builds may be older.
    GTimer *frame_timer;
    int cool_down;

    gboolean updating_menu; // suppress menu event handlers
    GtkWidget *menu;
    GtkWidget *palette_items[DDB_SPECTROGRAM_PALETTE_COUNT];
    GtkWidget *scale_items[2];
    GtkWidget *scroll_speed_items[sizeof (scroll_speeds) / sizeof (scroll_speeds[0])];
    GtkWidget *preferences_item;
} w_spectrogram_t;

static const char *palette_keys[DDB_SPECTROGRAM_PALETTE_COUNT] = {
    "magma",
    "viridis",
    "grayscale",
    "rainbow",
};

static const char *
_palette_title (ddb_spectrogram_palette_t palette) {
    switch (palette) {
    case DDB_SPECTROGRAM_PALETTE_MAGMA:
        return _("Magma");
    case DDB_SPECTROGRAM_PALETTE_VIRIDIS:
        return _("Viridis");
    case DDB_SPECTROGRAM_PALETTE_GRAYSCALE:
        return _("Grayscale");
    case DDB_SPECTROGRAM_PALETTE_RAINBOW:
        return _("Rainbow");
    case DDB_SPECTROGRAM_PALETTE_COUNT:
        break;
    }
    return "";
}

static const char *
_scroll_speed_title (int index) {
    switch (index) {
    case 0:
        return _("Slow");
    case 1:
        return _("Normal");
    case 2:
        return _("Fast");
    default:
        return _("Very Fast");
    }
}

static void
_reset_settings_to_defaults (w_spectrogram_t *w) {
    w->palette = DDB_SPECTROGRAM_PALETTE_MAGMA;
    w->scroll_speed = DEFAULT_SCROLL_SPEED;
    w->db_lower_bound = -80;
    w->db_upper_bound = 0;
    w->min_frequency = 20;
    w->max_frequency = 22000;
    w->logarithmic_scale = TRUE;
    w->use_custom_background_color = FALSE;
    w->custom_background_color_set = FALSE;
}

#pragma mark - History

static void
_history_resize (w_spectrogram_t *w, int width, int height) {
    if (width == w->history_width && height == w->history_height) {
        return;
    }

    uint8_t *levels = NULL;
    if (width > 0 && height > 0) {
        levels = calloc ((size_t)width * height, 1);

        if (w->levels != NULL && height == w->history_height) {
            // keep the newest columns, and put them to the right edge
            int keep = width < w->history_width ? width : w->history_width;
            for (int i = 0; i < keep; i++) {
                int source = (w->write_column + w->history_width - keep + i) % w->history_width;
                int destination = width - keep + i;
                for (int y = 0; y < height; y++) {
                    levels[(size_t)y * width + destination] = w->levels[(size_t)y * w->history_width + source];
                }
            }
        }
    }

    free (w->levels);
    w->levels = levels;
    w->history_width = levels != NULL ? width : 0;
    w->history_height = levels != NULL ? height : 0;
    w->write_column = 0;
    w->image_is_dirty = TRUE;
}

/// Append the column of normalized values (0..1) the specified number of times
static void
_history_append (w_spectrogram_t *w, const float *values, int row_count, int count) {
    if (w->levels == NULL || row_count != w->history_height || count <= 0) {
        return;
    }

    // all the columns would be overwritten
    if (count > w->history_width) {
        count = w->history_width;
    }

    if (w->column_buffer_size < row_count) {
        free (w->column_buffer);
        w->column_buffer = malloc (row_count);
        w->column_buffer_size = row_count;
    }

    for (int r = 0; r < row_count; r++) {
        float value = values[r];
        if (value < 0) {
            value = 0;
        }
        else if (value > 1) {
            value = 1;
        }
        w->column_buffer[r] = (uint8_t)(value * (LEVEL_COUNT - 1) + 0.5f);
    }

    for (int i = 0; i < count; i++) {
        int column = w->write_column;
        for (int r = 0; r < row_count; r++) {
            w->levels[(size_t)r * w->history_width + column] = w->column_buffer[r];
        }
        w->write_column = (column + 1) % w->history_width;
    }
    w->image_is_dirty = TRUE;
}

#pragma mark - Colors

static uint32_t
_pack_color (float red, float green, float blue) {
    uint32_t r = (uint32_t)(red * 255.f + 0.5f);
    uint32_t g = (uint32_t)(green * 255.f + 0.5f);
    uint32_t b = (uint32_t)(blue * 255.f + 0.5f);
    return 0xff000000 | (r << 16) | (g << 8) | b;
}

static void
_update_colors (w_spectrogram_t *w) {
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

    w->grid_color[0] = 0.5f;
    w->grid_color[1] = 0.5f;
    w->grid_color[2] = 0.5f;

    uint32_t background = _pack_color (w->background_color[0], w->background_color[1], w->background_color[2]);
    if (w->palette_lut_is_valid && w->palette_lut_palette == w->palette && w->palette_lut_background == background) {
        return;
    }

    // The silence is drawn with the background color: the lowest levels fade from it into the palette.
    uint8_t rgba[LEVEL_COUNT * 4];
    ddb_spectrogram_palette_fill (w->palette, rgba, LEVEL_COUNT);

    for (int i = 0; i < LEVEL_COUNT; i++) {
        float t = (float)i / (LEVEL_COUNT - 1) / 0.03f;
        if (t > 1) {
            t = 1;
        }
        float blend = t * t * (3 - 2 * t);
        float red = w->background_color[0] + (rgba[i * 4] / 255.f - w->background_color[0]) * blend;
        float green = w->background_color[1] + (rgba[i * 4 + 1] / 255.f - w->background_color[1]) * blend;
        float blue = w->background_color[2] + (rgba[i * 4 + 2] / 255.f - w->background_color[2]) * blend;
        w->palette_lut[i] = _pack_color (red, green, blue);
    }

    w->palette_lut_is_valid = TRUE;
    w->palette_lut_palette = w->palette;
    w->palette_lut_background = background;
    w->image_is_dirty = TRUE;
}

#pragma mark - Image

static void
_render_image (w_spectrogram_t *w) {
    if (w->levels == NULL) {
        return;
    }

    int width = w->history_width;
    int height = w->history_height;

    if (w->surf != NULL
        && (cairo_image_surface_get_width (w->surf) != width || cairo_image_surface_get_height (w->surf) != height)) {
        cairo_surface_destroy (w->surf);
        w->surf = NULL;
    }
    if (w->surf == NULL) {
        w->surf = cairo_image_surface_create (CAIRO_FORMAT_RGB24, width, height);
        w->image_is_dirty = TRUE;
    }

    if (!w->image_is_dirty || cairo_surface_status (w->surf) != CAIRO_STATUS_SUCCESS) {
        return;
    }

    cairo_surface_flush (w->surf);
    unsigned char *data = cairo_image_surface_get_data (w->surf);
    if (data == NULL) {
        return;
    }
    int stride = cairo_image_surface_get_stride (w->surf);

    // The oldest column goes to the left edge.
    int first_part = width - w->write_column;
    for (int y = 0; y < height; y++) {
        // row 0 of the history is at the bottom of the image
        const uint8_t *levels = w->levels + (size_t)(height - 1 - y) * width;
        uint32_t *pixels = (uint32_t *)(data + (size_t)y * stride);

        for (int x = 0; x < first_part; x++) {
            pixels[x] = w->palette_lut[levels[w->write_column + x]];
        }
        for (int x = 0; x < w->write_column; x++) {
            pixels[first_part + x] = w->palette_lut[levels[x]];
        }
    }

    cairo_surface_mark_dirty (w->surf);
    w->image_is_dirty = FALSE;
}

#pragma mark - Vis data

static void
_spectrogram_audio_listener (void *ctx, const ddb_audio_data_t *data) {
    w_spectrogram_t *w = ctx;

    deadbeef->mutex_lock (w->mutex);

    // An empty update is sent when playback stops: treat it as silence,
    // and keep the buffer, to let the history fill with silence.
    if (data->nframes == 0) {
        if (w->input_data.data != NULL) {
            memset (w->input_data.data, 0, w->input_data.nframes * w->input_data.fmt->channels * sizeof (float));
        }
        deadbeef->mutex_unlock (w->mutex);
        return;
    }

    // copy the input data for later consumption
    if (w->input_data.nframes != data->nframes || w->input_data.fmt->channels != data->fmt->channels) {
        free (w->input_data.data);
        w->input_data.data = malloc (data->nframes * data->fmt->channels * sizeof (float));
        w->input_data.nframes = data->nframes;
    }
    memcpy (w->input_data.fmt, data->fmt, sizeof (ddb_waveformat_t));
    memcpy (w->input_data.data, data->data, data->nframes * data->fmt->channels * sizeof (float));
    deadbeef->mutex_unlock (w->mutex);
}

static void
_spectrogram_update_listening (w_spectrogram_t *w) {
    gboolean is_visible = gtk_widget_get_mapped (w->drawarea);
    if (w->is_listening && !is_visible) {
        deadbeef->vis_spectrum_unlisten (w);
        w->is_listening = FALSE;
    }
    else if (!w->is_listening && is_visible) {
        deadbeef->vis_spectrum_listen2 (w, _spectrogram_audio_listener);
        w->is_listening = TRUE;
    }
}

static void
_spectrogram_unmap (GtkWidget *self, gpointer user_data) {
    _spectrogram_update_listening (user_data);
}

#pragma mark - Widget

void
w_spectrogram_destroy (ddb_gtkui_widget_t *widget) {
    w_spectrogram_t *w = (w_spectrogram_t *)widget;
    deadbeef->vis_spectrum_unlisten (widget);
    if (w->drawtimer) {
        g_source_remove (w->drawtimer);
        w->drawtimer = 0;
    }
    if (w->surf) {
        cairo_surface_destroy (w->surf);
        w->surf = NULL;
    }

    ddb_spectrogram_dealloc (&w->spectrogram);
    ddb_spectrogram_draw_data_dealloc (&w->draw_data);
    free (w->input_data.data);
    w->input_data.data = NULL;
    free (w->levels);
    w->levels = NULL;
    free (w->column_buffer);
    w->column_buffer = NULL;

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
_spectrogram_draw_cb (void *data) {
    w_spectrogram_t *w = data;
    gtk_widget_queue_draw (w->drawarea);
    return TRUE;
}

void
w_spectrogram_init (ddb_gtkui_widget_t *widget) {
    w_spectrogram_t *w = (w_spectrogram_t *)widget;
    if (w->drawtimer) {
        g_source_remove (w->drawtimer);
        w->drawtimer = 0;
    }
    w->drawtimer = g_timeout_add (33, _spectrogram_draw_cb, w);
}

/// Apply the settings to the core
static void
_spectrogram_apply_settings (w_spectrogram_t *w) {
    ddb_spectrogram_t *sp = &w->spectrogram;
    if (sp->min_freq != w->min_frequency || sp->max_freq != w->max_frequency
        || sp->log_scale != (w->logarithmic_scale ? 1 : 0)) {
        sp->settings_did_change = 1;
    }
    sp->min_freq = w->min_frequency;
    sp->max_freq = w->max_frequency;
    sp->log_scale = w->logarithmic_scale ? 1 : 0;
    sp->db_lower_bound = w->db_lower_bound;
    sp->db_upper_bound = w->db_upper_bound;
    sp->columns_per_second = w->scroll_speed;
}

#pragma mark - Drawing

static void
_draw_frequency_labels (w_spectrogram_t *w, cairo_t *cr, int image_height) {
    cairo_set_source_rgb (cr, w->grid_color[0], w->grid_color[1], w->grid_color[2]);
    cairo_set_font_size (cr, 10);

    for (int i = 0; i < w->draw_data.label_freq_count; i++) {
        float y = SpectrogramVerticalMargin + image_height - w->draw_data.label_freq_positions[i];
        if (y < SpectrogramVerticalMargin || y > SpectrogramVerticalMargin + image_height) {
            continue;
        }

        cairo_text_extents_t extents;
        cairo_text_extents (cr, w->draw_data.label_freq_texts[i], &extents);
        cairo_move_to (cr, SpectrogramLeftMargin - 4 - extents.x_advance, y + extents.height / 2);
        cairo_show_text (cr, w->draw_data.label_freq_texts[i]);
    }
}

static void
_draw_grid (w_spectrogram_t *w, cairo_t *cr, int image_width, int image_height) {
    if (w->draw_data.label_freq_count == 0) {
        return;
    }

    cairo_set_source_rgba (cr, 1, 1, 1, 0.2);
    cairo_set_line_width (cr, 1);
    for (int i = 0; i < w->draw_data.label_freq_count; i++) {
        float y = SpectrogramVerticalMargin + image_height - w->draw_data.label_freq_positions[i];
        if (y < SpectrogramVerticalMargin || y > SpectrogramVerticalMargin + image_height) {
            continue;
        }
        // align the 1px line with the pixels
        double line_y = floor (y) + 0.5;
        cairo_move_to (cr, SpectrogramLeftMargin, line_y);
        cairo_line_to (cr, SpectrogramLeftMargin + image_width, line_y);
    }

    static const double dash[2] = { 1, 2 };
    cairo_set_dash (cr, dash, 2, 0);
    cairo_stroke (cr);
    cairo_set_dash (cr, NULL, 0, 0);
}

static void
_draw_legend (w_spectrogram_t *w, cairo_t *cr, int image_width, int image_height) {
    double bar_x = SpectrogramLeftMargin + image_width + LegendBarGap;
    double bar_y = SpectrogramVerticalMargin;

    // The gradient of the palette, the highest level is at the top.
    uint8_t rgba[LegendGradientColorCount * 4];
    ddb_spectrogram_palette_fill (w->palette, rgba, LegendGradientColorCount);
    cairo_pattern_t *gradient = cairo_pattern_create_linear (0, bar_y + image_height, 0, bar_y);
    for (int i = 0; i < LegendGradientColorCount; i++) {
        cairo_pattern_add_color_stop_rgb (
            gradient,
            (double)i / (LegendGradientColorCount - 1),
            rgba[i * 4] / 255.0,
            rgba[i * 4 + 1] / 255.0,
            rgba[i * 4 + 2] / 255.0);
    }
    cairo_rectangle (cr, bar_x, bar_y, LegendBarWidth, image_height);
    cairo_set_source (cr, gradient);
    cairo_fill (cr);
    cairo_pattern_destroy (gradient);

    // dB labels, every 10 dB
    int range = w->db_upper_bound - w->db_lower_bound;
    if (range <= 0) {
        return;
    }

    cairo_set_source_rgb (cr, w->grid_color[0], w->grid_color[1], w->grid_color[2]);
    cairo_set_font_size (cr, 10);

    int first = (int)ceil ((double)w->db_lower_bound / 10) * 10;
    for (int db = first; db <= w->db_upper_bound; db += 10) {
        double y = bar_y + image_height - (double)(db - w->db_lower_bound) / range * image_height;

        char text[16];
        snprintf (text, sizeof (text), "%d", db);
        cairo_text_extents_t extents;
        cairo_text_extents (cr, text, &extents);
        cairo_move_to (cr, bar_x + LegendBarWidth + 4, y + extents.height / 2);
        cairo_show_text (cr, text);
    }
}

static gboolean
_spectrogram_draw (GtkWidget *widget, cairo_t *cr, gpointer user_data) {
    w_spectrogram_t *w = user_data;

    _spectrogram_update_listening (w);
    _update_colors (w);

    cairo_set_source_rgb (cr, w->background_color[0], w->background_color[1], w->background_color[2]);
    cairo_paint (cr);

    GtkAllocation a;
    gtk_widget_get_allocation (widget, &a);

    int image_width = a.width - SpectrogramLeftMargin - SpectrogramRightMargin;
    int image_height = a.height - SpectrogramVerticalMargin * 2;
    if (image_width <= 0 || image_height <= 0) {
        return FALSE;
    }

    _history_resize (w, image_width, image_height);

    double dt = g_timer_elapsed (w->frame_timer, NULL);
    g_timer_start (w->frame_timer);
    if (dt > MAX_FRAME_DURATION) {
        dt = MAX_FRAME_DURATION;
    }

    gboolean is_playing = deadbeef->get_output ()->state () == DDB_PLAYBACK_STATE_PLAYING;

    deadbeef->mutex_lock (w->mutex);

    if (is_playing) {
        w->cool_down = COOL_DOWN_TICKS;
    }
    else if (w->cool_down > 0) {
        // fill the history with silence, until the cool down is over
        w->cool_down -= 1;
        if (w->input_data.data != NULL) {
            memset (w->input_data.data, 0, w->input_data.nframes * w->input_data.fmt->channels * sizeof (float));
        }
    }

    if (w->cool_down > 0 && w->input_data.nframes != 0) {
        _spectrogram_apply_settings (w);
        w->spectrogram.row_count = image_height;
        ddb_spectrogram_process (&w->spectrogram, w->input_data.fmt->samplerate, w->input_data.fmt->channels, w->input_data.data, w->input_data.nframes);
        int count = ddb_spectrogram_tick (&w->spectrogram, (float)dt);
        _history_append (w, w->spectrogram.column, w->spectrogram.rows_count, count);
    }

    ddb_spectrogram_get_draw_data (&w->spectrogram, image_height, &w->draw_data);
    deadbeef->mutex_unlock (w->mutex);

    _render_image (w);
    if (w->surf != NULL) {
        cairo_set_source_surface (cr, w->surf, SpectrogramLeftMargin, SpectrogramVerticalMargin);
        cairo_rectangle (cr, SpectrogramLeftMargin, SpectrogramVerticalMargin, image_width, image_height);
        cairo_fill (cr);
    }

    _draw_grid (w, cr, image_width, image_height);
    _draw_frequency_labels (w, cr, image_height);
    _draw_legend (w, cr, image_width, image_height);

    return FALSE;
}

#if !GTK_CHECK_VERSION(3, 0, 0)
static gboolean
_spectrogram_expose_event (GtkWidget *widget, GdkEventExpose *event, gpointer user_data) {
    cairo_t *cr = gdk_cairo_create (gtk_widget_get_window (widget));
    gboolean res = _spectrogram_draw (widget, cr, user_data);
    cairo_destroy (cr);
    return res;
}
#endif

#pragma mark - Menu

static void
_spectrogram_menu_update (w_spectrogram_t *w) {
    w->updating_menu = TRUE;
    for (int i = 0; i < DDB_SPECTROGRAM_PALETTE_COUNT; i++) {
        gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (w->palette_items[i]), w->palette == (ddb_spectrogram_palette_t)i);
    }
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (w->scale_items[0]), w->logarithmic_scale);
    gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (w->scale_items[1]), !w->logarithmic_scale);
    for (size_t i = 0; i < sizeof (scroll_speeds) / sizeof (scroll_speeds[0]); i++) {
        gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (w->scroll_speed_items[i]), w->scroll_speed == scroll_speeds[i]);
    }
    w->updating_menu = FALSE;
}

static gboolean
_spectrogram_button_press (GtkWidget *self, GdkEventButton *event, gpointer user_data) {
    if (w_get_design_mode ()) {
        return FALSE;
    }
    w_spectrogram_t *w = user_data;

    if (event->type == GDK_BUTTON_PRESS && event->button == 3) {
        _spectrogram_menu_update (w);
        gtk_menu_popup_at_pointer (GTK_MENU (w->menu), NULL);
    }
    return TRUE;
}

typedef struct {
    w_spectrogram_t *w;
    GtkWidget *palette_combo;
    GtkWidget *scale_combo;
    GtkWidget *scroll_speed_spin;
    GtkWidget *min_frequency_spin;
    GtkWidget *max_frequency_spin;
    GtkWidget *db_lower_bound_spin;
    GtkWidget *db_upper_bound_spin;
    GtkWidget *background_color_check;
    GtkWidget *background_color_button;
    gboolean updating;
    gboolean changed;
} preferences_ctx_t;

static void
_preferences_update_controls (preferences_ctx_t *ctx) {
    w_spectrogram_t *w = ctx->w;
    ctx->updating = TRUE;
    gtk_combo_box_set_active (GTK_COMBO_BOX (ctx->palette_combo), w->palette);
    gtk_combo_box_set_active (GTK_COMBO_BOX (ctx->scale_combo), w->logarithmic_scale ? 0 : 1);
    gtk_spin_button_set_value (GTK_SPIN_BUTTON (ctx->scroll_speed_spin), w->scroll_speed);
    gtk_spin_button_set_value (GTK_SPIN_BUTTON (ctx->min_frequency_spin), w->min_frequency);
    gtk_spin_button_set_value (GTK_SPIN_BUTTON (ctx->max_frequency_spin), w->max_frequency);
    gtk_spin_button_set_value (GTK_SPIN_BUTTON (ctx->db_lower_bound_spin), w->db_lower_bound);
    gtk_spin_button_set_value (GTK_SPIN_BUTTON (ctx->db_upper_bound_spin), w->db_upper_bound);

    // the color that is used when no custom color is chosen
    GdkColor color;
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

static void
_preferences_palette_changed (GtkComboBox *combo, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    int index = gtk_combo_box_get_active (combo);
    if (ctx->updating || index < 0) {
        return;
    }
    ctx->w->palette = (ddb_spectrogram_palette_t)index;
    ctx->changed = TRUE;
}

static void
_preferences_scale_changed (GtkComboBox *combo, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    int index = gtk_combo_box_get_active (combo);
    if (ctx->updating || index < 0) {
        return;
    }
    ctx->w->logarithmic_scale = index == 0;
    ctx->changed = TRUE;
}

static void
_preferences_scroll_speed_changed (GtkSpinButton *spin, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    if (ctx->updating) {
        return;
    }
    ctx->w->scroll_speed = gtk_spin_button_get_value_as_int (spin);
    ctx->changed = TRUE;
}

/// Apply the new range only if it makes sense, otherwise restore the controls
static void
_preferences_frequency_range_changed (GtkSpinButton *spin, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    if (ctx->updating) {
        return;
    }
    int min_frequency = gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (ctx->min_frequency_spin));
    int max_frequency = gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (ctx->max_frequency_spin));
    if (min_frequency >= MIN_FREQUENCY_BOUND && min_frequency < max_frequency && max_frequency <= MAX_FREQUENCY_BOUND) {
        ctx->w->min_frequency = min_frequency;
        ctx->w->max_frequency = max_frequency;
        ctx->changed = TRUE;
    }
    else {
        _preferences_update_controls (ctx);
    }
}

static void
_preferences_db_range_changed (GtkSpinButton *spin, gpointer user_data) {
    preferences_ctx_t *ctx = user_data;
    if (ctx->updating) {
        return;
    }
    int lower = gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (ctx->db_lower_bound_spin));
    int upper = gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (ctx->db_upper_bound_spin));
    if (lower >= MIN_DB_BOUND && lower < upper && upper <= MAX_DB_BOUND) {
        ctx->w->db_lower_bound = lower;
        ctx->w->db_upper_bound = upper;
        ctx->changed = TRUE;
    }
    else {
        _preferences_update_controls (ctx);
    }
}

static GtkWidget *
_preferences_range_row (GtkWidget *first, GtkWidget *second, const char *unit) {
    GtkWidget *hbox = gtk_hbox_new (FALSE, 6);
    gtk_box_pack_start (GTK_BOX (hbox), first, FALSE, FALSE, 0);
    gtk_box_pack_start (GTK_BOX (hbox), gtk_label_new ("–"), FALSE, FALSE, 0);
    gtk_box_pack_start (GTK_BOX (hbox), second, FALSE, FALSE, 0);
    gtk_box_pack_start (GTK_BOX (hbox), gtk_label_new (unit), FALSE, FALSE, 0);
    return hbox;
}

static gboolean
_spectrogram_show_preferences (w_spectrogram_t *w) {
    GtkWidget *dlg = gtk_dialog_new_with_buttons (
        _("Spectrogram Preferences"),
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

    ctx.palette_combo = gtk_combo_box_text_new ();
    for (int i = 0; i < DDB_SPECTROGRAM_PALETTE_COUNT; i++) {
        gtk_combo_box_text_append_text (GTK_COMBO_BOX_TEXT (ctx.palette_combo), _palette_title ((ddb_spectrogram_palette_t)i));
    }

    ctx.scale_combo = gtk_combo_box_text_new ();
    gtk_combo_box_text_append_text (GTK_COMBO_BOX_TEXT (ctx.scale_combo), _("Logarithmic"));
    gtk_combo_box_text_append_text (GTK_COMBO_BOX_TEXT (ctx.scale_combo), _("Linear"));

    ctx.scroll_speed_spin = gtk_spin_button_new_with_range (MIN_SCROLL_SPEED, MAX_SCROLL_SPEED, 10);
    ctx.min_frequency_spin = gtk_spin_button_new_with_range (MIN_FREQUENCY_BOUND, MAX_FREQUENCY_BOUND, 1);
    ctx.max_frequency_spin = gtk_spin_button_new_with_range (MIN_FREQUENCY_BOUND, MAX_FREQUENCY_BOUND, 1);
    ctx.db_lower_bound_spin = gtk_spin_button_new_with_range (MIN_DB_BOUND, MAX_DB_BOUND, 1);
    ctx.db_upper_bound_spin = gtk_spin_button_new_with_range (MIN_DB_BOUND, MAX_DB_BOUND, 1);

    ctx.background_color_check = gtk_check_button_new_with_label (_("Use custom"));
    ctx.background_color_button = gtk_color_button_new ();
    GtkWidget *background_color_row = gtk_hbox_new (FALSE, 8);
    gtk_box_pack_start (GTK_BOX (background_color_row), ctx.background_color_check, FALSE, FALSE, 0);
    gtk_box_pack_start (GTK_BOX (background_color_row), ctx.background_color_button, FALSE, FALSE, 0);

    _preferences_update_controls (&ctx);

    // connect after the initial state is set, so that opening the dialog doesn't count as a change
    g_signal_connect (ctx.palette_combo, "changed", G_CALLBACK (_preferences_palette_changed), &ctx);
    g_signal_connect (ctx.scale_combo, "changed", G_CALLBACK (_preferences_scale_changed), &ctx);
    g_signal_connect (ctx.scroll_speed_spin, "value-changed", G_CALLBACK (_preferences_scroll_speed_changed), &ctx);
    g_signal_connect (ctx.min_frequency_spin, "value-changed", G_CALLBACK (_preferences_frequency_range_changed), &ctx);
    g_signal_connect (ctx.max_frequency_spin, "value-changed", G_CALLBACK (_preferences_frequency_range_changed), &ctx);
    g_signal_connect (ctx.db_lower_bound_spin, "value-changed", G_CALLBACK (_preferences_db_range_changed), &ctx);
    g_signal_connect (ctx.db_upper_bound_spin, "value-changed", G_CALLBACK (_preferences_db_range_changed), &ctx);
    g_signal_connect (ctx.background_color_check, "toggled", G_CALLBACK (_preferences_background_color_toggled), &ctx);
    g_signal_connect (ctx.background_color_button, "color-set", G_CALLBACK (_preferences_background_color_set), &ctx);

    GtkWidget *table = gtk_table_new (6, 2, FALSE);
    gtk_table_set_row_spacings (GTK_TABLE (table), 6);
    gtk_table_set_col_spacings (GTK_TABLE (table), 12);

    struct {
        const char *label;
        GtkWidget *control;
    } rows[] = {
        { _("Palette:"), ctx.palette_combo },
        { _("Frequency scale:"), ctx.scale_combo },
        { _("Scroll speed (pixels per second):"), ctx.scroll_speed_spin },
        { _("Frequency range:"), _preferences_range_row (ctx.min_frequency_spin, ctx.max_frequency_spin, _("Hz")) },
        { _("Level range:"), _preferences_range_row (ctx.db_lower_bound_spin, ctx.db_upper_bound_spin, _("dB")) },
        { _("Background color:"), background_color_row },
    };
    for (int i = 0; i < 6; i++) {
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
_spectrogram_menu_activate (GtkWidget *self, gpointer user_data) {
    w_spectrogram_t *w = user_data;

    if (w->updating_menu) {
        return;
    }

    if (self == w->preferences_item) {
        if (!_spectrogram_show_preferences (w)) {
            return;
        }
    }
    else {
        // radio items are also "activated" when they get unchecked
        if (GTK_IS_CHECK_MENU_ITEM (self) && !gtk_check_menu_item_get_active (GTK_CHECK_MENU_ITEM (self))) {
            return;
        }

        menu_kind_t kind = (menu_kind_t)GPOINTER_TO_INT (g_object_get_data (G_OBJECT (self), "menu-kind"));
        int value = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (self), "menu-value"));
        switch (kind) {
        case MENU_PALETTE:
            w->palette = (ddb_spectrogram_palette_t)value;
            break;
        case MENU_SCALE:
            w->logarithmic_scale = value != 0;
            break;
        case MENU_SCROLL_SPEED:
            w->scroll_speed = value;
            break;
        }
    }
    w_save_with_action (_("Change Spectrogram Settings"));
}

static GtkWidget *
_spectrogram_add_radio_item (w_spectrogram_t *w, GtkWidget *submenu, const char *title, menu_kind_t kind, int value) {
    GtkWidget *item = gtk_check_menu_item_new_with_mnemonic (title);
    gtk_check_menu_item_set_draw_as_radio (GTK_CHECK_MENU_ITEM (item), TRUE);
    g_object_set_data (G_OBJECT (item), "menu-kind", GINT_TO_POINTER (kind));
    g_object_set_data (G_OBJECT (item), "menu-value", GINT_TO_POINTER (value));
    g_signal_connect (item, "activate", G_CALLBACK (_spectrogram_menu_activate), w);
    gtk_widget_show (item);
    gtk_menu_shell_append (GTK_MENU_SHELL (submenu), item);
    return item;
}

static GtkWidget *
_spectrogram_add_submenu (GtkWidget *menu, const char *title) {
    GtkWidget *item = gtk_menu_item_new_with_mnemonic (title);
    gtk_widget_show (item);
    GtkWidget *submenu = gtk_menu_new ();
    gtk_menu_item_set_submenu (GTK_MENU_ITEM (item), submenu);
    gtk_menu_shell_append (GTK_MENU_SHELL (menu), item);
    return submenu;
}

#pragma mark - Serialization

static void
_spectrogram_deserialize_from_keyvalues (ddb_gtkui_widget_t *widget, const char **keyvalues) {
    w_spectrogram_t *w = (w_spectrogram_t *)widget;

    _reset_settings_to_defaults (w);

    // the pairs are applied together, only if they make sense
    int db_lower_bound = w->db_lower_bound;
    int db_upper_bound = w->db_upper_bound;
    int min_frequency = w->min_frequency;
    int max_frequency = w->max_frequency;

    for (int i = 0; keyvalues[i]; i += 2) {
        // values of non-string json types are passed as NULL
        if (keyvalues[i + 1] == NULL) {
            continue;
        }
        if (!strcmp (keyvalues[i], "palette")) {
            for (int p = 0; p < DDB_SPECTROGRAM_PALETTE_COUNT; p++) {
                if (!strcmp (keyvalues[i + 1], palette_keys[p])) {
                    w->palette = (ddb_spectrogram_palette_t)p;
                    break;
                }
            }
        }
        else if (!strcmp (keyvalues[i], "scrollSpeed")) {
            int value = atoi (keyvalues[i + 1]);
            if (value >= MIN_SCROLL_SPEED && value <= MAX_SCROLL_SPEED) {
                w->scroll_speed = value;
            }
        }
        else if (!strcmp (keyvalues[i], "dbLowerBound")) {
            db_lower_bound = atoi (keyvalues[i + 1]);
        }
        else if (!strcmp (keyvalues[i], "dbUpperBound")) {
            db_upper_bound = atoi (keyvalues[i + 1]);
        }
        else if (!strcmp (keyvalues[i], "minFrequency")) {
            min_frequency = atoi (keyvalues[i + 1]);
        }
        else if (!strcmp (keyvalues[i], "maxFrequency")) {
            max_frequency = atoi (keyvalues[i + 1]);
        }
        else if (!strcmp (keyvalues[i], "logarithmicScale")) {
            w->logarithmic_scale = !strcmp (keyvalues[i + 1], "1");
        }
        else if (!strcmp (keyvalues[i], "useCustomBackgroundColor")) {
            w->use_custom_background_color = !strcmp (keyvalues[i + 1], "1");
        }
        else if (!strcmp (keyvalues[i], "customBackgroundColor")) {
            w->custom_background_color_set = w_vis_color_from_string (keyvalues[i + 1], &w->custom_background_color);
        }
    }

    if (db_lower_bound < db_upper_bound && db_lower_bound >= MIN_DB_BOUND && db_upper_bound <= MAX_DB_BOUND) {
        w->db_lower_bound = db_lower_bound;
        w->db_upper_bound = db_upper_bound;
    }
    if (min_frequency >= MIN_FREQUENCY_BOUND && min_frequency < max_frequency && max_frequency <= MAX_FREQUENCY_BOUND) {
        w->min_frequency = min_frequency;
        w->max_frequency = max_frequency;
    }
}

static char *
_spectrogram_number_string (int value) {
    char temp[16];
    snprintf (temp, sizeof (temp), "%d", value);
    return strdup (temp);
}

static char const **
_spectrogram_serialize_to_keyvalues (ddb_gtkui_widget_t *widget) {
    w_spectrogram_t *w = (w_spectrogram_t *)widget;

    char const **keyvalues = calloc (9 * 2 + 1, sizeof (char *));

    int n = 0;
    keyvalues[n++] = "palette";
    keyvalues[n++] = palette_keys[w->palette];
    keyvalues[n++] = "scrollSpeed";
    keyvalues[n++] = _spectrogram_number_string (w->scroll_speed);
    keyvalues[n++] = "dbLowerBound";
    keyvalues[n++] = _spectrogram_number_string (w->db_lower_bound);
    keyvalues[n++] = "dbUpperBound";
    keyvalues[n++] = _spectrogram_number_string (w->db_upper_bound);
    keyvalues[n++] = "minFrequency";
    keyvalues[n++] = _spectrogram_number_string (w->min_frequency);
    keyvalues[n++] = "maxFrequency";
    keyvalues[n++] = _spectrogram_number_string (w->max_frequency);
    keyvalues[n++] = "logarithmicScale";
    keyvalues[n++] = w->logarithmic_scale ? "1" : "0";
    keyvalues[n++] = "useCustomBackgroundColor";
    keyvalues[n++] = w->use_custom_background_color ? "1" : "0";
    if (w->custom_background_color_set) {
        keyvalues[n++] = "customBackgroundColor";
        keyvalues[n++] = w_vis_color_to_string (&w->custom_background_color);
    }

    return keyvalues;
}

static void
_spectrogram_free_serialized_keyvalues (ddb_gtkui_widget_t *widget, char const **keyvalues) {
    // only the numbers and the color are allocated
    for (int i = 0; keyvalues[i]; i += 2) {
        if (strcmp (keyvalues[i], "palette") && strcmp (keyvalues[i], "logarithmicScale")
            && strcmp (keyvalues[i], "useCustomBackgroundColor")) {
            free ((char *)keyvalues[i + 1]);
        }
    }
    free (keyvalues);
}

#pragma mark - Create

ddb_gtkui_widget_t *
w_spectrogram_create (void) {
    w_spectrogram_t *w = calloc (1, sizeof (w_spectrogram_t));

    w->base.widget = gtk_event_box_new ();
    w->base.init = w_spectrogram_init;
    w->base.destroy = w_spectrogram_destroy;
    w->exapi._size = sizeof (ddb_gtkui_widget_extended_api_t);
    w->exapi.deserialize_from_keyvalues = _spectrogram_deserialize_from_keyvalues;
    w->exapi.serialize_to_keyvalues = _spectrogram_serialize_to_keyvalues;
    w->exapi.free_serialized_keyvalues = _spectrogram_free_serialized_keyvalues;
    w->drawarea = gtk_drawing_area_new ();
    gtk_widget_show (w->drawarea);
    gtk_container_add (GTK_CONTAINER (w->base.widget), w->drawarea);
#if !GTK_CHECK_VERSION(3, 0, 0)
    g_signal_connect_after ((gpointer)w->drawarea, "expose_event", G_CALLBACK (_spectrogram_expose_event), w);
#else
    g_signal_connect_after ((gpointer)w->drawarea, "draw", G_CALLBACK (_spectrogram_draw), w);
#endif

    g_signal_connect ((gpointer)w->drawarea, "unmap", G_CALLBACK (_spectrogram_unmap), w);
    g_signal_connect ((gpointer)w->base.widget, "button-press-event", G_CALLBACK (_spectrogram_button_press), w);

    w_override_signals (w->base.widget, w);

    w->menu = gtk_menu_new ();

    GtkWidget *palette_menu = _spectrogram_add_submenu (w->menu, _("Palette"));
    for (int i = 0; i < DDB_SPECTROGRAM_PALETTE_COUNT; i++) {
        w->palette_items[i] = _spectrogram_add_radio_item (w, palette_menu, _palette_title ((ddb_spectrogram_palette_t)i), MENU_PALETTE, i);
    }

    GtkWidget *scale_menu = _spectrogram_add_submenu (w->menu, _("Frequency Scale"));
    w->scale_items[0] = _spectrogram_add_radio_item (w, scale_menu, _("Logarithmic"), MENU_SCALE, 1);
    w->scale_items[1] = _spectrogram_add_radio_item (w, scale_menu, _("Linear"), MENU_SCALE, 0);

    GtkWidget *scroll_speed_menu = _spectrogram_add_submenu (w->menu, _("Scroll Speed"));
    for (size_t i = 0; i < sizeof (scroll_speeds) / sizeof (scroll_speeds[0]); i++) {
        w->scroll_speed_items[i] = _spectrogram_add_radio_item (w, scroll_speed_menu, _scroll_speed_title ((int)i), MENU_SCROLL_SPEED, scroll_speeds[i]);
    }

    GtkWidget *separator_item = gtk_separator_menu_item_new ();
    gtk_widget_show (separator_item);
    gtk_menu_shell_append (GTK_MENU_SHELL (w->menu), separator_item);

    w->preferences_item = gtk_menu_item_new_with_mnemonic (_("Preferences"));
    gtk_widget_show (w->preferences_item);
    g_signal_connect ((gpointer)w->preferences_item, "activate", G_CALLBACK (_spectrogram_menu_activate), w);
    gtk_menu_shell_append (GTK_MENU_SHELL (w->menu), w->preferences_item);

    _reset_settings_to_defaults (w);

    w->input_data.fmt = &w->fmt;

    ddb_spectrogram_init (&w->spectrogram);
    w->spectrogram.max_of_stereo_data = 1;

    w->mutex = deadbeef->mutex_create ();
    w->frame_timer = g_timer_new ();

    _spectrogram_update_listening (w);
    return (ddb_gtkui_widget_t *)w;
}
