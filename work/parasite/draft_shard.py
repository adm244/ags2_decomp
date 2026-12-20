#!/usr/bin/env python3
"""draft_shard.py - draft ONE shard of the 2.06 function list.

This is the DRAFTER of the parasite. It never writes into src/: a draft is a
suggestion and only the compile+diff gate decides (STRATEGY.md section 1).

The prompt contract (the same one the other session uses):
  * the disassembly of the function, with the RESOLVED callee names;
  * the data-symbol map (play+offset -> the field of GameState);
  * the source of the same function in the previous version (ags205/src), for
    the NAMES and the STRUCTURE;
  * the AGS idioms of the peer (bitwise OR in combined conditions, cdecl,
    quit("literal"));
  * "never invent an identifier": an identifier that is not in the vocabulary
    below is an error in the draft, not a name to guess.

usage:
  python3 work/parasite/draft_shard.py --shard s04
  python3 work/parasite/draft_shard.py --shard s04 --lanes groq,nvidia

The keys come from the common pool (/workspace/.pool/credentials.json, made by
tools/ws_credentials.sh) or from the environment. No value is ever printed.
"""
import argparse
import json
import os
import queue
import re
import subprocess
import sys
import threading
import time
import urllib.error
import urllib.request

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# THE VERSIONS. The 2.06 sweep measured 281 of 297 engine functions matching
# EXACTLY (94.6%): the mass is in 2.07, 2.20 and 2.50, which are at ZERO
# instruction-matched functions. play = gs_globals - 0x14 (the export
# 'gs_globals' is the address of GameState.globalvars[0]).
VERSIONS = {
    '2.06': {'image': 'ags206/orig/ac.coff', 'symbols': 'ags206/orig/ac_symbols_resolved.txt',
             'externals': 'ags206/orig/externals_report.json', 'prev_src': 'ags205/src',
             'play': 0xc24e8, 'game': 0xb67d0},
    '2.07': {'image': 'ags207/orig/ac.coff', 'symbols': 'ags207/orig/ac_symbols.txt', 'report': 'ags207/orig/ac_symbols_report.json',
             'externals': 'work/parasite/2.07/externals_report.json', 'prev_src': 'ags206/src',
             'play': 0xcbc7c, 'game': None},
    '2.20': {'image': 'ags220/orig/ac.coff', 'symbols': 'ags220/orig/ac_symbols.txt', 'report': 'ags220/orig/ac_symbols_report.json',
             'externals': 'work/parasite/2.20/externals_report.json', 'prev_src': 'ags207/src',
             'play': 0xc52ac, 'game': None},
    '2.50': {'image': 'ags250/orig/ac.coff', 'symbols': 'ags250/orig/ac_symbols.txt', 'report': 'ags250/orig/ac_symbols_report.json',
             'externals': 'work/parasite/2.50/externals_report.json', 'prev_src': 'ags220/src',
             'play': 0x18d820, 'game': None},
    # THE FIVE VERSIONS MEASURED BY THE PEER (pre250 bd5e633: the sweeps of
    # 2.10/2.11/2.12 scaffolded from 2.07 and of 2.21/2.22 from 2.20):
    # 2.10 256/309, 2.11 256/309, 2.12 249/307, 2.21 188/330, 2.22 176/329
    # engine functions matched. MEASURED HERE: play = the export gs_globals
    # (the address of GameState.globalvars[0]) - 0x14, the rule the existing
    # versions use (2.07 0xcbc7c, 2.20 0xc52ac and 2.50 0x18d820 all equal
    # their gs_globals - 0x14). The externals report does not exist for these
    # versions yet; the drafter tolerates it and the unresolved calls are
    # MEASURED at 19-28% of the targets (work/parasite/externals_impact_new.json).
    '2.10': {'image': 'ags210/orig/ac.coff', 'symbols': 'ags210/orig/ac_symbols.txt', 'report': 'ags210/orig/ac_symbols_report.json',
             'externals': 'work/parasite/2.10/externals_report.json', 'prev_src': 'ags207/src',
             'play': 0xcf0a4, 'game': None},
    '2.11': {'image': 'ags211/orig/ac.coff', 'symbols': 'ags211/orig/ac_symbols.txt', 'report': 'ags211/orig/ac_symbols_report.json',
             'externals': 'work/parasite/2.11/externals_report.json', 'prev_src': 'ags210/src',
             'play': 0xcf0a4, 'game': None},
    '2.12': {'image': 'ags212/orig/ac.coff', 'symbols': 'ags212/orig/ac_symbols.txt', 'report': 'ags212/orig/ac_symbols_report.json',
             'externals': 'work/parasite/2.12/externals_report.json', 'prev_src': 'ags211/src',
             'play': 0xcf8a4, 'game': None},
    '2.21': {'image': 'ags221/orig/ac.coff', 'symbols': 'ags221/orig/ac_symbols.txt', 'report': 'ags221/orig/ac_symbols_report.json',
             'externals': 'work/parasite/2.21/externals_report.json', 'prev_src': 'ags220/src',
             'play': 0xc30fc, 'game': None},
    '2.22': {'image': 'ags222/orig/ac.coff', 'symbols': 'ags222/orig/ac_symbols.txt', 'report': 'ags222/orig/ac_symbols_report.json',
             'externals': 'work/parasite/2.22/externals_report.json', 'prev_src': 'ags221/src',
             'play': 0xc9d50, 'game': None},
}

