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

#import <QuartzCore/CAMetalLayer.h>
#include <deadbeef/deadbeef.h>
#import "MetalView.h"
#import "ShaderRenderer.h"
#import "SpectrogramHistory.h"
#import "SpectrogramLabelsView.h"
#import "SpectrogramPreferencesViewController.h"
#import "SpectrogramShaderTypes.h"
#import "SpectrogramVisualizationViewController.h"
#import "VisualizationSettingsUtil.h"
#include "spectrogram.h"

extern DB_functions_t *deadbeef;

static const float kDefaultFrameDuration = 1 / 30.f;

// A longer pause between the frames (e.g. after the visualization was hidden) must not move the image far
static const float kMaxFrameDuration = 0.1f;

static const int kScrollSpeeds[] = { 50, 100, 200, 400 };
static NSString * const kScrollSpeedTitles[] = { @"Slow", @"Normal", @"Fast", @"Very Fast" };

@interface SpectrogramVisualizationViewController () <MetalViewDelegate, CALayerDelegate, ShaderRendererDelegate> {
    ShaderRenderer *_renderer;
    ddb_spectrogram_t _spectrogram;
    ddb_spectrogram_draw_data_t _draw_data;
    ddb_waveformat_t _fmt;
    ddb_audio_data_t _input_data;
    CFTimeInterval _lastDrawTime;
}

@property (nonatomic) SpectrogramLabelsView *labelsView;
@property (nonatomic) NSView *visualizationView;
@property (nonatomic) SpectrogramHistory *history;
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

    self.history.palette = settings.palette;
    [self.labelsView updateSettings:settings];
}

- (CGFloat)backingScaleFactor {
    return self.view.window.backingScaleFactor > 0 ? self.view.window.backingScaleFactor : NSScreen.mainScreen.backingScaleFactor;
}

#pragma mark - View

- (void)loadView {
    self.labelsView = [SpectrogramLabelsView new];
    MetalView *metalView = [MetalView new];
    metalView.delegate = self;
    self.visualizationView = metalView;
    self.visualizationView.wantsLayer = YES;
    self.visualizationView.layerContentsRedrawPolicy = NSViewLayerContentsRedrawDuringViewResize;
    [self setupMetalRenderer];

    self.labelsView.translatesAutoresizingMaskIntoConstraints = NO;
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

    self.view = self.labelsView;
    [super loadView];
}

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

- (void)viewDidLoad {
    [super viewDidLoad];

    NSMenu *menu = [NSMenu new];
    NSMenuItem *paletteMenuItem = [menu addItemWithTitle:@"Palette" action:nil keyEquivalent:@""];
    NSMenuItem *scaleMenuItem = [menu addItemWithTitle:@"Frequency Scale" action:nil keyEquivalent:@""];
    NSMenuItem *speedMenuItem = [menu addItemWithTitle:@"Scroll Speed" action:nil keyEquivalent:@""];

    paletteMenuItem.submenu = [NSMenu new];
    for (int i = 0; i < DDB_SPECTROGRAM_PALETTE_COUNT; i++) {
        NSMenuItem *item = [paletteMenuItem.submenu addItemWithTitle:[SpectrogramSettings titleForPalette:(ddb_spectrogram_palette_t)i]
                                                              action:@selector(setPalette:)
                                                       keyEquivalent:@""];
        item.tag = i;
    }

    scaleMenuItem.submenu = [NSMenu new];
    [scaleMenuItem.submenu addItemWithTitle:@"Logarithmic" action:@selector(setLogarithmicScale:) keyEquivalent:@""];
    [scaleMenuItem.submenu addItemWithTitle:@"Linear" action:@selector(setLinearScale:) keyEquivalent:@""];

    speedMenuItem.submenu = [NSMenu new];
    for (size_t i = 0; i < sizeof (kScrollSpeeds) / sizeof (kScrollSpeeds[0]); i++) {
        NSMenuItem *item = [speedMenuItem.submenu addItemWithTitle:kScrollSpeedTitles[i] action:@selector(setScrollSpeed:) keyEquivalent:@""];
        item.tag = kScrollSpeeds[i];
    }

    [menu addItem:NSMenuItem.separatorItem];
    [menu addItemWithTitle:@"Preferences" action:@selector(preferences:) keyEquivalent:@""];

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
    int width = (int)size.width;
    int height = (int)size.height;
    [self.history resizeToWidth:width > 0 ? width : 0 height:height > 0 ? height : 0];

    if (height > 0) {
        _spectrogram.row_count = height;
        _spectrogram.columns_per_second = self.settings.scrollSpeed * [self backingScaleFactor];

        @synchronized (self) {
            if (_input_data.nframes != 0) {
                ddb_spectrogram_process (&_spectrogram, _input_data.fmt->samplerate, _input_data.fmt->channels, _input_data.data, _input_data.nframes);
            }
        }

        int count = ddb_spectrogram_tick (&_spectrogram, dt);
        if (count > 0) {
            [self.history appendColumn:_spectrogram.column rowCount:_spectrogram.rows_count count:count];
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
    if (menuItem.action == @selector(setPalette:)) {
        on = self.settings.palette == menuItem.tag;
    }
    else if (menuItem.action == @selector(setLogarithmicScale:)) {
        on = self.settings.logarithmicScale;
    }
    else if (menuItem.action == @selector(setLinearScale:)) {
        on = !self.settings.logarithmicScale;
    }
    else if (menuItem.action == @selector(setScrollSpeed:)) {
        on = self.settings.scrollSpeed == menuItem.tag;
    }
    menuItem.state = on ? NSControlStateValueOn : NSControlStateValueOff;
    return YES;
}

#pragma mark - MetalViewDelegate

- (void)metalViewDidResize:(NSView *)view {
    NSSize size = [self backingSize];
    [self.history resizeToWidth:size.width > 0 ? (NSUInteger)size.width : 0
                         height:size.height > 0 ? (NSUInteger)size.height : 0];
    [_renderer drawableResize:size];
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

@end
