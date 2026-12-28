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

#import <QuartzCore/QuartzCore.h>
#include <deadbeef/deadbeef.h>
#import "Localization.h"
#import "SoftwareView.h"
#import "SpectrogramLabelsView.h"
#import "SpectrogramPreferencesViewController.h"
#import "SpectrogramVisualizationViewController.h"
#import "VisualizationSettingsUtil.h"
#include "spectrogram.h"
#include "spectrogram_render.h"
#import <objc/runtime.h>
#ifndef DISABLE_METAL
#import <QuartzCore/CAMetalLayer.h>
#import "MetalView.h"
#import "ShaderRenderer.h"
#import "SpectrogramHistory.h"
#import "SpectrogramShaderTypes.h"
#endif

extern DB_functions_t *deadbeef;

static const float kDefaultFrameDuration = 1 / 30.f;

// A longer pause between the frames (e.g. after the visualization was hidden) must not move the image far
static const float kMaxFrameDuration = 0.1f;

static const int kScrollSpeeds[] = { 50, 100, 200, 400 };
static NSString * const kScrollSpeedTitles[] = { N_(@"Slow"), N_(@"Normal"), N_(@"Fast"), N_(@"Very Fast") };

@interface SpectrogramVisualizationViewController () <SoftwareViewDelegate
#ifndef DISABLE_METAL
    , MetalViewDelegate, CALayerDelegate, ShaderRendererDelegate
#endif
> {
#ifndef DISABLE_METAL
    ShaderRenderer *_renderer;
#endif
    // the history and the colors of the software rendering path
    ddb_spectrogram_history_t _softwareHistory;
    ddb_spectrogram_colors_t _colors;
    ddb_spectrogram_t _spectrogram;
    ddb_spectrogram_draw_data_t _draw_data;
    ddb_waveformat_t _fmt;
    ddb_audio_data_t _input_data;
    CFTimeInterval _lastDrawTime;
}

@property (nonatomic) SpectrogramLabelsView *labelsView;
@property (nonatomic) NSView *visualizationView;
#ifndef DISABLE_METAL
@property (nonatomic) SpectrogramHistory *history;
#endif
@property (nonatomic) BOOL isListening;
@property (nonatomic) NSPopover *preferencesPopover;

@end

@implementation SpectrogramVisualizationViewController

static void
vis_callback (void *ctx, const ddb_audio_data_t *data) {
    SpectrogramVisualizationViewController *view = (__bridge SpectrogramVisualizationViewController *)(ctx);
    [view updateFFTData:data];
}

- (void)updateFFTData:(const ddb_audio_data_t *)data {
    @synchronized (self) {
        // An empty update is sent when playback stops: treat it as silence,
        // and keep the buffer, to let the history fill with silence.
        if (data->nframes == 0) {
            if (_input_data.data != NULL) {
                memset (_input_data.data, 0, _input_data.nframes * _input_data.fmt->channels * sizeof (float));
            }
            return;
        }

        // copy the input data for later consumption
        if (_input_data.nframes != data->nframes || _input_data.fmt->channels != data->fmt->channels) {
            free (_input_data.data);
            _input_data.data = malloc (data->nframes * data->fmt->channels * sizeof (float));
            _input_data.nframes = data->nframes;
        }
        memcpy (_input_data.fmt, data->fmt, sizeof (ddb_waveformat_t));
        memcpy (_input_data.data, data->data, data->nframes * data->fmt->channels * sizeof (float));
    }
}

- (void)dealloc {
    if (self.isListening) {
        deadbeef->vis_spectrum_unlisten ((__bridge void *)(self));
        self.isListening = NO;
    }
    ddb_spectrogram_dealloc (&_spectrogram);
    ddb_spectrogram_draw_data_dealloc (&_draw_data);
    ddb_spectrogram_history_dealloc (&_softwareHistory);
    free (_input_data.data);
    _input_data.data = NULL;
}

#pragma mark - Settings