# the order of the versions (the lane rotation is computed from it)
VERSION_ORDER = ['2.06', '2.07', '2.10', '2.11', '2.12', '2.20', '2.21', '2.22', '2.50']

VERSION = '2.06'
IMAGE = ''
SYMBOLS = ''
EXTERNALS = ''
PREV_SRC = ''
PLAY_BASE = 0
GAME_BASE = None
REPORT = ''
UNRESOLVED_NAMES = set()
POOL = os.environ.get('WS_POOL_JSON', '/workspace/.pool/credentials.json')

# the lanes, the model ids and the minimum interval between two calls.
# MEASURED RPM (the free tiers): cohere 20 calls/min, gemini 15 RPM, groq 30 RPM,
# nvidia 40 RPM. The interval below is the per-LANE interval; --lane-share
# multiplies it by the number of runners that share the key, so the aggregate
# rate stays inside the limit. MEASURED: the old cohere 1.2 s (50/min) was
# above its own 20/min and every call answered 429.
LANES = {
    # MEASURED 2026-12-20: groq's limit is 8000 tokens per MINUTE and the
    # prompt of a real target is 4570 tokens, so the completion budget has to
    # be 2048 (a request of 6618 tokens) or the lane answers 413/429.
    # 'reasoning_effort': 'none' is NOT accepted by groq (400: it wants low,
    # medium or high); 'low' is the smallest it accepts (not measured: the
    # TPM window was saturated when it was tried).
    'groq':    {'url': 'https://api.groq.com/openai/v1/chat/completions', 'model': 'openai/gpt-oss-120b',
                'hdr': 'Bearer', 'key': 'MEGADAEMON_LLM_GROQ', 'min_interval': 2.0,
                'max_tokens': 2048, 'extra': {'reasoning_effort': 'low'}},
    # MEASURED 2026-12-20: without 'reasoning_effort': 'none' this model
    # spends the whole completion budget on reasoning and returns NO content
    # (34.9 s wasted per attempt). With it: 33.4 s and a 11740-char draft.
    'nvidia':  {'url': 'https://integrate.api.nvidia.com/v1/chat/completions', 'model': 'nvidia/nemotron-3.5-lightning-30b-a3b',
                'hdr': 'Bearer', 'key': 'MEGADAEMON_LLM_NVIDIA', 'min_interval': 1.5,
                'max_tokens': 4096, 'extra': {'reasoning_effort': 'none'}},
    'cohere':  {'url': 'https://api.cohere.com/v2/chat', 'model': 'command-a-03-2025',
                'hdr': 'Bearer', 'key': 'MEGADAEMON_LLM_COHERE', 'min_interval': 3.0},
    'gemini':  {'url': 'https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent',
                'model': 'gemini-3.1-flash-lite', 'hdr': 'x-goog-api-key', 'key': 'MEGADAEMON_LLM_GEMINI',
                'min_interval': 4.0},
    # MEASURED 2026-12-20 (research/free_lanes.md): the lanes below answered HTTP 200
    # with generated text. cohere is kept for the monthly reset but is out of the
    # default list (its 1,000 calls/month Trial cap is spent).
    # MEASURED 2026-12-20: cerebras serves only REASONING models and, with
    # the real prompt, they spent the WHOLE completion budget on reasoning
    # (4096/4096, 8192/8192 and 16384/16384 reasoning tokens) and returned NO
    # content: the lane produced ZERO drafts. With 'reasoning_effort': 'none'
    # the same model returns the C in 0.5 s (1379 chars, reasoning 0).
    'cerebras': {'url': 'https://api.cerebras.ai/v1/chat/completions', 'model': 'qwen-3.8-27b',
                 'hdr': 'Bearer', 'key': 'MEGADAEMON_LLM_CEREBRAS', 'min_interval': 0.7,
                 'extra': {'reasoning_effort': 'none'}},
    'openrouter': {'url': 'https://openrouter.ai/api/v1/chat/completions',
                   'model': 'nvidia/nemotron-3.5-lightning:free',
                   'hdr': 'Bearer', 'key': 'OPENROUTER_API_KEY', 'min_interval': 3.0},
    'minimax': {'url': 'https://api.minimax.io/v1/chat/completions', 'model': 'MiniMax-M3.1-Flash',
                'hdr': 'Bearer', 'key': 'MEGADAEMON_LLM_MINIMAX', 'min_interval': 2.0},
    'zai':     {'url': 'https://api.z.ai/api/paas/v4/chat/completions', 'model': 'glm-4.7-flash',
                'hdr': 'Bearer', 'key': 'MEGADAEMON_LLM_ZAI', 'min_interval': 5.0},
    # keyless: 1 reply every 45 s per network, so it is a last-resort lane
    # MEASURED 2026-12-20: the alias 'openai-fast' resolves to
    # 'openai/gpt-6-luna:classic', which does not exist (HTTP 400). The alias
    # 'openai' answers in 0.4 s.
    'pollinations': {'url': 'https://text.pollinations.ai/openai', 'model': 'openai',
                     'hdr': '', 'key': '', 'keyless': True, 'min_interval': 46.0},
}

