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

#ifndef DISABLE_METAL

#import "MetalBufferLoop.h"
#import "VectorscopeOverlayView.h"
#import "VectorscopeRenderer.h"
#import "VectorscopeShaderTypes.h"

// The persistence texture needs more precision than the drawable has: with 8 bits the fade stops short of the
// background color, as soon as a single step is less than half of a level.
static const MTLPixelFormat kTracePixelFormat = MTLPixelFormatRGBA16Unorm;
// Not every GPU has the above. With this one the faded traces leave a faint ghost, but the vectorscope works.
static const MTLPixelFormat kFallbackTracePixelFormat = MTLPixelFormatBGRA8Unorm;

/// The nearest color which the 8 bit drawable can represent: the remains of the faded trace, which are much less than
/// half of a level, then look exactly the same as the background.
static vector_float4
_quantizeColor (vector_float4 color) {
    for (int i = 0; i < 4; i++) {
        color[i] = roundf (color[i] * 255.f) / 255.f;
    }
    return color;
}

@interface VectorscopeRenderer () {
    id<MTLDevice> _device;
    id<MTLCommandQueue> _commandQueue;
    id<MTLRenderPipelineState> _fadePipeline;
    id<MTLRenderPipelineState> _tracePipeline;
    id<MTLRenderPipelineState> _presentPipeline;

    CGSize _drawableSize;

    // The persistence texture, same size as the drawable
    MTLPixelFormat _tracePixelFormat;
    id<MTLTexture> _traceTexture;
    BOOL _traceTextureNeedsClear;

    MetalBufferLoop *_pointsBufferLoop;
}
@end

@implementation VectorscopeRenderer

- (instancetype)initWithMetalDevice:(id<MTLDevice>)device drawablePixelFormat:(MTLPixelFormat)drawablePixelFormat {
    self = [super init];
    if (self == nil) {
        return nil;
    }

    _device = device;
    _commandQueue = [device newCommandQueue];
    _pointsBufferLoop = [[MetalBufferLoop alloc] initWithMetalDevice:device bufferCount:3];

    id<MTLLibrary> library = [device newDefaultLibrary];
    if (library == nil) {
        NSLog (@"VectorscopeRenderer: couldn't create the default shader library");
        return nil;
    }

    id<MTLFunction> fullscreenVertex = [library newFunctionWithName:@"vectorscopeFullscreenVertex"];
    id<MTLFunction> fadeFragment = [library newFunctionWithName:@"vectorscopeFadeFragment"];
    id<MTLFunction> traceVertex = [library newFunctionWithName:@"vectorscopeTraceVertex"];
    id<MTLFunction> traceFragment = [library newFunctionWithName:@"vectorscopeTraceFragment"];
    id<MTLFunction> presentFragment = [library newFunctionWithName:@"vectorscopePresentFragment"];
    if (fullscreenVertex == nil || fadeFragment == nil || traceVertex == nil || traceFragment == nil
        || presentFragment == nil) {
        NSLog (@"VectorscopeRenderer: couldn't load the shader functions");
        return nil;
    }

    // Fade and trace render into the persistence texture, present renders into the drawable
    MTLRenderPipelineDescriptor *descriptor = [MTLRenderPipelineDescriptor new];
    _tracePixelFormat = kTracePixelFormat;
    descriptor.colorAttachments[0].pixelFormat = _tracePixelFormat;
    MTLRenderPipelineColorAttachmentDescriptor *attachment = descriptor.colorAttachments[0];

    // Fade and trace: source-over blending
    attachment.blendingEnabled = YES;
    attachment.rgbBlendOperation = MTLBlendOperationAdd;
    attachment.alphaBlendOperation = MTLBlendOperationAdd;
    attachment.sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
    attachment.sourceAlphaBlendFactor = MTLBlendFactorSourceAlpha;
    attachment.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
    attachment.destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;

    descriptor.label = @"Vectorscope fade";
    descriptor.vertexFunction = fullscreenVertex;
    descriptor.fragmentFunction = fadeFragment;
    _fadePipeline = [self pipelineForDescriptor:descriptor];
    if (_fadePipeline == nil) {
        NSLog (@"VectorscopeRenderer: falling back to the 8 bit persistence texture");
        _tracePixelFormat = kFallbackTracePixelFormat;
        attachment.pixelFormat = _tracePixelFormat;
        _fadePipeline = [self pipelineForDescriptor:descriptor];
    }

    descriptor.label = @"Vectorscope trace";
    descriptor.vertexFunction = traceVertex;
    descriptor.fragmentFunction = traceFragment;
    _tracePipeline = [self pipelineForDescriptor:descriptor];

    // Present: no blending
    attachment.blendingEnabled = NO;
    attachment.pixelFormat = drawablePixelFormat;
    descriptor.label = @"Vectorscope present";
    descriptor.vertexFunction = fullscreenVertex;
    descriptor.fragmentFunction = presentFragment;
    _presentPipeline = [self pipelineForDescriptor:descriptor];

    if (_fadePipeline == nil || _tracePipeline == nil || _presentPipeline == nil) {
        return nil;
    }

    return self;
}

