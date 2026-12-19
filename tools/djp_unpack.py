#!/usr/bin/env python3
"""Unpack djp (ML1050 / LZO 1.04) compressed DJGPP executables.

Layout observed in shipped AGS DOS engines:
    [0 .. stub)            go32stub v2.00T (DOS stub, typically 2048 bytes)
    [stub .. stub+248)     COFF header + optional header + section table of the
                           djp *loader* program
    loader .text           small decompressor
    loader .data           the LZO1X-compressed original image

The compressed blob is located through the loader's own .data section header
(rawptr/rawsize, relative to the COFF start).

Usage:
    djp_unpack.py probe <packed.exe> [expected.coff]
    djp_unpack.py unpack <packed.exe> <out.coff>
"""
import struct
import sys


def lzo1x_decompress(src, max_out=1 << 26):
    """Pure-python LZO1X decompressor (safe variant, byte-wise copies)."""
    ip = 0
    op = bytearray()
    n = len(src)

    def byte():
        nonlocal ip
        b = src[ip]
        ip += 1
        return b

    def copy_literals(count):
        nonlocal ip
        op.extend(src[ip:ip + count])
        ip += count

    def copy_match(m_pos, count):
        # m_pos is an absolute index into op (may overlap -> byte-wise copy)
        for _ in range(count):
            op.append(op[m_pos])
            m_pos += 1

    state_first = False
    if n and src[0] > 17:
        t = byte() - 17
        if t < 4:
            # literals then a match in match_next state
            copy_literals(t)
            t = byte()
            # fall into match handling with state "match_next"
            state_first = False
            # emulate goto match_next: copy t literals then read next t
            # (handled below by the generic loop)
            copy_literals(t)
            t = byte()
        else:
            copy_literals(t)
            state_first = True
    else:
        t = byte()

    while True:
        if len(op) > max_out:
            raise ValueError("output too large")
        if not state_first:
            if t >= 16:
                pass  # go to match
            else:
                if t == 0:
                    while ip < n and src[ip] == 0:
                        t += 255
                        ip += 1
                    t += 15 + byte()
                t += 3
                copy_literals(t)
                # first_literal_run
                t = byte()
                if t < 16:
                    m_pos = len(op) - (1 + 0x0800) - (t >> 2) - (byte() << 2)
                    if m_pos < 0:
                        raise ValueError("bad m_pos (first literal run)")
                    copy_match(m_pos, 3)
                    # match_done
                    t = src[ip - 2] & 3
                    if t == 0:
                        break
                    copy_literals(t)
                    t = byte()
                    continue
        state_first = False

        # match handling
        while True:
            if t >= 64:
                m_pos = len(op) - 1 - ((t >> 2) & 7) - (byte() << 3)
                t = (t >> 5) - 1
            elif t >= 32:
                t &= 31
                if t == 0:
                    while ip < n and src[ip] == 0:
                        t += 255
                        ip += 1
                    t += 31 + byte()
                m_pos = len(op) - 1 - ((src[ip] | (src[ip + 1] << 8)) >> 2)
                ip += 2
            elif t >= 16:
                m_pos = len(op) - ((t & 8) << 11)
                t &= 7
                if t == 0:
                    while ip < n and src[ip] == 0:
                        t += 255
                        ip += 1
                    t += 7 + byte()
                m_pos -= (src[ip] | (src[ip + 1] << 8)) >> 2
                ip += 2
                if m_pos == len(op):
                    return bytes(op), ip
                m_pos -= 0x4000
            else:
                m_pos = len(op) - 1 - (t >> 2) - (byte() << 2)
                if m_pos < 0:
                    raise ValueError("bad m_pos (short match)")
                copy_match(m_pos, 2)
                t = src[ip - 2] & 3
                if t == 0:
                    return bytes(op), ip
                copy_literals(t)
                t = byte()
                continue
            if m_pos < 0:
                raise ValueError("bad m_pos")
            copy_match(m_pos, t + 2)
            # match_done
            t = src[ip - 2] & 3
            if t == 0:
                return bytes(op), ip
            copy_literals(t)
            t = byte()
    return bytes(op), ip


def find_coff(data):
    """Return offset of the embedded COFF header (machine 0x014c, optsize 28)."""
    for off in range(0, min(len(data) - 64, 65536), 4):
        machine, nsect, _tds, _tsym, _nsym, optsz, flags = struct.unpack_from(
            "<HHIIIHH", data, off)
        if machine == 0x014C and 1 <= nsect <= 20 and optsz == 28 and flags & 0x0002:
            return off, nsect, optsz
    raise ValueError("no COFF header found")


def sections(data, coff_off, nsect, optsz):
    base = coff_off + 20 + optsz
    out = []
    for i in range(nsect):
        h = base + i * 40
        name = data[h:h + 8].rstrip(b"\0").decode("latin1")
        paddr, vaddr, rawsize, rawptr = struct.unpack_from("<IIII", data, h + 8)
        out.append(dict(name=name, paddr=paddr, vaddr=vaddr, rawsize=rawsize,
                        rawptr=rawptr, flags=struct.unpack_from("<I", data, h + 36)[0]))
    return out


def blob_location(data):
    coff_off, nsect, optsz = find_coff(data)
    secs = sections(data, coff_off, nsect, optsz)
    data_sec = next(s for s in secs if s["name"] == ".data")
    start = coff_off + data_sec["rawptr"]
    return coff_off, secs, start, data_sec["rawsize"]


def main():
    mode = sys.argv[1]
    packed = open(sys.argv[2], "rb").read()
    coff_off, secs, start, size = blob_location(packed)
    print("coff@0x%x  blob@0x%x size=%d" % (coff_off, start, size))
    for s in secs:
        print("  %-9s paddr=0x%-8x vaddr=0x%-8x rawsize=%-8d rawptr=0x%x"
              % (s["name"], s["paddr"], s["vaddr"], s["rawsize"], s["rawptr"]))

    if mode == "probe":
        expected = open(sys.argv[3], "rb").read() if len(sys.argv) > 3 else None
        for delta in range(0, 16):
            try:
                out, used = lzo1x_decompress(packed[start + delta:start + size])
            except Exception as exc:  # noqa: BLE001
                print("  +%2d: FAIL %s" % (delta, exc))
                continue
            msg = "  +%2d: out=%d used=%d" % (delta, len(out), used)
            if expected:
                if out == expected:
                    msg += "  *** EXACT MATCH ***"
                elif out[:64] == expected[:64]:
                    msg += "  head matches"
                else:
                    msg += "  differs (head %s)" % out[:8].hex()
            print(msg)
        return

    out_path = sys.argv[3]
    out, used = lzo1x_decompress(packed[start:start + size])
    with open(out_path, "wb") as fh:
        fh.write(out)
    print("wrote %s (%d bytes, consumed %d of %d)" % (out_path, len(out), used, size))


if __name__ == "__main__":
    main()