# ---- the quota state -------------------------------------------------------
# A 429 is not a failure of the TARGET, it is a failure of the LANE. The lane
# goes into a cooldown (the measured reason is kept) and the drafter moves on
# to the next lane; if every lane is cooling down it waits for the first one to
# thaw. MEASURED 2026-12-19: without this, 5 of 24 targets died on a 429 while
# 19 landed.
COOLDOWN = {}
COOLDOWN_LOCK = threading.Lock()
LANE_LOCKS = {}
LANE_LAST = {}
SHARE = 1  # how many runners share each lane (the interval is multiplied)


def quota_reason(detail):
    d = (detail or '').lower()
    if 'tokens per day' in d or 'tpd' in d:
        return 3600, 'the daily token quota'
    if 'per month' in d or 'monthly' in d:
        return 3600, 'the monthly quota'
    if 'per day' in d or 'rpd' in d:
        return 3600, 'the daily quota'
    if 'calls / minute' in d or 'calls per minute' in d or 'per minute' in d:
        return 65, 'the per-minute rate limit'
    if 'quota' in d:
        return 3600, 'the plan quota'
    if 'usage limit' in d or 'token plan' in d or 'plan usage' in d:
        return 3600, 'the plan usage limit'
    if 'add 10 credits' in d:
        return 86400, 'the daily free limit of the provider (it needs credits)'
    return 60, 'a rate limit'


def note_quota(lane, detail):
    secs, why = quota_reason(detail)
    until = time.time() + secs
    with COOLDOWN_LOCK:
        prev = COOLDOWN.get(lane)
        if not prev or prev[0] < until:
            COOLDOWN[lane] = (until, why)
    return until, why


def cooling(lane):
    with COOLDOWN_LOCK:
        c = COOLDOWN.get(lane)
    if not c:
        return 0.0, ''
    return max(0.0, c[0] - time.time()), c[1]


def lane_wait(lane):
    """the global per-lane rate limit: ANY thread that calls this lane waits."""
    # MEASURED 2026-12-20: EVERY runner uses EVERY lane (one thread per
    # lane), so the share of the runners multiplies the interval of a KEYED
    # lane: with N runners the aggregate rate to a lane is
    # N / (interval * SHARE) and it stays inside the lane's own limit only
    # when SHARE >= N. A KEYLESS lane (pollinations) is limited per NETWORK
    # (every runner has its own IP), so it is NOT multiplied.
    factor = 1 if LANES[lane].get('keyless') else max(1, SHARE)
    gap = LANES[lane]['min_interval'] * factor
    with COOLDOWN_LOCK:
        lock = LANE_LOCKS.setdefault(lane, threading.Lock())
    with lock:
        last = LANE_LAST.get(lane, 0.0)
        nap = last + gap - time.time()
        if nap > 0:
            time.sleep(nap)
        LANE_LAST[lane] = time.time()


# the GameState layout (the data-symbol map): play+offset -> field
PLAY_FIELDS = {
    0x00: 'score', 0x04: 'usedmode', 0x08: 'disabled_user_interface',
    0x0C: 'gscript_timer', 0x10: 'debug_mode', 0x14: 'globalvars[50]',
    0xDC: 'messagetime', 0xE0: 'usedinv', 0xE4: 'inv_top', 0xE8: 'inv_numdisp',
    0xEC: 'inv_numorder', 0xF0: 'inv_numinline', 0xF4: 'text_speed',
    0xF8: 'bg_frame', 0xFC: 'bg_anim_delay', 0x100: 'wait_counter',
    0x104: 'no_fade', 0x108: 'bg_frame_locked', 0x10C: 'globalscriptvars[100]',
}
PLAY_BASE = 0xc24e8
GAME_BASE = 0xb67d0

