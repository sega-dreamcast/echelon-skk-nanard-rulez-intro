"""Converts a ColoRIX SCI picture into raw RGB565 pixels (little endian).

    python sci2rgb565.py INPUT.SCI OUTPUT.RAW [--preview OUT.PNG]

SCI layout: "RIX3", width (u16 LE), height (u16 LE), palette type, storage
type (10 bytes), then 256 RGB palette entries (6 bits per component), then
width*height 8-bit pixels. The picture keeps its own palette; the output is
width*height*2 bytes, ready to copy to a 16-bit frame buffer.
"""
import argparse
import struct
import sys


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('input')
    ap.add_argument('output')
    ap.add_argument('--preview')
    args = ap.parse_args()

    with open(args.input, 'rb') as f:
        data = f.read()
    if data[:4] != b'RIX3':
        sys.exit('%s: not a ColoRIX SCI file' % args.input)
    width, height = struct.unpack_from('<HH', data, 4)
    pal = data[10:10 + 768]
    pixels = data[10 + 768:10 + 768 + width * height]
    if len(pixels) != width * height:
        sys.exit('%s: truncated pixel data' % args.input)

    # 6-bit palette components to RGB565: red and blue drop their low bit
    rgb565 = [((pal[3 * i] >> 1) << 11) | (pal[3 * i + 1] << 5) | (pal[3 * i + 2] >> 1)
              for i in range(256)]
    out = b''.join(struct.pack('<H', rgb565[p]) for p in pixels)
    with open(args.output, 'wb') as f:
        f.write(out)
    if args.preview:
        from PIL import Image
        rgb = bytes(c * 255 // 63 for p in pixels for c in pal[3 * p:3 * p + 3])
        Image.frombytes('RGB', (width, height), rgb).save(args.preview)
    print('%s: %dx%d -> %s (%d bytes)' % (args.input, width, height, args.output, len(out)))


if __name__ == '__main__':
    main()
