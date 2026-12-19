#!/usr/bin/env python3
"""Parasite decompiler: hand a function's disassembly to a free external LLM
and get back a C transcription.

The LLM is a DRAFTER only. The judge is the compiler: whatever comes back must
still survive a DJGPP GCC 2.8.1 build and a normalized-instruction diff against
the original image. Nothing is trusted without that round trip.

Usage:
  parasite.py <coff> <start_hex> <end_hex> [--name NAME] [--out FILE]
  parasite.py --batch <coff> <json list of [name,start,end]>
"""
import argparse
import json
import os
import re
import subprocess
import sys
import time
import urllib.request

KEY = os.environ.get('GEMINI_API_KEY', '')
BASE = 'https://generativelanguage.googleapis.com/v1beta/models'
MODEL = os.environ.get('PARASITE_MODEL', 'gemini-3.5-flash-lite')

CONTEXT = """Target: AGS (Adventure Game Studio) 2.06 DOS engine, compiled with DJGPP GCC 2.8.1
(-O2, cdecl, 32-bit). This is a MATCHING decompilation: the C you write must
compile to the SAME instructions.

Known globals in this image:
  play  = struct GameState at absolute 0xc24e8
  game  = struct GameStruct at absolute 0xb67d0
  game.options[] at 0xb67ee (char array)
  thisroom.num_bscenes at 0xb67b4
  quit() at 0xd4ac -- the pattern "push <addr>; call 0xd4ac" is quit("<string>")
  set_mouse_cursor at 0x94c4, set_default_cursor at 0x955c
  do_main_cycle at 0x18c7c, main_loop_until at 0x8c30
  my_fade_in at 0x7700, FadeOut at 0x76e8, set_pallete_range at 0x40cf4

GameState (play) layout:
  +0x00 score, +0x04 usedmode, +0x08 disabled_user_interface,
  +0x0C gscript_timer, +0x10 debug_mode, +0x14 globalvars[50],
  +0xDC messagetime, +0xE0 usedinv, +0xE4 inv_top, +0xE8 inv_numdisp,
  +0xEC inv_numorder, +0xF0 inv_numinline, +0xF4 text_speed,
  +0xF8 bg_frame, +0xFC bg_anim_delay, +0x100 wait_counter,
  +0x104 no_fade, +0x108 bg_frame_locked, +0x10C globalscriptvars[100],
  +0x29C inv_order[100] (short)
  MAXGSVALUES = 100

CRITICAL AGS IDIOMS - these affect the generated instructions:
1. Combined conditions use BITWISE OR, not logical OR:
     if ((index < 0) | (index >= MAXGSVALUES)) quit("...");
   The original source really writes |, and GCC 2.8.1 turns that into
   setcc/setcc/or, which a || would NOT reproduce.
2. AGS argument order is cdecl: arguments are pushed right to left.
3. "push <imm>; call 0xd4ac" is quit("<the string at that address>"). The
   strings are given to you below - use them VERBATIM, character for character.
4. Signed division by a power of two uses the gcc sign-fixup idiom; write plain
   C division and let the compiler do it.

Rules:
- Output ONLY the C function, inside a single fenced block.
- Use the 2.05/AGS naming style (snake_case, terse, 2-space indent).
- Reproduce the exact control flow and the exact comparison operators implied
  by the assembly. Do not "improve" or simplify the logic.
- Do not invent helper functions that the assembly does not call.
- No commentary before or after the block.
"""


def sections(coff):
    out = subprocess.run(['objdump', '-h', coff],
                         capture_output=True, text=True).stdout
    secs = {}
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 7 and p[0].isdigit():
            secs[p[1]] = (int(p[2], 16), int(p[3], 16), int(p[5], 16))
    return secs


def cstr_at(data, secs, vma):
    for name, (size, svma, off) in secs.items():
        if svma <= vma < svma + size:
            i = off + (vma - svma)
            if i < 0 or i >= len(data):
                return None
            j = data.find(b'\x00', i)
            if j < 0 or j - i > 200:
                return None
            raw = data[i:j]
            if len(raw) >= 2 and all(32 <= c < 127 for c in raw):
                return raw.decode('latin-1')
    return None


