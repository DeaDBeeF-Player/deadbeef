#include <metal_stdlib>

using namespace metal;

#include "ShaderRendererTypes.h"
#include "ScopeShaderTypes.h"
#include "SpectrumShaderTypes.h"
#include "SpectrogramShaderTypes.h"
#include "VectorscopeShaderTypes.h"

struct RasterizerData {
    float4 position [[position]];
};

vertex RasterizerData
vertexShader(uint vertexID [[vertex_id]],
             constant ShaderRendererVertex *vertices [[buffer(ShaderRendererVertexInputIndexVertices)]],
             constant vector_uint2 *viewportSizePointer [[buffer(ShaderRendererVertexInputIndexViewportSize)]]) {
    RasterizerData out;

    // Index into the array of positions to get the current vertex.
    // The positions are specified in pixel dimensions (i.e. a value of 100
    // is 100 pixels from the origin).
    float2 pixelSpacePosition = vertices[vertexID].position.xy;

    // Get the viewport size and cast to float.
    vector_float2 viewportSize = vector_float2(*viewportSizePointer);
    

    // To convert from positions in pixel space to positions in clip-space,
    //  divide the pixel coordinates by half the size of the viewport.
    out.position = vector_float4(0.0, 0.0, 0.0, 1.0);
    out.position.xy = pixelSpacePosition / (viewportSize / 2.0);

    return out;
}

fragment float4 scopeFragmentShader(RasterizerData in [[stage_in]], constant ScopeFragParams &params [[buffer(0)]], constant float2 *minmax [[buffer(1)]]) {
    float index = floor(in.position.x/params.scale);
    float y = floor(in.position.y / params.scale);

    int coffs = 0;
    float line = 0;
    for (int c = 0; c < params.channels; c++) {
        int minmax_index = coffs + index;
        float ymin = minmax[minmax_index].x;
        float ymax = minmax[minmax_index].y;
        line += smoothstep(ymin - 1, ymin, y) * smoothstep(-ymax - 1, -ymax, -y);
//        line += step(ymin, y) * step(-ymax, -y);
        coffs += params.point_count;
    }

    line = clamp(line, 0.f, 1.f);

    // ensure the index is in range of the minmax array
    line *= step(index, params.point_count-1);
    line *= step(0, index);

    return params.color * line + params.backgroundColor * (1.0 - line);
}

// sdBox credit: https://iquilezles.org/articles/distfunctions2d/
float sdBox(float2 p, float2 b) {
    float2 d = abs(p)-b;
    return length(max(d,0.0)) + min(max(d.x,d.y),0.0);
}

float drawBar(
    float x, float y, float barX,
    float barY, float barWidth, float barHeight
) {
    float2 p(x - barX - barWidth/2, y - barY - barHeight/2);
    float2 b(barWidth/2, barHeight/2);
    float d = sdBox(p, b);
    return smoothstep(1, -1, d);
}

float4 drawSpectrumBar(float x, float y, int barIndex, float barWidth, float4 out, constant SpectrumFragParams &params, constant SpectrumFragBar *barData) {
    // fetch bar data
    float xpos = barData[barIndex].barX;
    float peak_ypos = barData[barIndex].peakY;
    float bar_height = barData[barIndex].barHeight;

    float line = 0;

    // bars
    line = drawBar(x, y, xpos, params.size.y - bar_height, barWidth, bar_height);
    out = params.barColor * line + out * (1-line);

    // peaks
    line = drawBar(x, y, xpos, params.size.y - peak_ypos - params.backingScaleFactor/2, barWidth, params.backingScaleFactor);
    out = params.peakColor * line + out * (1-line);

    return out;
}

