#include <assert.h>
#include <deadbeef/deadbeef.h>
#import "Localization.h"
#import "SoftwareView.h"
#import "SpectrumAnalyzerPreferencesWindowController.h"
#import "SpectrumAnalyzerPreferencesViewController.h"
#import "SpectrumAnalyzerVisualizationViewController.h"
#import "SpectrumAnalyzerLabelsView.h"
#import "VisualizationSettingsUtil.h"
#include "analyzer.h"
#include "spectrum_render.h"
#import <objc/runtime.h>
#ifndef DISABLE_METAL
#import <QuartzCore/CAMetalLayer.h>
#import "MetalView.h"
#import "MetalBufferLoop.h"
#import "ShaderRenderer.h"
#import "SpectrumShaderTypes.h"
#endif

extern DB_functions_t *deadbeef;

#define VisXOffset 40
#define VisYOffset 12

#define LOWER_BOUND -80
static NSString * const kWindowIsVisibleKey = @"view.window.isVisible";
static void *kIsVisibleContext = &kIsVisibleContext;

@interface SpectrumAnalyzerVisualizationViewController() <SoftwareViewDelegate
#ifndef DISABLE_METAL
    , MetalViewDelegate, CALayerDelegate, ShaderRendererDelegate
#endif
> {
#ifndef DISABLE_METAL
    ShaderRenderer *_renderer;
#endif
    ddb_vis_mask_t _mask;
    ddb_analyzer_t _analyzer;
    ddb_analyzer_draw_data_t _draw_data;
    ddb_waveformat_t _fmt;
    ddb_audio_data_t _input_data;
}

@property (nonatomic) SpectrumAnalyzerPreferencesWindowController *preferencesWindowController;
@property (nonatomic) NSPopover *preferencesPopover;
@property (nonatomic) SpectrumAnalyzerLabelsView *labelsView;
@property (nonatomic) NSView *visualizationView;

@property (nonatomic) BOOL isListening;

#ifndef DISABLE_METAL
@property (nonatomic) MetalBufferLoop *bufferLoop;
@property (nonatomic) MetalBufferLoop *lookupBufferLoop;
#endif

@end

@implementation SpectrumAnalyzerVisualizationViewController

static void vis_callback (void *ctx, const ddb_audio_data_t *data) {
    SpectrumAnalyzerVisualizationViewController *view = (__bridge SpectrumAnalyzerVisualizationViewController *)(ctx);
    [view updateFFTData:data];
}

/// Must be called inside of @synchronized (self)
- (void)clearInputData {
    if (_input_data.data != NULL) {
        memset (_input_data.data, 0, _input_data.nframes * _input_data.fmt->channels * sizeof (float));
    }
}

- (BOOL)isFading {
    return !ddb_analyzer_is_empty (&_analyzer);
}