def disasm(coff, start, end):
    out = subprocess.run(
        ['objdump', '-d', '--no-show-raw-insn', '--disassembler-options=intel',
         '--start-address=0x%x' % start, '--stop-address=0x%x' % end, coff],
        capture_output=True, text=True).stdout
    lines = [l for l in out.splitlines() if re.match(r'^\s*[0-9a-f]+:', l)]
    return '\n'.join(lines)


def referenced_strings(coff, asm):
    data = open(coff, 'rb').read()
    secs = sections(coff)
    found = {}
    for m in re.finditer(r'push\s+0x([0-9a-f]+)', asm):
        vma = int(m.group(1), 16)
        s = cstr_at(data, secs, vma)
        if s:
            found[vma] = s
    return found


def call_model(prompt, model):
    url = '%s/%s:generateContent?key=%s' % (BASE, model, KEY)
    payload = {
        'contents': [{'parts': [{'text': prompt}]}],
        'generationConfig': {'temperature': 0.1, 'maxOutputTokens': 4096},
    }
    req = urllib.request.Request(
        url, data=json.dumps(payload).encode(),
        headers={'Content-Type': 'application/json'})
    t0 = time.time()
    for attempt in range(3):
        try:
            with urllib.request.urlopen(req, timeout=120) as r:
                body = json.loads(r.read().decode('utf-8', 'replace'))
            parts = body['candidates'][0]['content']['parts']
            return ''.join(p.get('text', '') for p in parts), time.time() - t0, 200
        except Exception as e:
            code = getattr(e, 'code', -1)
            if code in (503, 429) and attempt < 2:
                time.sleep(2 + attempt * 3)
                continue
            detail = ''
            if hasattr(e, 'read'):
                try:
                    detail = e.read().decode('utf-8', 'replace')[:400]
                except Exception:
                    pass
            return detail or str(e), time.time() - t0, code
    return 'exhausted', time.time() - t0, -1


def extract_code(text):
    m = re.search(r'```(?:c|cpp)?\n(.*?)```', text, re.S)
    if m:
        return m.group(1).strip()
    return text.strip()


def draft(coff, name, start, end, model):
    asm = disasm(coff, start, end)
    strs = referenced_strings(coff, asm)
    sblock = ''
    if strs:
        sblock = '\nString literals referenced by this function (use verbatim):\n'
        for vma in sorted(strs):
            sblock += '  0x%x -> %r\n' % (vma, strs[vma])
    prompt = (CONTEXT + '\nFunction name: ' + name + sblock +
              '\n\nDisassembly (intel syntax):\n' + asm + '\n')
    text, dt, code = call_model(prompt, model)
    if code != 200:
        return None, dt, code, strs
    return extract_code(text), dt, code, strs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('coff')
    ap.add_argument('start', nargs='?')
    ap.add_argument('end', nargs='?')
    ap.add_argument('--name', default='target')
    ap.add_argument('--out')
    ap.add_argument('--model', default=MODEL)
    ap.add_argument('--batch')
    a = ap.parse_args()

    if not KEY:
        raise SystemExit('GEMINI_API_KEY not set')

    if a.batch:
        jobs = json.load(open(a.batch))
        t0 = time.time()
        ok = 0
        for name, s, e in jobs:
            c, dt, code, strs = draft(a.coff, name, int(s, 16), int(e, 16), a.model)
            status = 'OK ' if code == 200 and c else 'ERR'
            if status == 'OK ':
                ok += 1
            print('%-28s %s http=%s t=%.2fs strings=%d'
                  % (name, status, code, dt, len(strs)))
        el = time.time() - t0
        print('\nbatch: %d/%d ok in %.1fs = %.1f bodies/min'
              % (ok, len(jobs), el, ok * 60.0 / max(el, 0.001)))
        return

    c, dt, code, strs = draft(a.coff, a.name, int(a.start, 16), int(a.end, 16),
                              a.model)
    print('model=%s http=%s t=%.2fs strings=%d' % (a.model, code, dt, len(strs)))
    for vma in sorted(strs):
        print('  string 0x%x = %r' % (vma, strs[vma]))
    if c is None:
        return
    print('--- C ---')
    print(c)
    if a.out:
        open(a.out, 'w').write(c + '\n')


if __name__ == '__main__':
    main()