fragment float4
spectrumFragmentShader(
                       RasterizerData in [[stage_in]],
                       constant SpectrumFragParams &params [[buffer(0)]],
                       constant SpectrumFragBar *barData [[buffer(1)]],
                       constant int *barIndexTable [[buffer(2)]]
                       )
{
    float x = in.position.x;
    float y = in.position.y;

    float4 out = params.backgroundColor;

    // grid
    float lineAlpha = params.lineColor.w;
    for (int i = 0; i < params.gridLineCount; i++) {
        float lineY = params.size.y * (float)i / (float)params.gridLineCount;

        // dotted line with 001 pattern
        float mask = saturate((float)(((int)(x / params.backingScaleFactor)) % 3) - 1);
        float line = mask * drawBar(x, y, 0, lineY, params.size.x, params.backingScaleFactor);

        out.xyz = params.lineColor.xyz * line * lineAlpha + out.xyz * (1 - line * lineAlpha);
    }

    if (params.barCount == 0) {
        return out;
    }

    int barIndex;
    float barWidth;
    if (!params.discreteFrequencies) {
        // octave bands
        barIndex = x / (float)params.size.x * params.barCount;
        barIndex = clamp(barIndex, 0, params.barCount-1);
        barWidth = params.barWidth;
    }
    else {
        barIndex = barIndexTable[(int)x];
        if (barIndex == -1) {
            return out;
        }
        barWidth = params.backingScaleFactor;
    }

    out = drawSpectrumBar(x, y, barIndex, barWidth, out, params, barData);

    return out;
}

fragment float4
spectrogramFragmentShader(
                          RasterizerData in [[stage_in]],
                          constant SpectrogramFragParams &params [[buffer(0)]],
                          texture2d<float> history [[texture(SpectrogramTextureIndexHistory)]],
                          texture1d<float> palette [[texture(SpectrogramTextureIndexPalette)]]
                          )
{
    // The history is a ring buffer of columns, and wraps around horizontally.
    constexpr sampler historySampler(coord::normalized, address::repeat, filter::linear);
    constexpr sampler paletteSampler(coord::normalized, address::clamp_to_edge, filter::linear);

    float x = in.position.x;
    float y = in.position.y;

    // The oldest column is the one which is going to be written next, and goes to the left edge.
    // Newer columns follow to the right.
    float u = (float)params.writeColumn / (float)params.historyWidth + x / (float)params.size.x;

    // Row 0 (the lowest frequency) is at the bottom of the view.
    float v = 1.0 - y / (float)params.size.y;

    float level = history.sample(historySampler, float2(u, v)).r;

    float paletteCoord = (0.5 + level * (SPECTROGRAM_PALETTE_SIZE - 1)) / SPECTROGRAM_PALETTE_SIZE;
    float3 color = palette.sample(paletteSampler, paletteCoord).rgb;

    // Silence is drawn with the background color
    float4 out = params.backgroundColor;
    out.rgb = mix(out.rgb, color, smoothstep(0.0, 0.03, level));

    // frequency grid
    float lineAlpha = params.lineColor.w;
    float yFromBottom = (float)params.size.y - y;
    // dotted line with 001 pattern
    float mask = saturate((float)(((int)(x / params.backingScaleFactor)) % 3) - 1);
    for (int i = 0; i < params.gridLineCount && i < SPECTROGRAM_MAX_GRID_LINES; i++) {
        float line = mask * (1.0 - smoothstep(0.0, params.backingScaleFactor, fabs(yFromBottom - params.gridLineY[i])));
        out.rgb = mix(out.rgb, params.lineColor.rgb, line * lineAlpha);
    }

    return out;
}

// MARK: - Vectorscope

struct VectorscopeFullscreenData {
    float4 position [[position]];
};

// A triangle which covers the whole target, no vertex buffer needed
vertex VectorscopeFullscreenData
vectorscopeFullscreenVertex(uint vertexID [[vertex_id]]) {
    float2 positions[3] = { float2(-1, -1), float2(3, -1), float2(-1, 3) };
    VectorscopeFullscreenData out;
    out.position = float4(positions[vertexID], 0, 1);
    return out;
}