- (void)updateSpectrogramSettings:(SpectrogramSettings *)settings {
    if (_spectrogram.min_freq != settings.minFrequency || _spectrogram.max_freq != settings.maxFrequency
        || _spectrogram.log_scale != settings.logarithmicScale) {
        _spectrogram.settings_did_change = 1;
    }
    _spectrogram.min_freq = settings.minFrequency;
    _spectrogram.max_freq = settings.maxFrequency;
    _spectrogram.log_scale = settings.logarithmicScale;
    _spectrogram.db_lower_bound = settings.dbLowerBound;
    _spectrogram.db_upper_bound = settings.dbUpperBound;
    _spectrogram.columns_per_second = settings.scrollSpeed * [self backingScaleFactor];

#ifndef DISABLE_METAL
    self.history.palette = settings.palette;
#endif
    [self.labelsView updateSettings:settings];
    [self updateLabels];

    // the view doesn't redraw by itself while the playback is stopped
    self.visualizationView.needsDisplay = YES;
}

/// Recompute the label and grid positions for the height in pixels, without advancing the history
- (void)computeLabelsForHeight:(int)height {
    ddb_spectrogram_update_labels (&_spectrogram);
    ddb_spectrogram_get_draw_data (&_spectrogram, height, &_draw_data);
}

/// Must not be called while drawing, since it invalidates the labels view
- (void)updateLabels {
    int height = (int)[self backingSize].height;
    if (height > 0) {
        [self computeLabelsForHeight:height];
        [self.labelsView updateDrawData:&_draw_data];
    }
}

- (CGFloat)backingScaleFactor {
    return self.view.window.backingScaleFactor > 0 ? self.view.window.backingScaleFactor : NSScreen.mainScreen.backingScaleFactor;
}

#pragma mark - View

- (void)loadView {
    self.labelsView = [SpectrogramLabelsView new];
    self.labelsView.translatesAutoresizingMaskIntoConstraints = NO;
    [self setupPlotView];

    self.view = self.labelsView;
    [super loadView];
}

/// Create the spectrogram view inside of the labels view, or replace it. The history starts empty.
- (void)setupPlotView {
    [self.visualizationView removeFromSuperview];
    ddb_spectrogram_history_dealloc (&_softwareHistory);
#ifndef DISABLE_METAL
    _renderer = nil;
    self.history = nil;
    if (self.usesMetal) {
        MetalView *metalView = [MetalView new];
        metalView.delegate = self;
        metalView.wantsLayer = YES;
        metalView.layerContentsRedrawPolicy = NSViewLayerContentsRedrawDuringViewResize;
        self.visualizationView = metalView;
    }
    else
#endif
    {
        SoftwareView *softwareView = [SoftwareView new];
        softwareView.delegate = self;
        self.visualizationView = softwareView;
    }
    self.visualizationView.translatesAutoresizingMaskIntoConstraints = NO;
    [self.labelsView addSubview:self.visualizationView];

    [NSLayoutConstraint activateConstraints:@[
        [self.visualizationView.leadingAnchor constraintEqualToAnchor:self.labelsView.leadingAnchor
                                                             constant:SpectrogramLabelsView.frequencyLabelsWidth],
        [self.visualizationView.trailingAnchor constraintEqualToAnchor:self.labelsView.trailingAnchor
                                                              constant:-SpectrogramLabelsView.legendWidth],
        [self.visualizationView.topAnchor constraintEqualToAnchor:self.labelsView.topAnchor
                                                         constant:SpectrogramLabelsView.verticalMargin],
        [self.visualizationView.bottomAnchor constraintEqualToAnchor:self.labelsView.bottomAnchor
                                                            constant:-SpectrogramLabelsView.verticalMargin],
    ]];

#ifndef DISABLE_METAL
    if (self.usesMetal) {
        [self setupMetalRenderer];
    }
#endif
}

- (void)renderingPathDidChange {
    [self setupPlotView];
    if (self.settings != nil) {
        [self updateSpectrogramSettings:self.settings];
    }
    self.labelsView.needsDisplay = YES;
}

#ifndef DISABLE_METAL
- (void)setupMetalRenderer {
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();

    CAMetalLayer *metalLayer = (CAMetalLayer *)self.visualizationView.layer;
    metalLayer.delegate = self;
    metalLayer.pixelFormat = MTLPixelFormatBGRA8Unorm;
    metalLayer.device = device;
    metalLayer.framebufferOnly = YES;

    _renderer = [[ShaderRenderer alloc] initWithMetalDevice:device
                                        drawablePixelFormat:metalLayer.pixelFormat
                                         fragmentShaderName:@"spectrogramFragmentShader"];
    _renderer.delegate = self;

    self.history = [[SpectrogramHistory alloc] initWithMetalDevice:device];
}
#endif