- (void)updateFFTData:(const ddb_audio_data_t *)data {
    @synchronized (self) {
        // An empty update is sent when playback stops: treat it as silence,
        // and keep the buffer, to let the bars and peaks fall off.
        if (data->nframes == 0) {
            [self clearInputData];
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
    ddb_analyzer_dealloc(&_analyzer);
    ddb_analyzer_draw_data_dealloc(&_draw_data);
    ddb_vis_mask_dealloc(&_mask);
    free (_input_data.data);
    _input_data.data = NULL;
    [self removeObserver:self forKeyPath:kWindowIsVisibleKey];
}


- (void)updateAnalyzerSettings:(SpectrumAnalyzerSettings * _Nonnull)settings {
    [self.labelsView updateSettings:settings];
    BOOL barsDidChange = _analyzer.bar_gap_denominator != settings.distanceBetweenBars;
    if (_analyzer.mode != settings.mode || _analyzer.octave_bars_step != settings.barGranularity) {
        _analyzer.mode_did_change = 1;
        barsDidChange = YES;
    }
    _analyzer.mode = settings.mode;
    _analyzer.bar_gap_denominator = settings.distanceBetweenBars;
    _analyzer.octave_bars_step = settings.barGranularity;
    _analyzer.enable_bar_index_lookup_table = 1;

    // the view doesn't redraw by itself while the playback is stopped
    if (barsDidChange) {
        [self draw];
    }
    else {
        self.visualizationView.needsDisplay = YES;
    }
}

- (void)loadView {
    self.labelsView = [SpectrumAnalyzerLabelsView new];
    self.labelsView.translatesAutoresizingMaskIntoConstraints = NO;
    [self setupPlotView];

    self.view = self.labelsView;
    [super loadView];
}

/// Create the plot view inside of the labels view, or replace it
- (void)setupPlotView {
    [self.visualizationView removeFromSuperview];
#ifndef DISABLE_METAL
    _renderer = nil;
    self.bufferLoop = nil;
    self.lookupBufferLoop = nil;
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
        [self.visualizationView.leadingAnchor constraintEqualToAnchor:self.labelsView.leadingAnchor constant:VisXOffset],
        [self.visualizationView.trailingAnchor constraintEqualToAnchor:self.labelsView.trailingAnchor],
        [self.visualizationView.topAnchor constraintEqualToAnchor:self.labelsView.topAnchor constant:VisYOffset],
        [self.visualizationView.bottomAnchor constraintEqualToAnchor:self.labelsView.bottomAnchor],
    ]];

#ifndef DISABLE_METAL
    if (self.usesMetal) {
        [self setupMetalRenderer];
    }
#endif
}

- (void)renderingPathDidChange {
    [self setupPlotView];
}

- (void)updateVisListening {
    BOOL isNeeded = self.isVisDataNeeded;
    if (self.isListening && !isNeeded) {
        deadbeef->vis_spectrum_unlisten ((__bridge void *)(self));
        self.isListening = NO;

        // Continue drawing silence, to let the bars and peaks fall off.
        // A paused picture stays, also when it's drawn again, e.g. after the window was hidden.
        if (deadbeef->get_output()->state() != DDB_PLAYBACK_STATE_PAUSED) {
            @synchronized (self) {
                [self clearInputData];
            }
        }
    }
    else if (!self.isListening && isNeeded) {
        deadbeef->vis_spectrum_listen2((__bridge void *)(self), vis_callback);
        self.isListening = YES;
    }
}

- (void)observeValueForKeyPath:(NSString *)keyPath ofObject:(id)object change:(NSDictionary<NSKeyValueChangeKey,id> *)change context:(void *)context {
    if (context == kIsVisibleContext) {
        [self updateVisListening];
    }
    else {
        [super observeValueForKeyPath:keyPath ofObject:object change:change context:context];
    }
}

#ifndef DISABLE_METAL
- (void)setupMetalRenderer {
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();

    CAMetalLayer *metalLayer = (CAMetalLayer *)self.visualizationView.layer;
    metalLayer.delegate = self;
    metalLayer.pixelFormat = MTLPixelFormatBGRA8Unorm;
    metalLayer.device = MTLCreateSystemDefaultDevice();
    metalLayer.framebufferOnly = YES;

    _renderer = [[ShaderRenderer alloc] initWithMetalDevice:device
                                        drawablePixelFormat:metalLayer.pixelFormat
                                         fragmentShaderName:@"spectrumFragmentShader"
    ];
    _renderer.delegate = self;

    self.bufferLoop = [[MetalBufferLoop alloc] initWithMetalDevice:device bufferCount:3];
    self.lookupBufferLoop = [[MetalBufferLoop alloc] initWithMetalDevice:device bufferCount:3];
}
#endif

