#!/usr/bin/env python3
"""Extract the embedded COFF image from a plain (unpacked) DJGPP executable."""
import os
import struct
import sys


def find_coff(data):
    for off in range(0, min(len(data) - 64, 1 << 16), 4):
        machine, nsect, _t, _s, _n, optsz, flags = struct.unpack_from("<HHIIIHH", data, off)
        if machine == 0x014C and 1 <= nsect <= 20 and optsz == 28 and (flags & 0x0002):
            return off
    return None


def main():
    src, dst = sys.argv[1], sys.argv[2]
    data = open(src, "rb").read()
    off = find_coff(data)
    if off is None:
        raise SystemExit("no COFF header in %s" % src)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    with open(dst, "wb") as fh:
        fh.write(data[off:])
    print("%s -> %s (coff at 0x%x, %d bytes)" % (os.path.basename(src), dst, off, len(data) - off))


if __name__ == "__main__":
    main()