/// Resize the history of the current rendering path, to the size in pixels
- (void)resizeHistoryToSize:(NSSize)size {
    int width = size.width > 0 ? (int)size.width : 0;
    int height = size.height > 0 ? (int)size.height : 0;
#ifndef DISABLE_METAL
    if (self.usesMetal) {
        [self.history resizeToWidth:width height:height];
        return;
    }
#endif
    ddb_spectrogram_history_resize (&_softwareHistory, width, height);
}

/// Append the current column to the history of the current rendering path
- (void)appendColumnWithCount:(int)count {
#ifndef DISABLE_METAL
    if (self.usesMetal) {
        [self.history appendColumn:_spectrogram.column rowCount:_spectrogram.rows_count count:count];
        return;
    }
#endif
    ddb_spectrogram_history_append (&_softwareHistory, _spectrogram.column, _spectrogram.rows_count, count);
}

- (void)viewDidLoad {
    [super viewDidLoad];

    NSMenu *menu = [NSMenu new];
    NSMenuItem *paletteMenuItem = [menu addItemWithTitle:_(@"Palette") action:nil keyEquivalent:@""];
    NSMenuItem *scaleMenuItem = [menu addItemWithTitle:_(@"Frequency Scale") action:nil keyEquivalent:@""];
    NSMenuItem *speedMenuItem = [menu addItemWithTitle:_(@"Scroll Speed") action:nil keyEquivalent:@""];

    paletteMenuItem.submenu = [NSMenu new];
    for (int i = 0; i < DDB_SPECTROGRAM_PALETTE_COUNT; i++) {
        NSMenuItem *item = [paletteMenuItem.submenu addItemWithTitle:[SpectrogramSettings titleForPalette:(ddb_spectrogram_palette_t)i]
                                                              action:@selector(setPalette:)
                                                       keyEquivalent:@""];
        item.tag = i;
    }

    scaleMenuItem.submenu = [NSMenu new];
    [scaleMenuItem.submenu addItemWithTitle:_(@"Logarithmic") action:@selector(setLogarithmicScale:) keyEquivalent:@""];
    [scaleMenuItem.submenu addItemWithTitle:_(@"Linear") action:@selector(setLinearScale:) keyEquivalent:@""];

    speedMenuItem.submenu = [NSMenu new];
    for (size_t i = 0; i < sizeof (kScrollSpeeds) / sizeof (kScrollSpeeds[0]); i++) {
        NSMenuItem *item = [speedMenuItem.submenu addItemWithTitle:_(kScrollSpeedTitles[i]) action:@selector(setScrollSpeed:) keyEquivalent:@""];
        item.tag = kScrollSpeeds[i];
    }

    [menu addItem:NSMenuItem.separatorItem];
    [menu addItemWithTitle:_(@"Settings") action:@selector(preferences:) keyEquivalent:@""];

    self.view.menu = menu;

    // Setup the core
    _input_data.fmt = &_fmt;
    ddb_spectrogram_init (&_spectrogram);
    _spectrogram.max_of_stereo_data = 1;
    _isListening = NO;

    if (self.settings != nil) {
        [self updateSpectrogramSettings:self.settings];
    }
}

#pragma mark - Vis data

- (void)updateVisListening {
    BOOL isNeeded = self.isVisDataNeeded;
    if (self.isListening && !isNeeded) {
        deadbeef->vis_spectrum_unlisten ((__bridge void *)(self));
        self.isListening = NO;

        // Continue drawing silence, until the draw timer stops
        @synchronized (self) {
            if (_input_data.data != NULL) {
                memset (_input_data.data, 0, _input_data.nframes * _input_data.fmt->channels * sizeof (float));
            }
        }
    }
    else if (!self.isListening && isNeeded) {
        deadbeef->vis_spectrum_listen2 ((__bridge void *)(self), vis_callback);
        self.isListening = YES;
    }
}

- (NSSize)backingSize {
    return [self.view convertSizeToBacking:self.visualizationView.bounds.size];
}