CONTEXT = """Target: AGS (Adventure Game Studio) 2.06 DOS engine, compiled with DJGPP GCC 2.8.1
(-O2, cdecl, 32-bit, C++98). This is a MATCHING decompilation: the C you write must
compile to the SAME instructions.

Known globals in this image:
  play  = struct GameState at absolute 0xc24e8
  game  = struct GameSetupStruct at absolute 0xb67d0
  game.options[] at 0xb67ee (char array)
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
- Use the AGS naming style (snake_case, terse, 2-space indent).
- Reproduce the exact control flow and the exact comparison operators implied
  by the assembly. Do not "improve" or simplify the logic.
- Do not invent helper functions that the assembly does not call.
- NEVER INVENT AN IDENTIFIER: every name you use must be one of
    * the name of this function,
    * one of the RESOLVED CALLEES listed below,
    * one of the DATA SYMBOLS listed below (play.xxx, game.xxx, or a global),
    * a local variable you declare yourself,
    * a C library function (fread, fwrite, memcpy, memset, strlen, malloc,
      free, printf, sprintf, strcpy, strcmp, ...).
  If a call target was NOT resolved, do not guess its name: write
  "/* unresolved external at 0xNNNN */" as the call.
- Target C++98 as accepted by GCC 2.8.1: no nullptr, no auto, no range-for,
  no std::string, no long long, no >> in template args.
- No commentary before or after the block.
"""

UA = 'Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/124.0.0.0 Safari/537.36'

KEYWORDS = set("""auto break case char const continue default do double else enum extern float for goto if inline
int long register return short signed sizeof static struct switch typedef union unsigned void volatile while
class namespace template public private protected virtual new delete this bool true false operator
unsigned char signed char unsigned short unsigned long size_t FILE NULL""".split())

LIBC = set("""fread fwrite fopen fclose fseek ftell fprintf printf sprintf snprintf fgets fputs fputc
memcpy memmove memset memcmp strlen strcpy strncpy strcat strcmp strncmp strchr strrchr strstr atoi atol
malloc calloc realloc free exit abort rand srand time clock getenv system
memset strlen malloc free printf sprintf fprintf memcpy strcpy strcmp abs labs atoi atol
puts putchar getchar fgets fgetc ungetc
""".split())


def select_version(name):
    global VERSION, IMAGE, SYMBOLS, EXTERNALS, PREV_SRC, PLAY_BASE, GAME_BASE, REPORT, UNRESOLVED_NAMES
    if name not in VERSIONS:
        raise SystemExit('unknown version: ' + name)
    v = VERSIONS[name]
    VERSION = name
    IMAGE = os.path.join(REPO, v['image'])
    SYMBOLS = os.path.join(REPO, v['symbols'])
    EXTERNALS = os.path.join(REPO, v['externals'])
    PREV_SRC = os.path.join(REPO, v['prev_src'])
    PLAY_BASE = v['play']
    GAME_BASE = v['game']
    global SYMS, EXT_TARGETS, SECTIONS, IMAGE_BYTES
    SYMS = load_symbols()
    EXT_TARGETS = {}
    try:
        if not os.path.exists(EXTERNALS):
            raise IOError('no externals report for this version yet')
        with open(EXTERNALS) as fh:
            rep = json.load(fh)
        for t in rep.get('targets', []):
            if t.get('resolved_name'):
                EXT_TARGETS[int(t['target'])] = (t['resolved_name'], t.get('confidence'))
    except Exception:
        pass
    SECTIONS = sections(IMAGE)
    IMAGE_BYTES = open(IMAGE, 'rb').read()
    UNRESOLVED_NAMES = set()
    try:
        with open(os.path.join(REPO, v.get('report', ''))) as fh:
            rep2 = json.load(fh)
        for u in rep2.get('unresolved', []):
            for nm in u.get('names', []):
                UNRESOLVED_NAMES.add(nm)
    except Exception:
        pass


def load_pool():
    try:
        with open(POOL) as fh:
            pool = json.load(fh)
    except Exception:
        pool = {}
    for name in list(pool.keys()):
        if name.startswith('MEGADAEMON_LLM_'):
            pool.setdefault(name.replace('MEGADAEMON_LLM_', '') + '_API_KEY', pool[name])
    return pool


POOL_VALUES = load_pool()


def key_of(lane):
    var = LANES[lane]['key']
    if var in os.environ and os.environ[var]:
        return os.environ[var]
    return POOL_VALUES.get(var, '')


def load_symbols():
    syms = {}
    with open(SYMBOLS) as fh:
        for line in fh:
            p = line.strip().split(';')
            if len(p) == 3:
                try:
                    syms[int(p[1])] = (p[0], int(p[2]))
                except ValueError:
                    pass
    return syms


SYMS = {}
EXT_TARGETS = {}


def sections(coff):
    out = subprocess.run(['objdump', '-h', coff], capture_output=True, text=True).stdout
    secs = {}
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 7 and p[0].isdigit():
            secs[p[1]] = (int(p[2], 16), int(p[3], 16), int(p[5], 16))
    return secs


SECTIONS = {}
IMAGE_BYTES = b''


