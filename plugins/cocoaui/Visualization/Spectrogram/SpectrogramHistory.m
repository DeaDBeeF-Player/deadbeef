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

#import "SpectrogramHistory.h"
#import "SpectrogramShaderTypes.h"

@interface SpectrogramHistory () {
    id<MTLDevice> _device;

    // row-major copy of the texture, width * height values
    uint16_t *_pixels;
    uint16_t *_columnBuffer;
}

@property (nonatomic, nullable) id<MTLTexture> texture;
@property (nonatomic) id<MTLTexture> paletteTexture;
@property (nonatomic) NSUInteger width;
@property (nonatomic) NSUInteger height;
@property (nonatomic) NSUInteger writeColumn;

@end

@implementation SpectrogramHistory

- (instancetype)initWithMetalDevice:(id<MTLDevice>)device {
    self = [super init];
    if (self == nil) {
        return nil;
    }

    _device = device;
    _palette = DDB_SPECTROGRAM_PALETTE_MAGMA;

    MTLTextureDescriptor *descriptor = [MTLTextureDescriptor new];
    descriptor.textureType = MTLTextureType1D;
    descriptor.pixelFormat = MTLPixelFormatRGBA8Unorm;
    descriptor.width = SPECTROGRAM_PALETTE_SIZE;
    descriptor.usage = MTLTextureUsageShaderRead;
    _paletteTexture = [device newTextureWithDescriptor:descriptor];
    [self updatePaletteTexture];

    return self;
}

- (void)dealloc {
    free (_pixels);
    free (_columnBuffer);
}

- (void)setPalette:(ddb_spectrogram_palette_t)palette {
    if (_palette == palette) {
        return;
    }
    _palette = palette;
    [self updatePaletteTexture];
}

- (void)updatePaletteTexture {
    uint8_t rgba[SPECTROGRAM_PALETTE_SIZE * 4];
    ddb_spectrogram_palette_fill (_palette, rgba, SPECTROGRAM_PALETTE_SIZE);
    [_paletteTexture replaceRegion:MTLRegionMake1D (0, SPECTROGRAM_PALETTE_SIZE)
                       mipmapLevel:0
                         withBytes:rgba
                       bytesPerRow:sizeof (rgba)];
}

- (void)resizeToWidth:(NSUInteger)width height:(NSUInteger)height {
    if (width == self.width && height == self.height) {
        return;
    }

    uint16_t *pixels = NULL;
    if (width > 0 && height > 0) {
        pixels = calloc (width * height, sizeof (uint16_t));

        if (height == self.height && _pixels != NULL) {
            // keep the newest columns, and put them to the right edge
            NSUInteger keep = MIN (width, self.width);
            for (NSUInteger i = 0; i < keep; i++) {
                NSUInteger sourceColumn = (self.writeColumn + self.width - keep + i) % self.width;
                NSUInteger destinationColumn = width - keep + i;
                for (NSUInteger y = 0; y < height; y++) {
                    pixels[y * width + destinationColumn] = _pixels[y * self.width + sourceColumn];
                }
            }
        }
    }

    free (_pixels);
    free (_columnBuffer);
    _pixels = pixels;
    _columnBuffer = height > 0 ? calloc (height, sizeof (uint16_t)) : NULL;
    self.width = width;
    self.height = height;
    self.writeColumn = 0;

    if (pixels == NULL) {
        self.texture = nil;
        return;
    }

    MTLTextureDescriptor *descriptor = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR16Unorm
                                                                                          width:width
                                                                                         height:height
                                                                                      mipmapped:NO];
    descriptor.usage = MTLTextureUsageShaderRead;
    id<MTLTexture> texture = [_device newTextureWithDescriptor:descriptor];
    [texture replaceRegion:MTLRegionMake2D (0, 0, width, height)
               mipmapLevel:0
                 withBytes:pixels
               bytesPerRow:width * sizeof (uint16_t)];
    self.texture = texture;
}

- (void)appendColumn:(const float *)values rowCount:(NSUInteger)rowCount count:(NSUInteger)count {
    if (self.texture == nil || rowCount != self.height || count == 0) {
        return;
    }

    // all the columns would be overwritten
    if (count > self.width) {
        count = self.width;
    }

    for (NSUInteger y = 0; y < self.height; y++) {
        float value = values[y];
        if (value < 0) {
            value = 0;
        }
        else if (value > 1) {
            value = 1;
        }
        _columnBuffer[y] = (uint16_t)(value * UINT16_MAX + 0.5f);
    }

    for (NSUInteger i = 0; i < count; i++) {
        NSUInteger column = self.writeColumn;
        for (NSUInteger y = 0; y < self.height; y++) {
            _pixels[y * self.width + column] = _columnBuffer[y];
        }
        [self.texture replaceRegion:MTLRegionMake2D (column, 0, 1, self.height)
                        mipmapLevel:0
                          withBytes:_columnBuffer
                        bytesPerRow:sizeof (uint16_t)];
        self.writeColumn = (column + 1) % self.width;
    }
}

- (void)clear {
    if (self.texture == nil) {
        return;
    }
    memset (_pixels, 0, self.width * self.height * sizeof (uint16_t));
    [self.texture replaceRegion:MTLRegionMake2D (0, 0, self.width, self.height)
                    mipmapLevel:0
                      withBytes:_pixels
                    bytesPerRow:self.width * sizeof (uint16_t)];
    self.writeColumn = 0;
}

@end

#endif
