#!/usr/bin/env python3
"""Faithful pure-python LZO1X decompressor (lzo1x_decompress semantics)."""


def lzo1x_decompress(src, max_out=1 << 27):
    src = bytes(src)
    n = len(src)
    ip = 0
    op = bytearray()

    def rd():
        nonlocal ip
        if ip >= n:
            raise ValueError("input overrun")
        b = src[ip]
        ip += 1
        return b

    def peek():
        return src[ip] if ip < n else 0

    def copy_lits(count):
        nonlocal ip
        if ip + count > n:
            raise ValueError("literal overrun")
        op.extend(src[ip:ip + count])
        ip += count

    def copy_match(m_pos, count):
        if m_pos < 0:
            raise ValueError("bad match position %d" % m_pos)
        for _ in range(count):
            op.append(op[m_pos])
            m_pos += 1
        if len(op) > max_out:
            raise ValueError("output too large")

    def u16():
        nonlocal ip
        v = src[ip] | (src[ip + 1] << 8)
        ip += 2
        return v

    state = "top"
    t = 0

    if n and src[0] > 17:
        t = src[0] - 17
        ip = 1
        if t < 4:
            copy_lits(t)
            t = rd()
            state = "match"
        else:
            copy_lits(t)
            state = "first_literal_run"

    while True:
        if state == "top":
            t = rd()
            if t >= 16:
                state = "match"
            else:
                if t == 0:
                    while peek() == 0:
                        t += 255
                        ip += 1
                    t += 15 + rd()
                copy_lits(t + 3)
                state = "first_literal_run"

        if state == "first_literal_run":
            t = rd()
            if t >= 16:
                state = "match"
            else:
                m_pos = len(op) - (1 + 0x0800) - (t >> 2) - (rd() << 2)
                copy_match(m_pos, 3)
                state = "match_done"

        if state == "match":
            if t >= 64:
                m_pos = len(op) - 1 - ((t >> 2) & 7) - (rd() << 3)
                t = (t >> 5) - 1
                copy_match(m_pos, t + 2)
                state = "match_done"
            elif t >= 32:
                t &= 31
                if t == 0:
                    while peek() == 0:
                        t += 255
                        ip += 1
                    t += 31 + rd()
                m_pos = len(op) - 1 - (u16() >> 2)
                copy_match(m_pos, t + 2)
                state = "match_done"
            elif t >= 16:
                m_pos = len(op) - ((t & 8) << 11)
                t &= 7
                if t == 0:
                    while peek() == 0:
                        t += 255
                        ip += 1
                    t += 7 + rd()
                m_pos -= u16() >> 2
                if m_pos == len(op):
                    return bytes(op), ip
                m_pos -= 0x4000
                copy_match(m_pos, t + 2)
                state = "match_done"
            else:
                m_pos = len(op) - 1 - (t >> 2) - (rd() << 2)
                copy_match(m_pos, 2)
                state = "match_done"

        if state == "match_done":
            t = src[ip - 2] & 3
            if t == 0:
                state = "top"
            else:
                copy_lits(t)
                t = rd()
                state = "match"