// Called by the timer in superclass
- (void)draw {
    [self updateVisListening];

    if (!self.isVisualizationVisible) {
        return;
    }

    CFTimeInterval now = CACurrentMediaTime ();
    float dt = _lastDrawTime > 0 ? (float)(now - _lastDrawTime) : kDefaultFrameDuration;
    _lastDrawTime = now;
    if (dt > kMaxFrameDuration) {
        dt = kMaxFrameDuration;
    }

    NSSize size = [self backingSize];
    int height = (int)size.height;
    [self resizeHistoryToSize:size];

    if (height > 0) {
        _spectrogram.row_count = height;
        _spectrogram.columns_per_second = self.settings.scrollSpeed * [self backingScaleFactor];

        @synchronized (self) {
            // When stopped, add silence to the history, ignoring any data delivered before or during the stop:
            // there's no empty update when a track has ended, or can't be played.
            if (_input_data.data != NULL && deadbeef->get_output()->state() == DDB_PLAYBACK_STATE_STOPPED) {
                memset (_input_data.data, 0, _input_data.nframes * _input_data.fmt->channels * sizeof (float));
            }
            if (_input_data.nframes != 0) {
                ddb_spectrogram_process (&_spectrogram, _input_data.fmt->samplerate, _input_data.fmt->channels, _input_data.data, _input_data.nframes);
            }
        }

        int count = ddb_spectrogram_tick (&_spectrogram, dt);
        if (count > 0) {
            [self appendColumnWithCount:count];
        }
        ddb_spectrogram_get_draw_data (&_spectrogram, height, &_draw_data);
        [self.labelsView updateDrawData:&_draw_data];
    }

    self.visualizationView.needsDisplay = YES;
}

- (void)message:(uint32_t)_id ctx:(uintptr_t)ctx p1:(uint32_t)p1 p2:(uint32_t)p2 {
    if (_id == DB_EV_CONFIGCHANGED) {
        dispatch_async (dispatch_get_main_queue (), ^{
            self.labelsView.needsDisplay = YES;
            // the background color may have changed
            self.visualizationView.needsDisplay = YES;
        });
    }
    [super message:_id ctx:ctx p1:p1 p2:p2];
}

#pragma mark - Actions

- (void)setPalette:(NSMenuItem *)sender {
    self.settings.palette = (ddb_spectrogram_palette_t)sender.tag;
}

- (void)setLogarithmicScale:(NSMenuItem *)sender {
    self.settings.logarithmicScale = YES;
}

- (void)setLinearScale:(NSMenuItem *)sender {
    self.settings.logarithmicScale = NO;
}

- (void)setScrollSpeed:(NSMenuItem *)sender {
    self.settings.scrollSpeed = (int)sender.tag;
}

- (void)preferences:(NSMenuItem *)sender {
    if (self.preferencesPopover != nil) {
        [self.preferencesPopover close];
        self.preferencesPopover = nil;
    }

    self.preferencesPopover = [NSPopover new];
    self.preferencesPopover.behavior = NSPopoverBehaviorTransient;

    SpectrogramPreferencesViewController *preferencesViewController = [SpectrogramPreferencesViewController new];
    preferencesViewController.settings = self.settings;
    preferencesViewController.popover = self.preferencesPopover;

    self.preferencesPopover.contentViewController = preferencesViewController;

    [self.preferencesPopover showRelativeToRect:NSZeroRect ofView:self.view preferredEdge:NSRectEdgeMaxY];
}

- (BOOL)validateMenuItem:(NSMenuItem *)menuItem {
    BOOL on = NO;
    // (sel_isEqual, not ==: selectors of different shared objects are not the same pointer with the GNUstep runtime)
    SEL action = menuItem.action;
    if (sel_isEqual(action, @selector(setPalette:))) {
        on = self.settings.palette == menuItem.tag;
    }
    else if (sel_isEqual(action, @selector(setLogarithmicScale:))) {
        on = self.settings.logarithmicScale;
    }
    else if (sel_isEqual(action, @selector(setLinearScale:))) {
        on = !self.settings.logarithmicScale;
    }
    else if (sel_isEqual(action, @selector(setScrollSpeed:))) {
        on = self.settings.scrollSpeed == menuItem.tag;
    }
    menuItem.state = on ? NSControlStateValueOn : NSControlStateValueOff;
    return YES;
}

#pragma mark - SoftwareViewDelegate

- (CGFloat)pixelsPerPointForSoftwareView:(SoftwareView *)view {
    return [self backingScaleFactor];
}