def cstr_at(vma):
    for name, (size, svma, off) in SECTIONS.items():
        if svma <= vma < svma + size:
            i = off + (vma - svma)
            if i < 0 or i >= len(IMAGE_BYTES):
                return None
            j = IMAGE_BYTES.find(b'\x00', i)
            if j < 0 or j - i > 200:
                return None
            raw = IMAGE_BYTES[i:j]
            if len(raw) >= 2 and all(32 <= c < 127 for c in raw):
                return raw.decode('latin-1')
    return None


def disasm(start, end):
    out = subprocess.run(
        ['objdump', '-d', '--no-show-raw-insn', '--disassembler-options=intel',
         '--start-address=0x%x' % start, '--stop-address=0x%x' % end, IMAGE],
        capture_output=True, text=True).stdout
    lines = [l for l in out.splitlines() if re.match(r'^\s*[0-9a-f]+:', l)]
    return lines


def annotate(lines):
    """the disassembly with the resolved callee names and the data symbols"""
    out = []
    callees = []
    datasyms = []
    for l in lines:
        m = re.search(r'\bcall\s+0x([0-9a-f]+)', l)
        if m:
            tgt = int(m.group(1), 16)
            if tgt in SYMS:
                nm = SYMS[tgt][0]
                callees.append(nm)
            elif tgt in EXT_TARGETS:
                nm = EXT_TARGETS[tgt][0]
                callees.append(nm)
            else:
                nm = None
                callees.append('unresolved@0x%x' % tgt)
            l = l.rstrip() + ('        ;; -> ' + nm if nm else '        ;; -> UNRESOLVED external at 0x%x' % tgt)
        for dm in re.finditer(r'0x([0-9a-f]{4,})', l.split(';;')[0]):
            a = int(dm.group(1), 16)
            if a >= PLAY_BASE and a < PLAY_BASE + 0x600:
                off = a - PLAY_BASE
                if off in PLAY_FIELDS:
                    sym = 'play.%s' % PLAY_FIELDS[off]
                    datasyms.append(sym)
                    l = l.rstrip() + '   ;; data %s' % sym
                    break
        out.append(l)
    return out, callees, datasyms


def prev_source(name):
    """the same function in the previous version, for the NAMES and the shape"""
    for fn in sorted(os.listdir(PREV_SRC)):
        if not fn.endswith(('.cpp', '.h')):
            continue
        try:
            text = open(os.path.join(PREV_SRC, fn), encoding='utf-8', errors='replace').read()
        except Exception:
            continue
        m = re.search(r'^[A-Za-z_][\w \*&:<>]*?\b' + re.escape(name) + r'\s*\(', text, re.M)
        if not m:
            continue
        start = text.find('{', m.end())
        if start < 0:
            continue
        depth = 0
        for i in range(start, len(text)):
            if text[i] == '{':
                depth += 1
            elif text[i] == '}':
                depth -= 1
                if depth == 0:
                    return '// %s (2.05)\n%s' % (fn, text[m.start():i + 1])
    return None


def build_prompt(fn, start, end, lines, callees, datasyms, prev):
    ctx = CONTEXT.replace('AGS (Adventure Game Studio) 2.06 DOS engine', 'AGS (Adventure Game Studio) %s DOS engine' % VERSION)
    ctx = ctx.replace('play  = struct GameState at absolute 0xc24e8', 'play  = struct GameState at absolute 0x%x' % PLAY_BASE)
    if GAME_BASE:
        ctx = ctx.replace('game  = struct GameSetupStruct at absolute 0xb67d0', 'game  = struct GameSetupStruct at absolute 0x%x' % GAME_BASE)
    strings = {}
    for l in lines:
        for m in re.finditer(r'push\s+0x([0-9a-f]+)', l.split(';;')[0]):
            vma = int(m.group(1), 16)
            s = cstr_at(vma)
            if s:
                strings[vma] = s
    parts = [ctx]
    parts.append('SYMBOL: ' + fn)
    parts.append('RANGE: %d-%d' % (start, end))
    if strings:
        parts.append('STRINGS (verbatim):\n' + '\n'.join('  0x%x = %r' % (k, v) for k, v in strings.items()))
    known = [c for c in callees if not c.startswith('unresolved@')]
    unknown = [c for c in callees if c.startswith('unresolved@')]
    if known:
        parts.append('RESOLVED CALLEES (use these names exactly):\n  ' + ', '.join(sorted(set(known))))
    if unknown:
        parts.append('UNRESOLVED call targets (do NOT invent a name for them):\n  ' + ', '.join(sorted(set(unknown))))
    if datasyms:
        parts.append('DATA SYMBOLS (use them instead of a raw address):\n  ' + ', '.join(sorted(set(datasyms))))
    if prev:
        parts.append('THE SAME FUNCTION IN THE PREVIOUS VERSION - use it for the NAMES and the '
                     'SHAPE; the disassembly is the truth for the details:\n' + prev[:2500])
    parts.append('DISASSEMBLY:\n' + '\n'.join(lines))
    return '\n\n'.join(parts)