- (void)viewDidLoad {
    [super viewDidLoad];
    NSMenu *menu = [NSMenu new];
    NSMenuItem *modeMenuItem = [menu addItemWithTitle:_(@"Mode") action:nil keyEquivalent:@""];
    NSMenuItem *gapSizeMenuItem = [menu addItemWithTitle:_(@"Gap Size") action:nil keyEquivalent:@""];

    modeMenuItem.submenu = [NSMenu new];
    gapSizeMenuItem.submenu = [NSMenu new];

    [modeMenuItem.submenu addItemWithTitle:_(@"Discrete Frequencies") action:@selector(setDiscreteFrequenciesMode:) keyEquivalent:@""];
    [modeMenuItem.submenu addItemWithTitle:_(@"1/12 Octave Bands") action:@selector(set12BarsPerOctaveMode:) keyEquivalent:@""];
    [modeMenuItem.submenu addItemWithTitle:_(@"1/24 Octave Bands") action:@selector(set24BarsPerOctaveMode:) keyEquivalent:@""];

    [gapSizeMenuItem.submenu addItemWithTitle:_(@"None") action:@selector(setNoGap:) keyEquivalent:@""];
    [gapSizeMenuItem.submenu addItemWithTitle:_(@"1/2 Bar") action:@selector(setHalfGap:) keyEquivalent:@""];
    [gapSizeMenuItem.submenu addItemWithTitle:_(@"1/3 Bar") action:@selector(setThirdGap:) keyEquivalent:@""];
    [gapSizeMenuItem.submenu addItemWithTitle:_(@"1/4 Bar") action:@selector(setFourthGap:) keyEquivalent:@""];
    [gapSizeMenuItem.submenu addItemWithTitle:_(@"1/5 Bar") action:@selector(setFifthGap:) keyEquivalent:@""];
    [gapSizeMenuItem.submenu addItemWithTitle:_(@"1/6 Bar") action:@selector(setSixthGap:) keyEquivalent:@""];
    [gapSizeMenuItem.submenu addItemWithTitle:_(@"1/7 Bar") action:@selector(setSeventhGap:) keyEquivalent:@""];
    [gapSizeMenuItem.submenu addItemWithTitle:_(@"1/8 Bar") action:@selector(setEighthGap:) keyEquivalent:@""];
    [gapSizeMenuItem.submenu addItemWithTitle:_(@"1/9 Bar") action:@selector(setNinthGap:) keyEquivalent:@""];
    [gapSizeMenuItem.submenu addItemWithTitle:_(@"1/10 Bar") action:@selector(setTenthGap:) keyEquivalent:@""];

    [menu addItem:NSMenuItem.separatorItem];
    [menu addItemWithTitle:_(@"Settings") action:@selector(preferences:) keyEquivalent:@""];

    self.view.menu = menu;

    // Setup analyzer
    _input_data.fmt = &_fmt;

    ddb_analyzer_init(&_analyzer);
    _analyzer.db_lower_bound = LOWER_BOUND;
    _analyzer.peak_hold = 10;
    _analyzer.view_width = 1000;
    _analyzer.fractional_bars = 1;
    _analyzer.octave_bars_step = 2;
    _analyzer.max_of_stereo_data = 1;
    _analyzer.mode = DDB_ANALYZER_MODE_FREQUENCIES;
    _analyzer.mode = DDB_ANALYZER_MODE_OCTAVE_NOTE_BANDS;
    _isListening = NO;

    [self addObserver:self forKeyPath:kWindowIsVisibleKey options:NSKeyValueObservingOptionInitial context:kIsVisibleContext];
}

- (BOOL)updateDrawData {
    // for some reason KVO is not triggered when the window becomes hidden
    [self updateVisListening];

    if (!self.isVisualizationVisible || _input_data.nframes == 0) {
        return NO;
    }
    CGFloat scale = self.view.window.backingScaleFactor;
    BOOL isStopped = deadbeef->get_output()->state() == DDB_PLAYBACK_STATE_STOPPED;

    @synchronized (self) {
        // When stopped, fall off to silence, ignoring any data delivered before or during the stop:
        // there's no empty update when a track has ended, or can't be played.
        if (isStopped) {
            [self clearInputData];
        }
        ddb_analyzer_process(&_analyzer, _input_data.fmt->samplerate, _input_data.fmt->channels, _input_data.data, _input_data.nframes);
        if (isStopped) {
            ddb_analyzer_tick_stopped(&_analyzer);
        }
        else {
            ddb_analyzer_tick(&_analyzer);
        }
        ddb_analyzer_get_draw_data(&_analyzer, self.visualizationView.bounds.size.width * scale, self.visualizationView.bounds.size.height * scale, &_draw_data);
    }

    return YES;
}