// May be called more than once per frame: the history is only advanced by the draw timer.
- (BOOL)softwareView:(SoftwareView *)view renderIntoSurface:(const ddb_vis_surface_t *)surface isNew:(BOOL)isNew {
    // resizing here keeps the newest columns on screen while the draw timer is not running
    ddb_spectrogram_history_resize (&_softwareHistory, surface->width, surface->height);
    if (_softwareHistory.levels == NULL) {
        return NO;
    }

    NSColor *color = self.settings != nil ? self.settings.backgroundColor : VisualizationSettingsUtil.shared.backgroundColor;
    uint32_t pixel = VisPixelFromColor (color);
    float background[3] = {
        ((pixel >> 16) & 0xff) / 255.f,
        ((pixel >> 8) & 0xff) / 255.f,
        (pixel & 0xff) / 255.f,
    };
    ddb_spectrogram_colors_update (&_colors, self.settings.palette, background);

    // the size changed: there may be no timer tick to recompute for it, e.g. while stopped
    if (isNew) {
        [self computeLabelsForHeight:surface->height];
        // the labels view can't be invalidated while drawing
        dispatch_async (dispatch_get_main_queue (), ^{
            [self.labelsView updateDrawData:&self->_draw_data];
        });
    }

    ddb_spectrogram_render_image (surface, &_softwareHistory, &_colors);
    // the label positions are in the pixels of the view already
    ddb_spectrogram_render_grid (
        surface,
        _draw_data.label_freq_positions,
        _draw_data.label_freq_count,
        1,
        (float)[self backingScaleFactor]);
    return YES;
}

#ifndef DISABLE_METAL
#pragma mark - MetalViewDelegate

- (void)metalViewDidResize:(NSView *)view {
    NSSize size = [self backingSize];
    [self resizeHistoryToSize:size];
    [self updateLabels];
    [_renderer drawableResize:size];
    self.visualizationView.needsDisplay = YES;
}

#pragma mark - CALayerDelegate

- (void)displayLayer:(CALayer *)layer {
    ShaderRendererParams params = {
        .backingScaleFactor = self.view.window.screen.backingScaleFactor,
        .isVisible = self.visualizationView.window.isVisible,
        .bounds = self.visualizationView.bounds,
    };

    [_renderer renderToMetalLayer:(CAMetalLayer *)layer viewParams:params];
}

#pragma mark - ShaderRendererDelegate

static inline vector_float4
vec4color (NSColor *color) {
    CGFloat components[4];
    [[color colorUsingColorSpace:NSColorSpace.sRGBColorSpace] getComponents:components];
    return (vector_float4){ (float)components[0], (float)components[1], (float)components[2], (float)components[3] };
}

- (BOOL)applyFragParamsWithViewport:(vector_uint2)viewport
                             device:(id<MTLDevice>)device
                      commandBuffer:(id<MTLCommandBuffer>)commandBuffer
                            encoder:(id<MTLRenderCommandEncoder>)encoder
                         viewParams:(ShaderRendererParams)viewParams {
    id<MTLTexture> texture = self.history.texture;
    if (texture == nil) {
        return NO;
    }

    _Static_assert (SPECTROGRAM_MAX_GRID_LINES == DDB_SPECTROGRAM_MAX_LABEL_FREQS, "grid line count mismatch");

    struct SpectrogramFragParams params = {};
    params.backgroundColor = vec4color (self.settings != nil ? self.settings.backgroundColor : VisualizationSettingsUtil.shared.backgroundColor);
    params.lineColor = vec4color ([NSColor.whiteColor colorWithAlphaComponent:0.2]);
    params.size = viewport;
    params.historyWidth = (unsigned int)self.history.width;
    params.writeColumn = (unsigned int)self.history.writeColumn;
    params.backingScaleFactor = viewParams.backingScaleFactor;
    params.gridLineCount = _draw_data.label_freq_count;
    for (int i = 0; i < _draw_data.label_freq_count; i++) {
        params.gridLineY[i] = _draw_data.label_freq_positions[i];
    }

    [encoder setFragmentBytes:&params length:sizeof (params) atIndex:0];
    [encoder setFragmentTexture:texture atIndex:SpectrogramTextureIndexHistory];
    [encoder setFragmentTexture:self.history.paletteTexture atIndex:SpectrogramTextureIndexPalette];

    return YES;
}
#endif

@end
