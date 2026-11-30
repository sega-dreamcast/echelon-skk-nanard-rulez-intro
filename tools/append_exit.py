"""Appends an exit program (for example GinExit) to nanard.bin.

    python append_exit.py nanard.bin GINEXIT.BIN nanard_disc.bin

Layout read by exit.c: "GINEXIT\\0", size (u32 LE), then the binary.
"""
import struct
import sys

PAYLOAD_MAX = 0x00700000


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    intro_path, exit_path, out_path = sys.argv[1:]
    with open(intro_path, 'rb') as f:
        intro = f.read()
    with open(exit_path, 'rb') as f:
        payload = f.read()
    if len(intro) % 4:
        sys.exit('%s: size %d is not a multiple of 4 (check dc.ld)' % (intro_path, len(intro)))
    if not 0 < len(payload) <= PAYLOAD_MAX:
        sys.exit('%s: size %d is out of range' % (exit_path, len(payload)))
    with open(out_path, 'wb') as f:
        f.write(intro + b'GINEXIT\0' + struct.pack('<I', len(payload)) + payload)
    print('%s: %d + 12 + %d bytes' % (out_path, len(intro), len(payload)))


if __name__ == '__main__':
    main()
