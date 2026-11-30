"""Converts a ColoRIX SCI or PNG picture into a 320x200 8-bit height map for dc_bump().

    python gfx2bump.py INPUT.SCI|INPUT.PNG OUTPUT.RAW [--blur N] [--invert]
                       [--rows FIRST:END] [--preview OUT.PNG]

SCI layout: "RIX3", width (u16 LE), height (u16 LE), palette type, storage
type (10 bytes), then 256 RGB palette entries (6 bits per component), then
width*height 8-bit pixels.

PNG pictures are read with Pillow when it is installed, else with a minimal
decoder (8-bit grey, RGB, palette or RGBA, not interlaced). Pictures wider
than 320 pixels are first shrunk by an integer factor (box average): 640x480
becomes 320x240.

--rows FIRST:END keeps only those lines of the (shrunk) picture, to drop
bands that are not part of the motif (jibe-echelon2.png: the black strip is
lines 45-194 of the 320x240 picture, the purple bands and white rules around
it would bump as flat steps).

The picture is turned into greyscale luminance (0-255). Pictures that are
not 320x200 are centred on a 320x200 map (for 256x256: 32 columns on each
side, the middle 200 lines are kept; for 320x240: the middle 200 lines);
the margins are filled with the picture's own background level (median of
its border pixels), so the bump shows no edge there. --invert turns dark
shapes on a light background into raised ones. Then N passes of a 3x3 box
blur (default 1) smooth out the dithering.
"""
import argparse
import struct
import sys
import zlib

MAP_W, MAP_H = 320, 200
PNG_MAGIC = b'\x89PNG\r\n\x1a\n'


def luminance(r, g, b):
    return min(255, int(round(0.299 * r + 0.587 * g + 0.114 * b)))


def read_sci(path):
    with open(path, 'rb') as f:
        data = f.read()
    if data[:4] != b'RIX3':
        sys.exit('%s: not a ColoRIX SCI file' % path)
    width, height = struct.unpack_from('<HH', data, 4)
    pal = data[10:10 + 768]
    pixels = data[10 + 768:10 + 768 + width * height]
    if len(pixels) != width * height:
        sys.exit('%s: truncated pixel data' % path)
    lum = [luminance(*(c * 255 / 63 for c in pal[3 * i:3 * i + 3]))
           for i in range(256)]
    return width, height, [lum[p] for p in pixels]