def post(lane, prompt, timeout=120):
    spec = LANES[lane]
    key = key_of(lane)
    if not key and not spec.get('keyless'):
        return None, 0.0, 'NO KEY'
    lane_wait(lane)
    url = spec['url'].format(model=spec['model'])
    if lane == 'gemini':
        payload = {'contents': [{'parts': [{'text': prompt}]}],
                   'generationConfig': {'temperature': 0.1, 'maxOutputTokens': 4096}}
        headers = {'Content-Type': 'application/json', 'x-goog-api-key': key, 'User-Agent': UA}
    elif spec.get('keyless'):
        payload = {'model': spec['model'],
                   'messages': [{'role': 'user', 'content': prompt}],
                   'max_tokens': 4096, 'temperature': 0.1}
        headers = {'Content-Type': 'application/json', 'User-Agent': UA}
    else:
        payload = {'model': spec['model'],
                   'messages': [{'role': 'user', 'content': prompt}],
                   'max_tokens': spec.get('max_tokens', 4096), 'temperature': 0.1}
        payload.update(spec.get('extra', {}))
        headers = {'Content-Type': 'application/json', 'Authorization': 'Bearer ' + key, 'User-Agent': UA}
    data = json.dumps(payload).encode()
    t0 = time.time()
    try:
        with urllib.request.urlopen(urllib.request.Request(url, data=data, headers=headers), timeout=timeout) as r:
            body = r.read().decode('utf-8', 'replace')
        j = json.loads(body)
        if lane == 'gemini':
            text = ''.join(p.get('text', '') for p in j['candidates'][0]['content']['parts'])
        elif 'choices' in j:
            text = j['choices'][0]['message'].get('content')
            if not text:
                # MEASURED 2026-12-20: a reasoning model can spend the WHOLE
                # completion budget on reasoning and return no content at all.
                # It is a failure of the LANE, not of the target.
                note_quota(lane, 'the model returned no content')
                return None, time.time() - t0, 'NO CONTENT'
        else:
            msg = j.get('message') or {}
            cont = msg.get('content')
            if isinstance(cont, list):
                text = ''.join(p.get('text', '') for p in cont)
            else:
                text = cont or ''
        return text, time.time() - t0, 200
    except urllib.error.HTTPError as e:
        detail = e.read().decode('utf-8', 'replace')[:200]
        if e.code == 429:
            note_quota(lane, detail)
        elif e.code in (503, 502, 504):
            # MEASURED 2026-12-20: the keyless endpoint answers 503 ("the
            # Classic API is at its limit") when it is saturated.
            note_quota(lane, 'the endpoint is saturated')
        return None, time.time() - t0, 'HTTP %s %s' % (e.code, detail)
    except Exception as e:
        return None, time.time() - t0, repr(e)[:160]


FENCE = re.compile(r'```(?:c|cpp)?\s*\n(.*?)```', re.S)


def parse(text, fn=''):
    if not text:
        return '', 'empty'
    m = FENCE.search(text)
    if m:
        return m.group(1).strip(), 'fence'
    # rung 2: the model wrote the C without a fence
    if fn:
        m2 = re.search(r'(?m)^[^\n]*\b' + re.escape(fn) + r'\s*\(', text)
        if m2:
            start = text.find('{', m2.end())
            if start >= 0:
                depth = 0
                for i in range(start, len(text)):
                    if text[i] == '{':
                        depth += 1
                    elif text[i] == '}':
                        depth -= 1
                        if depth == 0:
                            return text[m2.start():i + 1].strip(), 'nofence_body'
    return '', 'nofence'


IDENT = re.compile(r'\b[A-Za-z_][A-Za-z0-9_]*\b')


def quality(body, allowed):
    flags = []
    raw = re.findall(r'0x[0-9a-fA-F]{4,}', body)
    if raw:
        flags.append('raw_addresses:%d' % len(raw))
    if re.search(r'\bvar_[A-Za-z0-9_]+', body):
        flags.append('untyped_var_locals')
    declared = set()
    for m in re.finditer(r'\b(?:int|char|short|long|unsigned|signed|float|double|void|bool|auto)\s+\*?\s*([A-Za-z_][A-Za-z0-9_]*)', body):
        declared.add(m.group(1))
    unknown = set()
    for m in IDENT.finditer(body):
        w = m.group(0)
        if w in KEYWORDS or w in LIBC or w in allowed or w in declared:
            continue
        unknown.add(w)
    if unknown:
        flags.append('invented_identifiers:%d' % len(unknown))
    return flags, sorted(unknown)