// Called by the timer in superclass
- (void)draw {
    if ([self updateDrawData]) {
        [self.labelsView updateDrawData:&_draw_data];
    }
    
    self.visualizationView.needsDisplay = YES;
}

#pragma mark - Actions

- (void)setDiscreteFrequenciesMode:(NSMenuItem *)sender {
    self.settings.mode = DDB_ANALYZER_MODE_FREQUENCIES;
}

- (void)set12BarsPerOctaveMode:(NSMenuItem *)sender {
    self.settings.mode = DDB_ANALYZER_MODE_OCTAVE_NOTE_BANDS;
    self.settings.barGranularity = 2;
}

- (void)set24BarsPerOctaveMode:(NSMenuItem *)sender {
    self.settings.mode = DDB_ANALYZER_MODE_OCTAVE_NOTE_BANDS;
    self.settings.barGranularity = 1;
}

- (void)setNoGap:(NSMenuItem *)sender {
    self.settings.distanceBetweenBars = 0;
}

- (void)setHalfGap:(NSMenuItem *)sender {
    self.settings.distanceBetweenBars = 2;
}

- (void)setThirdGap:(NSMenuItem *)sender {
    self.settings.distanceBetweenBars = 3;
}

- (void)setFourthGap:(NSMenuItem *)sender {
    self.settings.distanceBetweenBars = 4;
}

- (void)setFifthGap:(NSMenuItem *)sender {
    self.settings.distanceBetweenBars = 5;
}

- (void)setSixthGap:(NSMenuItem *)sender {
    self.settings.distanceBetweenBars = 6;
}

- (void)setSeventhGap:(NSMenuItem *)sender {
    self.settings.distanceBetweenBars = 7;
}

- (void)setEighthGap:(NSMenuItem *)sender {
    self.settings.distanceBetweenBars = 8;
}

- (void)setNinthGap:(NSMenuItem *)sender {
    self.settings.distanceBetweenBars = 9;
}

- (void)setTenthGap:(NSMenuItem *)sender {
    self.settings.distanceBetweenBars = 10;
}

- (void)preferences:(NSMenuItem *)sender {
    if (self.preferencesPopover != nil) {
        [self.preferencesPopover close];
        self.preferencesPopover = nil;
    }

    self.preferencesPopover = [NSPopover new];
    self.preferencesPopover.behavior = NSPopoverBehaviorTransient;

    SpectrumAnalyzerPreferencesViewController *preferencesViewController = [SpectrumAnalyzerPreferencesViewController new];
    preferencesViewController.settings = self.settings;
    preferencesViewController.popover = self.preferencesPopover;

    self.preferencesPopover.contentViewController = preferencesViewController;

    [self.preferencesPopover showRelativeToRect:NSZeroRect ofView:self.view preferredEdge:NSRectEdgeMaxY];
}

