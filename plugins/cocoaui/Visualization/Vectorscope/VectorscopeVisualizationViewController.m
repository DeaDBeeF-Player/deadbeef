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
#import "VectorscopeOverlayView.h"
#import "VectorscopePreferencesViewController.h"
#import "VectorscopeRenderer.h"
#import "VectorscopeVisualizationViewController.h"
#import "VisualizationSettingsUtil.h"
#include "vectorscope.h"

extern DB_functions_t *deadbeef;

static const float kDefaultFrameDuration = 1 / 30.f;

// A longer pause between the frames (e.g. after the visualization was hidden) must not erase the persistence at once
static const float kMaxFrameDuration = 0.1f;

// How fast the correlation meter follows the signal, seconds
static const float kCorrelationSmoothingTime = 0.15f;

static const float kGains[] = { 0.5f, 1.f, 2.f, 4.f };
static NSString * const kGainTitles[] = { @"0.5x", @"1x", @"2x", @"4x" };

@interface VectorscopeVisualizationViewController () <MetalViewDelegate, CALayerDelegate> {
    VectorscopeRenderer *_renderer;
    ddb_vectorscope_t _vectorscope;
    ddb_vectorscope_draw_data_t _draw_data;
    CFTimeInterval _lastDrawTime;

    // How much of the persistence texture is going to be replaced by the next rendered frame
    float _pendingFade;
    float _smoothedCorrelation;
}

@property (nonatomic) VectorscopeOverlayView *overlayView;
@property (nonatomic) NSView *visualizationView;
@property (nonatomic) NSLayoutConstraint *bottomConstraint;
@property (nonatomic) BOOL isListening;
@property (nonatomic) NSPopover *preferencesPopover;

@end

@implementation VectorscopeVisualizationViewController

static void
vis_callback (void *ctx, const ddb_audio_data_t *data) {
    VectorscopeVisualizationViewController *view = (__bridge VectorscopeVisualizationViewController *)(ctx);
    [view updateWaveformData:data];
}

- (void)updateWaveformData:(const ddb_audio_data_t *)data {
    @synchronized (self) {
        ddb_vectorscope_process (&_vectorscope, data->fmt->samplerate, data->fmt->channels, data->data, data->nframes);
    }
}

- (void)dealloc {
    if (self.isListening) {
        deadbeef->vis_waveform_unlisten ((__bridge void *)(self));
        self.isListening = NO;
    }
    ddb_vectorscope_dealloc (&_vectorscope);
    ddb_vectorscope_draw_data_dealloc (&_draw_data);
}

#pragma mark - Settings

- (void)updateVectorscopeSettings:(VectorscopeSettings *)settings {
    @synchronized (self) {
        _vectorscope.mode = settings.mode;
        _vectorscope.gain = settings.gain;
    }

    // The room for the correlation meter
    self.bottomConstraint.constant = settings.showCorrelation ? -VectorscopeOverlayView.meterHeight : 0;

    [self.overlayView updateSettings:settings];
    self.visualizationView.needsDisplay = YES;
}

- (CGFloat)backingScaleFactor {
    return self.view.window.backingScaleFactor > 0 ? self.view.window.backingScaleFactor : NSScreen.mainScreen.backingScaleFactor;
}

#pragma mark - View

- (void)loadView {
    self.overlayView = [VectorscopeOverlayView new];
    MetalView *metalView = [MetalView new];
    metalView.delegate = self;
    self.visualizationView = metalView;
    self.visualizationView.wantsLayer = YES;
    self.visualizationView.layerContentsRedrawPolicy = NSViewLayerContentsRedrawDuringViewResize;
    [self setupMetalRenderer];

    self.overlayView.translatesAutoresizingMaskIntoConstraints = NO;
    self.visualizationView.translatesAutoresizingMaskIntoConstraints = NO;

    [self.overlayView addSubview:self.visualizationView];

    self.bottomConstraint = [self.visualizationView.bottomAnchor constraintEqualToAnchor:self.overlayView.bottomAnchor];
    [NSLayoutConstraint activateConstraints:@[
        [self.visualizationView.leadingAnchor constraintEqualToAnchor:self.overlayView.leadingAnchor],
        [self.visualizationView.trailingAnchor constraintEqualToAnchor:self.overlayView.trailingAnchor],
        [self.visualizationView.topAnchor constraintEqualToAnchor:self.overlayView.topAnchor],
        self.bottomConstraint,
    ]];

    self.view = self.overlayView;
    [super loadView];
}