- (nullable id<MTLRenderPipelineState>)pipelineForDescriptor:(MTLRenderPipelineDescriptor *)descriptor {
    NSError *error;
    id<MTLRenderPipelineState> state = [_device newRenderPipelineStateWithDescriptor:descriptor error:&error];
    if (state == nil) {
        NSLog (@"VectorscopeRenderer: failed to create the pipeline %@: %@", descriptor.label, error);
    }
    return state;
}

- (void)drawableResize:(CGSize)drawableSize {
    if (CGSizeEqualToSize (drawableSize, _drawableSize)) {
        return;
    }
    _drawableSize = drawableSize;
    _traceTexture = nil;
}

- (void)ensureTraceTexture {
    NSUInteger width = (NSUInteger)_drawableSize.width;
    NSUInteger height = (NSUInteger)_drawableSize.height;
    if (_traceTexture != nil && _traceTexture.width == width && _traceTexture.height == height) {
        return;
    }

    MTLTextureDescriptor *descriptor = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:_tracePixelFormat
                                                                                          width:width
                                                                                         height:height
                                                                                      mipmapped:NO];
    descriptor.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    descriptor.storageMode = MTLStorageModePrivate;
    _traceTexture = [_device newTextureWithDescriptor:descriptor];
    _traceTexture.label = @"Vectorscope persistence";
    _traceTextureNeedsClear = YES;
}