- (BOOL)validateMenuItem:(NSMenuItem *)menuItem {
    // (sel_isEqual, not ==: selectors of different shared objects are not the same pointer with the GNUstep runtime)
    SEL action = menuItem.action;
    if (sel_isEqual(action, @selector(setDiscreteFrequenciesMode:)) && self.settings.mode == DDB_ANALYZER_MODE_FREQUENCIES) {
        menuItem.state = NSControlStateValueOn;
    }
    else if (sel_isEqual(action, @selector(set12BarsPerOctaveMode:)) && self.settings.mode == DDB_ANALYZER_MODE_OCTAVE_NOTE_BANDS && self.settings.barGranularity == 2) {
        menuItem.state = NSControlStateValueOn;
    }
    else if (sel_isEqual(action, @selector(set24BarsPerOctaveMode:)) && self.settings.mode == DDB_ANALYZER_MODE_OCTAVE_NOTE_BANDS && self.settings.barGranularity == 1) {
        menuItem.state = NSControlStateValueOn;
    }
    else if (sel_isEqual(action, @selector(setNoGap:)) && self.settings.distanceBetweenBars == 0) {
        menuItem.state = NSControlStateValueOn;
    }
    else if (sel_isEqual(action, @selector(setHalfGap:)) && self.settings.distanceBetweenBars == 2) {
        menuItem.state = NSControlStateValueOn;
    }
    else if (sel_isEqual(action, @selector(setThirdGap:)) && self.settings.distanceBetweenBars == 3) {
        menuItem.state = NSControlStateValueOn;
    }
    else if (sel_isEqual(action, @selector(setFourthGap:)) && self.settings.distanceBetweenBars == 4) {
        menuItem.state = NSControlStateValueOn;
    }
    else if (sel_isEqual(action, @selector(setFifthGap:)) && self.settings.distanceBetweenBars == 5) {
        menuItem.state = NSControlStateValueOn;
    }
    else if (sel_isEqual(action, @selector(setSixthGap:)) && self.settings.distanceBetweenBars == 6) {
        menuItem.state = NSControlStateValueOn;
    }
    else if (sel_isEqual(action, @selector(setSeventhGap:)) && self.settings.distanceBetweenBars == 7) {
        menuItem.state = NSControlStateValueOn;
    }
    else if (sel_isEqual(action, @selector(setEighthGap:)) && self.settings.distanceBetweenBars == 8) {
        menuItem.state = NSControlStateValueOn;
    }
    else if (sel_isEqual(action, @selector(setNinthGap:)) && self.settings.distanceBetweenBars == 9) {
        menuItem.state = NSControlStateValueOn;
    }
    else if (sel_isEqual(action, @selector(setTenthGap:)) && self.settings.distanceBetweenBars == 10) {
        menuItem.state = NSControlStateValueOn;
    }
    else {
        menuItem.state = NSControlStateValueOff;
    }

    return YES;
}

- (void)message:(uint32_t)_id ctx:(uintptr_t)ctx p1:(uint32_t)p1 p2:(uint32_t)p2 {
    if (_id == DB_EV_CONFIGCHANGED) {
        dispatch_async(dispatch_get_main_queue(), ^{
            self.labelsView.needsDisplay = YES;
            // the colors may have changed
            self.visualizationView.needsDisplay = YES;
        });
    }
    [super message:_id ctx:ctx p1:p1 p2:p2];
}

- (NSColor *)backgroundColor {
    if (self.settings.useCustomBackgroundColor) {
        NSColor *color = self.settings.customBackgroundColor;
        if (color != nil) {
            return color;
        }
    }

    return VisualizationSettingsUtil.shared.backgroundColor;
}

- (NSColor *)barColor {
    if (self.settings.useCustomBarColor) {
        NSColor *color = self.settings.customBarColor;
        if (color != nil) {
            return color;
        }
    }
    NSColor *tempColor = [VisualizationSettingsUtil.shared.baseColor colorUsingColorSpace:NSColorSpace.sRGBColorSpace];
    CGFloat h, s, b, a;
    [tempColor getHue:&h saturation:&s brightness:&b alpha:&a];
    return [NSColor colorWithHue:h saturation:s brightness:b*0.7 alpha:1];
}

- (NSColor *)peakColor {
    if (self.settings.useCustomPeakColor) {
        NSColor *color = self.settings.customPeakColor;
        if (color != nil) {
            return color;
        }
    }
    NSColor *tempColor = [VisualizationSettingsUtil.shared.baseColor colorUsingColorSpace:NSColorSpace.sRGBColorSpace];
    CGFloat h, s, b, a;
    [tempColor getHue:&h saturation:&s brightness:&b alpha:&a];

    return [NSColor colorWithHue:h saturation:s*0.7 brightness:b*1.1 alpha:1];
}