- (void)setupMetalRenderer {
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();

    CAMetalLayer *metalLayer = (CAMetalLayer *)self.visualizationView.layer;
    metalLayer.delegate = self;
    metalLayer.pixelFormat = MTLPixelFormatBGRA8Unorm;
    metalLayer.device = device;
    metalLayer.framebufferOnly = YES;

    _renderer = [[VectorscopeRenderer alloc] initWithMetalDevice:device drawablePixelFormat:metalLayer.pixelFormat];
}

- (void)viewDidLoad {
    [super viewDidLoad];

    NSMenu *menu = [NSMenu new];
    NSMenuItem *modeMenuItem = [menu addItemWithTitle:@"Mode" action:nil keyEquivalent:@""];
    NSMenuItem *gainMenuItem = [menu addItemWithTitle:@"Gain" action:nil keyEquivalent:@""];
    NSMenuItem *lineWidthMenuItem = [menu addItemWithTitle:@"Line Width" action:nil keyEquivalent:@""];

    lineWidthMenuItem.submenu = [NSMenu new];
    NSMenuItem *autoItem = [lineWidthMenuItem.submenu addItemWithTitle:@"Auto" action:@selector(setLineWidth:) keyEquivalent:@""];
    autoItem.tag = 0;
    for (int px = 1; px <= 2; px++) {
        NSMenuItem *item = [lineWidthMenuItem.submenu addItemWithTitle:[NSString stringWithFormat:@"%d px", px]
                                                                action:@selector(setLineWidth:)
                                                         keyEquivalent:@""];
        item.tag = px;
    }

    modeMenuItem.submenu = [NSMenu new];
    for (int mode = DDB_VECTORSCOPE_LISSAJOUS; mode <= DDB_VECTORSCOPE_GONIOMETER; mode++) {
        NSMenuItem *item = [modeMenuItem.submenu addItemWithTitle:[VectorscopeSettings titleForMode:(ddb_vectorscope_mode_t)mode]
                                                           action:@selector(setMode:)
                                                    keyEquivalent:@""];
        item.tag = mode;
    }

    gainMenuItem.submenu = [NSMenu new];
    for (size_t i = 0; i < sizeof (kGains) / sizeof (kGains[0]); i++) {
        NSMenuItem *item = [gainMenuItem.submenu addItemWithTitle:kGainTitles[i] action:@selector(setGain:) keyEquivalent:@""];
        item.tag = (NSInteger)i;
    }

    [menu addItem:NSMenuItem.separatorItem];
    [menu addItemWithTitle:@"Persistence" action:@selector(togglePersistence:) keyEquivalent:@""];
    [menu addItemWithTitle:@"Graticule" action:@selector(toggleGraticule:) keyEquivalent:@""];
    [menu addItemWithTitle:@"Correlation Meter" action:@selector(toggleCorrelation:) keyEquivalent:@""];
    [menu addItem:NSMenuItem.separatorItem];
    [menu addItemWithTitle:@"Preferences" action:@selector(preferences:) keyEquivalent:@""];

    self.view.menu = menu;

    // Setup the core
    ddb_vectorscope_init (&_vectorscope);
    _isListening = NO;

    if (self.settings != nil) {
        [self updateVectorscopeSettings:self.settings];
    }
}

#pragma mark - Vis data