// Blended over the persistence texture: the previous frame is replaced with the background by @c fade.
fragment float4
vectorscopeFadeFragment(
                        VectorscopeFullscreenData in [[stage_in]],
                        constant VectorscopeTraceParams &params [[buffer(VectorscopeBufferIndexParams)]]
                        )
{
    return float4(params.backgroundColor.rgb, params.fade);
}

struct VectorscopeTraceData {
    float4 position [[position]];

    /// Signed distance from the middle of the segment, pixels
    float across;
};

// Every segment between 2 neighbour points is an instance of a quad.
vertex VectorscopeTraceData
vectorscopeTraceVertex(
                       uint vertexID [[vertex_id]],
                       uint instanceID [[instance_id]],
                       constant float2 *points [[buffer(VectorscopeBufferIndexPoints)]],
                       constant VectorscopeTraceParams &params [[buffer(VectorscopeBufferIndexParams)]]
                       )
{
    float2 size = float2(params.size);
    float2 a = params.center + points[instanceID] * params.halfSize;
    float2 b = params.center + points[instanceID + 1] * params.halfSize;

    float2 delta = b - a;
    float len = length(delta);
    float2 dir = len > 0.0001 ? delta / len : float2(1, 0);
    float2 normal = float2(-dir.y, dir.x);

    // half width, plus 1 pixel for the anti-aliased edge
    float hw = params.lineWidth * 0.5 + 1.0;

    // The ends are extended by the half width, which makes the joints and the single points round enough.
    a -= dir * hw;
    b += dir * hw;

    // 2 triangles: (a-, a+, b-), (b-, a+, b+)
    const float2 corners[6] = { float2(0, -1), float2(0, 1), float2(1, -1), float2(1, -1), float2(0, 1), float2(1, 1) };
    float2 corner = corners[vertexID];
    float2 position = mix(a, b, corner.x) + normal * corner.y * hw;

    VectorscopeTraceData out;
    out.position = float4(position / size * 2.0 - 1.0, 0, 1);
    out.across = corner.y * hw;
    return out;
}

fragment float4
vectorscopeTraceFragment(
                         VectorscopeTraceData in [[stage_in]],
                         constant VectorscopeTraceParams &params [[buffer(VectorscopeBufferIndexParams)]]
                         )
{
    float coverage = saturate(params.lineWidth * 0.5 + 0.5 - fabs(in.across));
    return float4(params.color.rgb, coverage * params.intensity);
}

fragment float4
vectorscopePresentFragment(
                           VectorscopeFullscreenData in [[stage_in]],
                           texture2d<float> trace [[texture(VectorscopeTextureIndexTrace)]],
                           constant VectorscopePresentParams &params [[buffer(VectorscopeBufferIndexParams)]]
                           )
{
    constexpr sampler traceSampler(coord::pixel, address::clamp_to_edge, filter::nearest);
    float4 out = trace.sample(traceSampler, in.position.xy);
    // the alpha channel of the persistence texture is a by-product of blending
    out.a = 1.0;

    if (!params.showGraticule) {
        return out;
    }

    // in.position has the origin at the top left, the center is measured from the bottom left.
    float2 q = in.position.xy - float2(params.center.x, (float)params.size.y - params.center.y);
    float halfSize = params.halfSize;
    float w = params.lineWidth;

    // distance to each element of the graticule
    float axes = min(fabs(q.x), fabs(q.y));
    float diagonals = min(fabs(q.x - q.y), fabs(q.x + q.y)) * 0.70710678;
    float circle = fabs(length(q) - halfSize);
    float frame = min(fabs(fabs(q.x) - halfSize), fabs(fabs(q.y) - halfSize));

    float d = min(min(axes, diagonals), min(circle, frame));
    float line = 1.0 - smoothstep(0.0, w, d - w * 0.5);

    // only inside of the plot square
    float inside = step(fabs(q.x), halfSize + w) * step(fabs(q.y), halfSize + w);

    out.rgb = mix(out.rgb, params.gridColor.rgb, line * inside * params.gridColor.a);
    return out;
}