- (NSColor *)lineColor {
    return [NSColor.whiteColor colorWithAlphaComponent:0.4];
}

#pragma mark - SoftwareViewDelegate

- (CGFloat)pixelsPerPointForSoftwareView:(SoftwareView *)view {
    return view.window.backingScaleFactor;
}

- (BOOL)softwareView:(SoftwareView *)view renderIntoSurface:(const ddb_vis_surface_t *)surface isNew:(BOOL)isNew {
    float scale = (float)view.window.backingScaleFactor;

    // the size changed: there may be no new data to recompute for it, e.g. while stopped
    if (isNew) {
        @synchronized (self) {
            ddb_analyzer_get_draw_data (&_analyzer, surface->width, surface->height, &_draw_data);
        }
        if (_draw_data.label_freq_count > 0) {
            // the labels view can't be invalidated while drawing
            dispatch_async (dispatch_get_main_queue (), ^{
                [self.labelsView updateDrawData:&self->_draw_data];
            });
        }
    }

    // the draw data is in the pixels of the view already
    ddb_spectrum_render_params_t params = {
        .background_color = VisPixelFromColor (self.backgroundColor),
        .bar_color = VisPixelFromColor (self.barColor),
        .peak_color = VisPixelFromColor (self.peakColor),
        .grid_color = VisPixelFromColor (self.lineColor),
        .grid_alpha = (float)self.lineColor.alphaComponent,
        .plot_left = 0,
        .grid_right = surface->width,
        .grid_top = 0,
        .grid_height = surface->height,
        .grid_line_count = -LOWER_BOUND / 10,
        .bar_bottom = surface->height,
        .scale = 1,
        .line_width = scale,
    };
    ddb_spectrum_render (surface, &_draw_data, &params, &_mask);
    return YES;
}

#ifndef DISABLE_METAL
static inline vector_float4 vec4color (NSColor *color) {
    CGFloat components[4];
    [[color colorUsingColorSpace:NSColorSpace.sRGBColorSpace] getComponents:components];
    return (vector_float4){ (float)components[0], (float)components[1], (float)components[2], (float)components[3] };
}

//#pragma mark - AAPLViewDelegate
//
//- (void)drawableResize:(CGSize)size {
//    CGFloat scale = self.view.window.backingScaleFactor;
//    @synchronized (self) {
//        ddb_analyzer_get_draw_data(&_analyzer, self.visualizationView.bounds.size.width * scale, self.visualizationView.bounds.size.height * scale, &_draw_data);
//    }
//    [_renderer drawableResize:size];
//}
//
//- (void)renderToMetalLayer:(nonnull CAMetalLayer *)layer viewParams:(AAPLViewParams)params {
//    [_renderer renderToMetalLayer:layer viewParams:params];
//}

#pragma mark - MetalViewDelegate

- (void)metalViewDidResize:(NSView *)view {
    NSSize size = [self.view convertSizeToBacking:self.visualizationView.bounds.size];
    @synchronized (self) {
        ddb_analyzer_get_draw_data(&_analyzer, size.width, size.height, &_draw_data);
    }
    if (_draw_data.label_freq_count > 0) {
        [self.labelsView updateDrawData:&_draw_data];
    }

    [_renderer drawableResize:size];
}

#pragma mark - CALayerDelegate

- (void)displayLayer:(CALayer *)layer {
    ShaderRendererParams params = {
        .backingScaleFactor = self.view.window.screen.backingScaleFactor,
        .isVisible = self.visualizationView.window.isVisible,
        .bounds = self.visualizationView.bounds
    };

    [_renderer renderToMetalLayer:(CAMetalLayer *)layer viewParams:params];
}

#pragma mark - ShaderRendererDelegate