- (void)updateVisListening {
    BOOL isNeeded = self.isVisDataNeeded;
    if (self.isListening && !isNeeded) {
        deadbeef->vis_waveform_unlisten ((__bridge void *)(self));
        self.isListening = NO;

        // Continue drawing silence, until the draw timer stops
        @synchronized (self) {
            ddb_vectorscope_clear (&_vectorscope);
        }
    }
    else if (!self.isListening && isNeeded) {
        deadbeef->vis_waveform_listen ((__bridge void *)(self), vis_callback);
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

    BOOL isPlaying = deadbeef->get_output ()->state () == DDB_PLAYBACK_STATE_PLAYING;

    @synchronized (self) {
        // The last received samples would stay on screen otherwise: let the trace fade out
        if (!isPlaying) {
            ddb_vectorscope_clear (&_vectorscope);
        }
        ddb_vectorscope_get_draw_data (&_vectorscope, &_draw_data);
    }

    // Persistence: the previous frame fades exponentially with the time constant
    float fade = 1.f;
    if (self.settings.persistence) {
        float tau = MAX (self.settings.persistenceTime, 1) / 1000.f;
        fade = 1.f - expf (-dt / tau);
    }
    _pendingFade = 1.f - (1.f - _pendingFade) * (1.f - fade);

    // Correlation meter smoothing
    float smoothing = 1.f - expf (-dt / kCorrelationSmoothingTime);
    _smoothedCorrelation += (_draw_data.correlation - _smoothedCorrelation) * smoothing;
    [self.overlayView updateCorrelation:_smoothedCorrelation];

    self.visualizationView.needsDisplay = YES;
}

- (void)message:(uint32_t)_id ctx:(uintptr_t)ctx p1:(uint32_t)p1 p2:(uint32_t)p2 {
    if (_id == DB_EV_CONFIGCHANGED) {
        dispatch_async (dispatch_get_main_queue (), ^{
            self.overlayView.needsDisplay = YES;
            self.visualizationView.needsDisplay = YES;
        });
    }
    [super message:_id ctx:ctx p1:p1 p2:p2];
}

#pragma mark - Actions

- (void)setMode:(NSMenuItem *)sender {
    self.settings.mode = (ddb_vectorscope_mode_t)sender.tag;
}

- (void)setGain:(NSMenuItem *)sender {
    self.settings.gain = kGains[sender.tag];
}

- (void)setLineWidth:(NSMenuItem *)sender {
    self.settings.lineWidth = (int)sender.tag;
}

- (void)togglePersistence:(NSMenuItem *)sender {
    self.settings.persistence = !self.settings.persistence;
}

- (void)toggleGraticule:(NSMenuItem *)sender {
    self.settings.showGraticule = !self.settings.showGraticule;
}

- (void)toggleCorrelation:(NSMenuItem *)sender {
    self.settings.showCorrelation = !self.settings.showCorrelation;
}

- (void)preferences:(NSMenuItem *)sender {
    if (self.preferencesPopover != nil) {
        [self.preferencesPopover close];
        self.preferencesPopover = nil;
    }

    self.preferencesPopover = [NSPopover new];
    self.preferencesPopover.behavior = NSPopoverBehaviorTransient;

    VectorscopePreferencesViewController *preferencesViewController = [VectorscopePreferencesViewController new];
    preferencesViewController.settings = self.settings;
    preferencesViewController.popover = self.preferencesPopover;

    self.preferencesPopover.contentViewController = preferencesViewController;

    [self.preferencesPopover showRelativeToRect:NSZeroRect ofView:self.view preferredEdge:NSRectEdgeMaxY];
}

- (BOOL)validateMenuItem:(NSMenuItem *)menuItem {
    BOOL on = NO;
    if (menuItem.action == @selector(setMode:)) {
        on = self.settings.mode == menuItem.tag;
    }
    else if (menuItem.action == @selector(setGain:)) {
        on = self.settings.gain == kGains[menuItem.tag];
    }
    else if (menuItem.action == @selector(setLineWidth:)) {
        on = self.settings.lineWidth == menuItem.tag;
    }
    else if (menuItem.action == @selector(togglePersistence:)) {
        on = self.settings.persistence;
    }
    else if (menuItem.action == @selector(toggleGraticule:)) {
        on = self.settings.showGraticule;
    }
    else if (menuItem.action == @selector(toggleCorrelation:)) {
        on = self.settings.showCorrelation;
    }
    menuItem.state = on ? NSControlStateValueOn : NSControlStateValueOff;
    return YES;
}

#pragma mark - MetalViewDelegate

- (void)metalViewDidResize:(NSView *)view {
    [_renderer drawableResize:[self backingSize]];
    [self.overlayView setNeedsDisplay:YES];
}

#pragma mark - CALayerDelegate

static inline vector_float4
vec4color (NSColor *color) {
    CGFloat components[4];
    [[color colorUsingColorSpace:NSColorSpace.sRGBColorSpace] getComponents:components];
    return (vector_float4){ (float)components[0], (float)components[1], (float)components[2], (float)components[3] };
}

- (void)displayLayer:(CALayer *)layer {
    VectorscopeSettings *settings = self.settings;
    CGFloat scale = [self backingScaleFactor];

    VectorscopeRenderParams params = {
        .traceColor = vec4color (settings != nil ? settings.traceColor : VisualizationSettingsUtil.shared.baseColor),
        .backgroundColor = vec4color (settings != nil ? settings.backgroundColor : VisualizationSettingsUtil.shared.backgroundColor),
        .gridColor = vec4color ([NSColor.whiteColor colorWithAlphaComponent:0.15]),
        .lineWidth = settings.lineWidth > 0 ? (float)settings.lineWidth : (float)scale,
        .intensity = settings.persistence ? 0.85f : 1.f,
        .fade = _pendingFade,
        .gridLineWidth = (float)scale,
        .showGraticule = settings.showGraticule,
        .backingScaleFactor = scale,
    };

    // Rendering the same frame again, e.g. after a resize, must not fade the image any further
    _pendingFade = 0;

    // The trace must not be drawn over the previous frame when persistence is off: with fade 1 it gets replaced.
    [_renderer renderToMetalLayer:(CAMetalLayer *)layer
                           points:_draw_data.points
                       pointCount:_draw_data.point_count
                           params:params];
}

@end