def draft_one(fn, start, end, lanes, allowed, fn_hash=0, max_wait=120):
    lines = disasm(start, end)
    lines, callees, datasyms = annotate(lines)
    prev = prev_source(fn)
    prompt = build_prompt(fn, start, end, lines, callees, datasyms, prev)
    attempts = []
    deadline = time.time() + max_wait
    rnd = 0
    while True:
        order = list(lanes)
        if order:
            k = (fn_hash + rnd) % len(order)
            order = order[k:] + order[:k]
        for lane in order:
            cool, why = cooling(lane)
            if cool > 0:
                attempts.append({'lane': lane, 'result': 'COOLDOWN %s (%.0fs left)' % (why, cool)})
                continue
            text, dt, code = post(lane, prompt)
            body, rung = parse(text, fn) if code == 200 else ('', 'http')
            attempts.append({'lane': lane, 'model': LANES[lane]['model'], 'seconds': round(dt, 2), 'result': str(code)})
            if body:
                # the name of the function is always allowed: an additive entry of the
                # anchored table (a callee body named from the wrapper that calls it) is
                # NOT in the symbol table, so its own name would be counted as an invented
                # identifier.
                allowed2 = (set(allowed) | {fn} | set(re.findall(r'\b[A-Za-z_][A-Za-z0-9_]*\b', prev or '')))
                flags, unknown = quality(body, allowed2)
                return body, {'provider': lane, 'model': LANES[lane]['model'], 'attempts': attempts,
                              'parse': rung, 'seconds': round(dt, 2), 'flags': flags,
                              'unknown_identifiers': unknown[:20]}
        now = time.time()
        if now >= deadline:
            break
        waits = [cooling(l)[0] for l in lanes]
        waits = [w for w in waits if w > 0]
        nap = min(waits) if waits else 5.0
        nap = max(0.5, min(nap, deadline - now))
        time.sleep(nap)
        rnd += 1
    return None, {'provider': None, 'attempts': attempts, 'parse': 'failed', 'flags': ['no_draft']}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--version', default='2.06')
    ap.add_argument('--shard', default='')
    ap.add_argument('--targets', default='')
    ap.add_argument('--all', action='store_true', help='draft the functions of the symbol list of the version (no target list yet)')
    ap.add_argument('--shard-index', type=int, default=0, help='this shard of the list (the shards are interleaved)')
    ap.add_argument('--shard-count', type=int, default=1, help='the number of shards')
    ap.add_argument('--lanes', default='groq,cerebras,openrouter,gemini,minimax,nvidia,zai')
    ap.add_argument('--out', default='')
    ap.add_argument('--limit', type=int, default=0)
    ap.add_argument('--max-wait', type=int, default=120,
                    help='the seconds to wait for a cooling lane to thaw')
    ap.add_argument('--lane-share', type=int, default=1,
                    help='how many runners share each lane (the interval is multiplied)')
    ap.add_argument('--lane-offset', type=int, default=-1,
                    help='rotate the lanes so that every shard starts on a different one')
    ap.add_argument('--max-insns', type=int, default=400,
                    help='the targets bigger than this are NOT drafted (the quota '
                         'is better spent on the small ones; MEASURED: the median '
                         'target is 40-100 instructions)')
    ap.add_argument('--status', default='all', choices=['all', 'mismatch'],
                    help='mismatch drafts ONLY the functions the gate can judge '
                         'today (the entries with a first_diff); all also drafts '
                         'the unmeasured ones (the object of their file is missing)')
    a = ap.parse_args()
    select_version(a.version)

    global SHARE
    SHARE = max(1, a.lane_share)
    lanes = [l for l in a.lanes.split(',') if l in LANES]
    if a.lane_offset < 0 and lanes:
        vidx = VERSION_ORDER.index(VERSION)
        a.lane_offset = (vidx * max(1, a.shard_count) + a.shard_index) % len(lanes)
    if lanes and a.lane_offset:
        k = a.lane_offset % len(lanes)
        lanes = lanes[k:] + lanes[:k]
    items = []
    label = ''
    if a.targets:
        data = json.load(open(a.targets))
        items = []
        skipped = []
        unmeasured = []
        too_big = []
        for t in data['targets']:
            name = t['name']
            if name in UNRESOLVED_NAMES:
                skipped.append(name)
                continue
            # THE QUOTA IS THE CEILING: only the functions the gate can judge
            # TODAY are drafted. An entry with a first_diff is a MISMATCH (the
            # object exists and the instructions differ); an entry without one
            # is UNMEASURED (the object of its file does not build yet, e.g.
            # ac.cpp in 2.20/2.50) and its draft cannot be judged until that
            # build is fixed.
            if a.status == 'mismatch' and not t.get('first_diff'):
                unmeasured.append(name)
                continue
            if a.max_insns and t.get('target_insns') and int(t['target_insns']) > a.max_insns:
                too_big.append(name)
                continue
            # THE RANGE OF THE LIST IS THE MEASURED ONE (the anchored sweep
            # knows the exact function). The symbol table is only a fallback.
            # A DISAGREEMENT IS A SIGNAL: MEASURED 2026-12-19, a mislabeled
            # symbol (a wrapper that carries the name of the body) hides the
            # real body from a name-based drafter (2.20 DisplaySpeech at
            # 77040). The note is printed and kept in the results.
            st = en = None
            try:
                if t.get('start') is not None and t.get('end') is not None:
                    st, en = int(t['start']), int(t['end'])
            except (TypeError, ValueError):
                st = en = None
            if st is None or en is None or en <= st:
                if name in SYMS:
                    st, en = SYMS[name][0], SYMS[name][1]
                else:
                    st, en = int(t['start']), int(t['end'])
            note = ''
            if name in SYMS and (SYMS[name][0] != st or SYMS[name][1] != en):
                note = ('the list and the symbol table disagree: table=%d-%d '
                        'list=%d-%d' % (SYMS[name][0], SYMS[name][1], st, en))
                print('::notice::%s: %s' % (name, note), flush=True)
            items.append({'name': name, 'start': st, 'end': en, 'note': note})
        if skipped:
            print('::notice::the base name of these is NOT re-established (they are not drafted):'
                  ' '.join(skipped))
        if unmeasured:
            print('::notice::%d entries are UNMEASURED (no object yet): they are not drafted'
                  ' in this status' % len(unmeasured))
        if too_big:
            print('::notice::%d entries are TOO BIG (> %d instructions): they are not drafted'
                  % (len(too_big), a.max_insns))
        label = os.path.basename(a.targets).replace('.json', '')
    elif a.all:
        items = [{'name': n, 'start': st, 'end': en} for st, (n, en) in sorted(SYMS.items())
                 if n not in UNRESOLVED_NAMES]
        label = 'all'
    else:
        shards = json.load(open(os.path.join(REPO, 'research', 'shards.json')))
        shard = None
        for sh in shards['shards']:
            if sh['id'] == a.shard:
                shard = sh
        if shard is None:
            print('no such shard: ' + a.shard)
            return 2
        items = shard['functions']
        label = a.shard
    # TWO ENTRIES CAN SHARE A NAME WITH DIFFERENT RANGES (the additive bodies
    # of the anchored table: MEASURED 2026-12-19, GameStruct twice in the
    # list of 2.20). The file name must be unique or one draft overwrites the
    # other silently.
    seen = {}
    for it in items:
        seen[it['name']] = seen.get(it['name'], 0) + 1
    for it in items:
        if seen[it['name']] > 1:
            it['file'] = '%s@%s.c' % (it['name'], it['start'])
            print('::notice::%s appears %d times in the list: the drafts are'
                  ' written as %s' % (it['name'], seen[it['name']], it['file']),
                  flush=True)

    outdir = a.out or os.path.join(REPO, 'work', 'parasite', VERSION, label)
    os.makedirs(outdir, exist_ok=True)

    allowed = set(SYMS[v][0] for v in SYMS) | set(n for n, _ in EXT_TARGETS.values())
    allowed |= set(PLAY_FIELDS.values()) | {'play', 'game', 'quit', 'MAXGSVALUES'}

    if a.shard_count > 1:
        items = [it for i, it in enumerate(items) if i % a.shard_count == a.shard_index]
    if a.limit:
        items = items[:a.limit]
    q = queue.Queue()
    for it in items:
        q.put(it)
    results = []
    lock = threading.Lock()

    def worker(lane):
        while True:
            try:
                fn_rec = q.get_nowait()
            except queue.Empty:
                return
            fn = fn_rec['name']
            fn_hash = sum(ord(c) for c in fn)
            start, end = fn_rec['start'], fn_rec['end']
            body, info = draft_one(fn, start, end, lanes, allowed, fn_hash, a.max_wait)
            info['function'] = fn
            if fn_rec.get('file'):
                info['file'] = fn_rec['file']
                info['start'] = start
                info['end'] = end
            if fn_rec.get('note'):
                info['note'] = fn_rec['note']
            with lock:
                if body:
                    fname = fn_rec.get('file') or (fn + '.c')
                    with open(os.path.join(outdir, fn + '.c'), 'w') as fh:
                        fh.write(body + '\n')
                    print('%-22s %-8s %-7s %s' % (fn, info['provider'], info['parse'], ','.join(info['flags']) or 'clean'), flush=True)
                else:
                    print('%-22s FAILED %s' % (fn, info.get('attempts')), flush=True)
                results.append(info)
                with open(os.path.join(outdir, 'results.json'), 'w') as fh:
                    json.dump({'version': VERSION, 'target': label, 'lanes': lanes, 'results': results}, fh, indent=1)
            q.task_done()

    threads = [threading.Thread(target=worker, args=(l,), daemon=True) for l in lanes]
    for t in threads:
        t.start()
    for t in threads:
        t.join()
    ok = sum(1 for r in results if r.get('parse') == 'fence')
    print('%s %s (shard %d/%d): %d/%d drafted into %s' % (VERSION, label, a.shard_index, a.shard_count, ok, len(items), outdir))
    return 0


if __name__ == '__main__':
    sys.exit(main())