- (BOOL)applyFragParamsWithViewport:(vector_uint2)viewport device:(id<MTLDevice>)device commandBuffer:(id<MTLCommandBuffer>)commandBuffer encoder:(id<MTLRenderCommandEncoder>)encoder viewParams:(ShaderRendererParams)viewParams {

    struct SpectrumFragParams params;

    params.backgroundColor = vec4color([self.backgroundColor colorUsingColorSpace:NSColorSpace.sRGBColorSpace]);

    params.barColor = vec4color(self.barColor);
    params.peakColor = vec4color(self.peakColor);
    params.lineColor = vec4color(self.lineColor);
    params.size.x = viewport.x;
    params.size.y = viewport.y;
    params.barCount = _draw_data.bar_count;
    params.gridLineCount = -LOWER_BOUND / 10;
    params.backingScaleFactor = viewParams.backingScaleFactor;
    params.barWidth = _draw_data.bar_width;
    params.discreteFrequencies = _draw_data.mode == DDB_ANALYZER_MODE_FREQUENCIES;
    [encoder setFragmentBytes:&params length:sizeof (params) atIndex:0];

    assert(sizeof(struct SpectrumFragBar) == sizeof (ddb_analyzer_draw_bar_t));

    // bar data

    // the properties may be reset while the frame is in flight, but the loops which the buffers are taken from
    // must be signalled, so the completion handler needs to keep them
    MetalBufferLoop *bufferLoop = self.bufferLoop;
    MetalBufferLoop *lookupBufferLoop = self.lookupBufferLoop;

    if (_draw_data.bars == NULL) {
        // unused / empty
        NSUInteger size = sizeof (struct SpectrumFragBar);
        id<MTLBuffer> buffer = [bufferLoop nextBufferForSize:size];
        memset(buffer.contents, 0, size);
        [encoder setFragmentBuffer:buffer offset:0 atIndex:1];
        id<MTLBuffer> lookupBuffer = [lookupBufferLoop nextBufferForSize:4];
        memset(lookupBuffer.contents, 0, 4);
        [encoder setFragmentBuffer:lookupBuffer offset:0 atIndex:2];
    }
    else if (_draw_data.mode == DDB_ANALYZER_MODE_FREQUENCIES) {
        NSUInteger size = _draw_data.bar_count * sizeof (struct SpectrumFragBar);
        id<MTLBuffer> buffer = [bufferLoop nextBufferForSize:size];
        memcpy (buffer.contents, _draw_data.bars, size);
        [encoder setFragmentBuffer:buffer offset:0 atIndex:1];

        NSUInteger lookupSize = _draw_data.bar_index_for_x_coordinate_table_size * sizeof (int);
        id<MTLBuffer> lookupBuffer = [lookupBufferLoop nextBufferForSize:lookupSize];
        if (_draw_data.bar_index_for_x_coordinate_table != NULL) {
            memcpy (lookupBuffer.contents, _draw_data.bar_index_for_x_coordinate_table, lookupSize);
        } else {
            memset (lookupBuffer.contents, 0, lookupSize);
        }
        [encoder setFragmentBuffer:lookupBuffer offset:0 atIndex:2];
    }
    else {
        NSUInteger size = _draw_data.bar_count * sizeof (struct SpectrumFragBar);
        id<MTLBuffer> buffer = [bufferLoop nextBufferForSize:size];
        memcpy (buffer.contents, _draw_data.bars, size);
        [encoder setFragmentBuffer:buffer offset:0 atIndex:1];
        // unused / empty
        id<MTLBuffer> lookupBuffer = [lookupBufferLoop nextBufferForSize:4];
        memset (lookupBuffer.contents, 0, 4);
        [encoder setFragmentBuffer:lookupBuffer offset:0 atIndex:2];
    }

    [commandBuffer addCompletedHandler:^(id<MTLCommandBuffer> _Nonnull completedCommandBuffer) {
        [bufferLoop signalCompletion];
        [lookupBufferLoop signalCompletion];
    }];

    return YES;
}
#endif

@end