def decode_png(data):
    """Minimal PNG decoder: returns width, height and a list of (r, g, b)."""
    if data[:8] != PNG_MAGIC:
        raise ValueError('not a PNG file')
    pos, idat, plte = 8, b'', b''
    width = height = depth = ctype = interlace = None
    while pos < len(data):
        length, kind = struct.unpack_from('>I4s', data, pos)
        chunk = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b'IHDR':
            width, height, depth, ctype, _, _, interlace = struct.unpack('>IIBBBBB', chunk)
        elif kind == b'PLTE':
            plte = chunk
        elif kind == b'IDAT':
            idat += chunk
        elif kind == b'IEND':
            break
    channels = {0: 1, 2: 3, 3: 1, 6: 4}.get(ctype)
    if depth != 8 or channels is None or interlace:
        raise ValueError('unsupported PNG (depth %s, colour type %s, interlace %s)'
                         % (depth, ctype, interlace))
    raw = zlib.decompress(idat)
    stride = width * channels
    prev = bytearray(stride)
    pixels = []
    for y in range(height):
        base = y * (stride + 1)
        ftype = raw[base]
        line = bytearray(raw[base + 1:base + 1 + stride])
        for i in range(stride):
            a = line[i - channels] if i >= channels else 0
            b = prev[i]
            c = prev[i - channels] if i >= channels else 0
            if ftype == 1:
                line[i] = (line[i] + a) & 0xff
            elif ftype == 2:
                line[i] = (line[i] + b) & 0xff
            elif ftype == 3:
                line[i] = (line[i] + (a + b) // 2) & 0xff
            elif ftype == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pred = a if pa <= pb and pa <= pc else (b if pb <= pc else c)
                line[i] = (line[i] + pred) & 0xff
        for x in range(width):
            px = line[x * channels:(x + 1) * channels]
            if ctype == 0:
                pixels.append((px[0], px[0], px[0]))
            elif ctype == 3:
                pixels.append(tuple(plte[3 * px[0]:3 * px[0] + 3]))
            else:
                pixels.append(tuple(px[:3]))
        prev = line
    return width, height, pixels


def read_png(path, use_pillow=True):
    image = None
    if use_pillow:
        try:
            from PIL import Image as image
        except ImportError:
            pass
    if image is not None:
        im = image.open(path).convert('RGB')
        width, height = im.size
        data = im.tobytes()
        rgb = [tuple(data[i:i + 3]) for i in range(0, len(data), 3)]
    else:
        with open(path, 'rb') as f:
            try:
                width, height, rgb = decode_png(f.read())
            except ValueError as e:
                sys.exit('%s: %s' % (path, e))
    return width, height, [luminance(*p) for p in rgb]


def shrink(width, height, grey):
    """Box average by an integer factor so that the width is at most 320."""
    factor = -(-width // MAP_W)
    if factor <= 1:
        return width, height, grey
    w, h = width // factor, height // factor
    out = []
    for y in range(h):
        for x in range(w):
            total = 0
            for dy in range(factor):
                row = (y * factor + dy) * width + x * factor
                total += sum(grey[row:row + factor])
            out.append(total // (factor * factor))
    return w, h, out


def read_picture(path, use_pillow=True):
    with open(path, 'rb') as f:
        magic = f.read(8)
    if magic == PNG_MAGIC:
        return shrink(*read_png(path, use_pillow))
    return read_sci(path)


def crop_rows(width, height, grey, rows):
    first, end = (int(v) for v in rows.split(':'))
    if not 0 <= first < end <= height:
        sys.exit('--rows %s: out of the picture (0:%d)' % (rows, height))
    return width, end - first, grey[first * width:end * width]


def border_level(width, height, grey):
    border = grey[:width] + grey[-width:]
    border += [grey[y * width] for y in range(height)]
    border += [grey[y * width + width - 1] for y in range(height)]
    return sorted(border)[len(border) // 2]


def fit(width, height, grey):
    out = [border_level(width, height, grey)] * (MAP_W * MAP_H)
    x0 = (MAP_W - width) // 2
    y0 = (MAP_H - height) // 2
    for y in range(MAP_H):
        sy = y - y0
        if not 0 <= sy < height:
            continue
        for x in range(MAP_W):
            sx = x - x0
            if 0 <= sx < width:
                out[y * MAP_W + x] = grey[sy * width + sx]
    return out


def blur(img):
    out = [0] * len(img)
    for y in range(MAP_H):
        for x in range(MAP_W):
            total = 0
            for dy in (-1, 0, 1):
                yy = min(MAP_H - 1, max(0, y + dy))
                for dx in (-1, 0, 1):
                    xx = min(MAP_W - 1, max(0, x + dx))
                    total += img[yy * MAP_W + xx]
            out[y * MAP_W + x] = total // 9
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('input')
    ap.add_argument('output')
    ap.add_argument('--blur', type=int, default=1)
    ap.add_argument('--invert', action='store_true')
    ap.add_argument('--rows', help='FIRST:END, lines of the picture to keep')
    ap.add_argument('--no-pillow', action='store_true',
                    help='decode PNG pictures with the built-in decoder')
    ap.add_argument('--preview')
    args = ap.parse_args()

    width, height, grey = read_picture(args.input, not args.no_pillow)
    if args.rows:
        width, height, grey = crop_rows(width, height, grey, args.rows)
    if args.invert:
        grey = [255 - v for v in grey]
    img = fit(width, height, grey)
    for _ in range(args.blur):
        img = blur(img)
    with open(args.output, 'wb') as f:
        f.write(bytes(img))
    if args.preview:
        from PIL import Image
        Image.frombytes('L', (MAP_W, MAP_H), bytes(img)).save(args.preview)
    print('%s: %dx%d -> %s (%d bytes, %d blur pass(es))'
          % (args.input, width, height, args.output, len(img), args.blur))


if __name__ == '__main__':
    main()