- (void)renderToMetalLayer:(CAMetalLayer *)metalLayer
                    points:(const ddb_vectorscope_point_t *)points
                pointCount:(int)pointCount
                    params:(VectorscopeRenderParams)params {
    if (_drawableSize.width < 1 || _drawableSize.height < 1) {
        return;
    }

    metalLayer.drawableSize = _drawableSize;
    id<CAMetalDrawable> drawable = [metalLayer nextDrawable];
    if (drawable == nil) {
        return;
    }

    [self ensureTraceTexture];

    vector_float4 backgroundColor = _quantizeColor (params.backgroundColor);

    vector_uint2 size = { (unsigned int)_drawableSize.width, (unsigned int)_drawableSize.height };
    float halfSize = (float)VectorscopePlotHalfSize (_drawableSize, VectorscopePlotMargin * params.backingScaleFactor);

    struct VectorscopeTraceParams traceParams = {
        .color = params.traceColor,
        .backgroundColor = backgroundColor,
        .size = size,
        .center = { size.x / 2.f, size.y / 2.f },
        .halfSize = halfSize,
        .lineWidth = params.lineWidth,
        .intensity = params.intensity,
        .fade = params.fade,
    };

    struct VectorscopePresentParams presentParams = {
        .gridColor = params.gridColor,
        .size = size,
        .center = traceParams.center,
        .halfSize = halfSize,
        .lineWidth = params.gridLineWidth,
        .showGraticule = params.showGraticule,
    };

    id<MTLCommandBuffer> commandBuffer = [_commandQueue commandBuffer];
    commandBuffer.label = @"Vectorscope";

    // The persistence texture: fade, then draw the trace
    MTLRenderPassDescriptor *traceDescriptor = [MTLRenderPassDescriptor new];
    traceDescriptor.colorAttachments[0].texture = _traceTexture;
    traceDescriptor.colorAttachments[0].storeAction = MTLStoreActionStore;
    if (_traceTextureNeedsClear) {
        traceDescriptor.colorAttachments[0].loadAction = MTLLoadActionClear;
        traceDescriptor.colorAttachments[0].clearColor = MTLClearColorMake (
            backgroundColor.x,
            backgroundColor.y,
            backgroundColor.z,
            1);
        _traceTextureNeedsClear = NO;
    }
    else {
        traceDescriptor.colorAttachments[0].loadAction = MTLLoadActionLoad;
    }

    id<MTLRenderCommandEncoder> encoder = [commandBuffer renderCommandEncoderWithDescriptor:traceDescriptor];
    [encoder setViewport:(MTLViewport){ 0, 0, _drawableSize.width, _drawableSize.height, 0, 1 }];

    [encoder setRenderPipelineState:_fadePipeline];
    [encoder setFragmentBytes:&traceParams length:sizeof (traceParams) atIndex:VectorscopeBufferIndexParams];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];

    BOOL hasTrace = pointCount >= 2 && points != NULL;
    id<MTLBuffer> pointsBuffer = nil;
    if (hasTrace) {
        size_t pointsSize = pointCount * sizeof (ddb_vectorscope_point_t);
        pointsBuffer = [_pointsBufferLoop nextBufferForSize:pointsSize];
        memcpy (pointsBuffer.contents, points, pointsSize);

        [encoder setRenderPipelineState:_tracePipeline];
        [encoder setVertexBuffer:pointsBuffer offset:0 atIndex:VectorscopeBufferIndexPoints];
        [encoder setVertexBytes:&traceParams length:sizeof (traceParams) atIndex:VectorscopeBufferIndexParams];
        [encoder setFragmentBytes:&traceParams length:sizeof (traceParams) atIndex:VectorscopeBufferIndexParams];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangle
                    vertexStart:0
                    vertexCount:6
                  instanceCount:pointCount - 1];
    }
    [encoder endEncoding];

    // The drawable: the persistence texture with the graticule
    MTLRenderPassDescriptor *presentDescriptor = [MTLRenderPassDescriptor new];
    presentDescriptor.colorAttachments[0].texture = drawable.texture;
    presentDescriptor.colorAttachments[0].loadAction = MTLLoadActionDontCare;
    presentDescriptor.colorAttachments[0].storeAction = MTLStoreActionStore;

    encoder = [commandBuffer renderCommandEncoderWithDescriptor:presentDescriptor];
    [encoder setViewport:(MTLViewport){ 0, 0, _drawableSize.width, _drawableSize.height, 0, 1 }];
    [encoder setRenderPipelineState:_presentPipeline];
    [encoder setFragmentTexture:_traceTexture atIndex:VectorscopeTextureIndexTrace];
    [encoder setFragmentBytes:&presentParams length:sizeof (presentParams) atIndex:VectorscopeBufferIndexParams];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
    [encoder endEncoding];

    MetalBufferLoop *loop = hasTrace ? _pointsBufferLoop : nil;
    [commandBuffer addCompletedHandler:^(id<MTLCommandBuffer> _Nonnull completed) {
        [loop signalCompletion];
    }];

    [commandBuffer presentDrawable:drawable];
    [commandBuffer commit];
}

@end

#endif
