#!/usr/bin/env python3
# Packs PNG icons into a Windows .ico file, with the standard library only (zlib, struct), at build time:
#
#   make_ico.py OUTPUT.ico icon16.png icon24.png ...
#
# The icons must be RGBA PNGs (8 or 16 bits per channel, not interlaced). Every size of 255 pixels or less is stored as
# a 32 bit BMP with an alpha channel, which every Windows version reads; a size of 256 pixels is stored as an 8 bit PNG,
# as the Windows icon format defines. The output depends on the input files only.
import struct
import sys
import zlib


def read_png(path):
    """Returns (width, height, RGBA bytes with 8 bits per channel, rows from top to bottom)."""
    with open(path, 'rb') as f:
        data = f.read()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise SystemExit('%s: not a PNG file' % path)
    pos = 8
    idat = []
    header = None
    while pos < len(data):
        length, kind = struct.unpack('>I4s', data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b'IHDR':
            header = struct.unpack('>IIBBBBB', body)
        elif kind == b'IDAT':
            idat.append(body)
        elif kind == b'IEND':
            break
    if header is None:
        raise SystemExit('%s: no header' % path)
    width, height, depth, color_type, _, _, interlace = header
    if color_type != 6 or depth not in (8, 16) or interlace != 0:
        raise SystemExit('%s: needs an RGBA PNG with 8 or 16 bits per channel, not interlaced' % path)
    bpp = 4 * depth // 8
    stride = width * bpp
    raw = zlib.decompress(b''.join(idat))
    if len(raw) != (stride + 1) * height:
        raise SystemExit('%s: wrong amount of picture data' % path)
    rows = []
    previous = bytearray(stride)
    for y in range(height):
        kind = raw[y * (stride + 1)]
        line = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for x in range(stride):
            left = line[x - bpp] if x >= bpp else 0
            up = previous[x]
            upper_left = previous[x - bpp] if x >= bpp else 0
            if kind == 1:
                line[x] = (line[x] + left) & 255
            elif kind == 2:
                line[x] = (line[x] + up) & 255
            elif kind == 3:
                line[x] = (line[x] + (left + up) // 2) & 255
            elif kind == 4:
                p = left + up - upper_left
                pa, pb, pc = abs(p - left), abs(p - up), abs(p - upper_left)
                predictor = left if pa <= pb and pa <= pc else (up if pb <= pc else upper_left)
                line[x] = (line[x] + predictor) & 255
            elif kind != 0:
                raise SystemExit('%s: unknown filter' % path)
        rows.append(line)
        previous = line
    pixels = bytearray()
    for line in rows:
        pixels += line if depth == 8 else bytes(line[0::2])  # 16 bits: the high byte of each value
    return width, height, bytes(pixels)


def png_chunk(kind, body):
    return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body) & 0xffffffff)


def png_bytes(width, height, rgba):
    rows = b''.join(b'\0' + rgba[y * width * 4:(y + 1) * width * 4] for y in range(height))
    return (b'\x89PNG\r\n\x1a\n' + png_chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 6, 0, 0, 0)) +
            png_chunk(b'IDAT', zlib.compress(rows, 9)) + png_chunk(b'IEND', b''))


def bmp_bytes(width, height, rgba):
    """The image of an icon: a DIB with BGRA pixels, bottom row first, and an all-clear AND mask."""
    pixels = bytearray()
    for y in range(height - 1, -1, -1):
        row = rgba[y * width * 4:(y + 1) * width * 4]
        for x in range(width):
            r, g, b, a = row[x * 4:x * 4 + 4]
            pixels += bytes((b, g, r, a))
    mask = bytes(((width + 31) // 32 * 4) * height)
    header = struct.pack('<IiiHHIIiiII', 40, width, height * 2, 1, 32, 0, len(pixels) + len(mask), 0, 0, 0, 0)
    return header + bytes(pixels) + mask


def main():
    if len(sys.argv) < 3:
        raise SystemExit('usage: make_ico.py OUTPUT.ico icon.png...')
    images = []
    for path in sys.argv[2:]:
        width, height, rgba = read_png(path)
        if width != height or width > 256:
            raise SystemExit('%s: an icon is square and 256 pixels at most' % path)
        images.append((width, bmp_bytes(width, height, rgba) if width < 256 else png_bytes(width, height, rgba)))
    images.sort(key=lambda image: image[0])
    out = bytearray(struct.pack('<HHH', 0, 1, len(images)))
    offset = 6 + 16 * len(images)
    for size, body in images:
        out += struct.pack('<BBBBHHII', size & 255, size & 255, 0, 0, 1, 32, len(body), offset)
        offset += len(body)
    for _, body in images:
        out += body
    with open(sys.argv[1], 'wb') as f:
        f.write(out)


main()
