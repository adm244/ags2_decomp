#!/usr/bin/env python3
"""Bulk parasite drafter for the AGS 2.06 matching decompilation.

The LLM is a DRAFTER only. Nothing produced here is trusted or landed into
ags2_decomp/src/: every draft must still survive the GCC 2.8.1 + normalized
instruction diff oracle.

What this tool adds over parasite.py / parasite_ci.py:
  * per-function prompt carries the disassembly, the RESOLVED NAME of every
    call target (from the resolver report), a DATA-SYMBOL MAP for every
    global address touched, the neighbouring version source when it exists,
    and the version idiom list;
  * a provider pool with per-provider token buckets, Retry-After handling,
    and a breaker that skips a provider after 2 consecutive failures;
  * a parsing ladder: fenced c block -> bare function -> reject (rung recorded);
  * output under /workspace/work/parasite/<version>/<symbol>.c plus queue.json
    with provider, model, attempts, parse status and prompt hash per function;
  * a deterministic quality measurement of the drafts.

Usage:
  parasite_bulk.py --repo /workspace/ags2_decomp --version 2.06 \
      --out /workspace/work/parasite/2.06 [--limit N] [--budget S] \
      [--workers 4] [--providers gemini,pollinations-fast] [--probe]
"""
import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
import threading
import time
import urllib.error
import urllib.request
from bisect import bisect_right
from datetime import datetime, timezone

# ---------------------------------------------------------------------------
# Provider roster.  A provider with key_env=None is keyless.
# (id, kind, url/base, model, key_envs, default_rpm, default_burst, default_conc)
# Measured 2026-12-19 in this sandbox:
#   gemini-3.5-flash-lite            -> HTTP 200 (0.4 s), free tier 15 RPM
#   pollinations-fast openai-fast    -> HTTP 200 (0.7 s) keyless
#   pollinations-gen gpt-6-luna:free -> HTTP 401 key required now (dead keyless)
#   openrouter :free                 -> 0 bodies (needs key; useless in CI too)
# ---------------------------------------------------------------------------
PROVIDER_ROWS = [
    ('gemini', 'gemini',
     'https://generativelanguage.googleapis.com/v1beta/models',
     'gemini-3.5-flash-lite',
     ('GEMINI_API_KEY', 'MEGADAEMON_LLM_GEMINI'), 12.0, 2, 2),
    ('pollinations-fast', 'openai',
     'https://text.pollinations.ai/openai',
     'openai', None, 1.3, 1, 1),  # TRAPS 57: openai-fast returns HTTP 400
    ('pollinations-gen', 'openai',
     'https://gen.pollinations.ai/v1/chat/completions',
     'community/scriptsnsenses-sys/gpt-6-luna:free', None, 6.0, 1, 2),
    ('openrouter', 'openai',
     'https://openrouter.ai/api/v1/chat/completions',
     'z-ai/glm-5.3:free',
     ('OPENROUTER_API_KEY', 'MEGADAEMON_LLM_OPENROUTER'), 6.0, 1, 2),
    ('groq', 'openai', 'https://api.groq.com/openai/v1/chat/completions',
     'openai/gpt-oss-120b', ('MEGADAEMON_LLM_GROQ',), 10.0, 1, 2),
    ('sambanova', 'openai', 'https://api.sambanova.ai/v1/chat/completions',
     'gpt-oss-120b', ('MEGADAEMON_LLM_SAMBANOVA',), 10.0, 1, 2),
    ('nvidia', 'openai', 'https://integrate.api.nvidia.com/v1/chat/completions',
     'nvidia/nemotron-3.5-lightning-30b-a3b', ('MEGADAEMON_LLM_NVIDIA',),
     10.0, 1, 2),
    ('mistral', 'openai', 'https://api.mistral.ai/v1/chat/completions',
     'mistral-small-latest', ('MEGADAEMON_LLM_MISTRAL',), 10.0, 1, 2),
    ('zai', 'openai', 'https://api.z.ai/api/paas/v4/chat/completions',
     'glm-4.7-flash', ('MEGADAEMON_LLM_ZAI',), 10.0, 1, 2),
    ('chutes', 'openai', 'https://llm.chutes.ai/v1/chat/completions',
     'Qwen/Qwen3.8-27B-TEE', ('MEGADAEMON_LLM_CHUTES',), 10.0, 1, 2),
    ('deepinfra', 'openai', 'https://api.deepinfra.com/v1/openai/chat/completions',
     'deepseek-ai/DeepSeek-V4.1-Flash-1214', ('MEGADAEMON_LLM_DEEPINFRA',),
     10.0, 1, 2),
    ('novita', 'openai', 'https://api.novita.ai/v3/openai/chat/completions',
     'zai-org/glm-5.3-flash', ('MEGADAEMON_LLM_NOVITA',), 10.0, 1, 2),
    ('modelscope', 'openai', 'https://api-inference.modelscope.cn/v1/chat/completions',
     'deepseek-ai/DeepSeek-V4.1-Flash-1214', ('MEGADAEMON_LLM_MODELSCOPE',),
     10.0, 1, 2),
    ('huggingface', 'openai', 'https://router.huggingface.co/v1/chat/completions',
     'Qwen/Qwen3.8-27B', ('MEGADAEMON_LLM_HUGGINGFACE',), 10.0, 1, 2),
    ('siliconflow', 'openai', 'https://api.siliconflow.cn/v1/chat/completions',
     'Qwen/Qwen2.5-Coder-32B-Instruct', ('MEGADAEMON_LLM_SILICONFLOW',),
     10.0, 1, 2),
    ('hyperbolic', 'openai', 'https://api.hyperbolic.xyz/v1/chat/completions',
     'meta-llama/Llama-3.3-70B-Instruct', ('MEGADAEMON_LLM_HYPERBOLIC',),
     10.0, 1, 2),
    ('qwencloud', 'openai',
     'https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions',
     'qwen3-coder-plus', ('MEGADAEMON_LLM_QWENCLOUD',), 10.0, 1, 2),
    ('stepfun', 'openai', 'https://api.stepfun.com/v1/chat/completions',
     'step-3.5-flash', ('MEGADAEMON_LLM_STEPFUN',), 10.0, 1, 2),
    ('perplexity', 'openai', 'https://api.perplexity.ai/chat/completions',
     'sonar', ('MEGADAEMON_LLM_PERPLEXITY',), 10.0, 1, 2),
    ('cerebras', 'openai', 'https://api.cerebras.ai/v1/chat/completions',
     'llama-3.3-70b', ('MEGADAEMON_LLM_CEREBRAS',), 10.0, 1, 2),
    ('minimax', 'openai', 'https://api.minimax.io/v1/chat/completions',
     'MiniMax-M3.1-Flash', ('MEGADAEMON_LLM_MINIMAX',), 10.0, 1, 2),
]

C_KEYWORDS = set('''
alignas alignof and and_eq asm auto bitand bitor bool break case catch char
char16_t char32_t class compl const const_cast continue decltype default
delete do double dynamic_cast else enum explicit export extern false float
for friend goto if inline int long mutable namespace new noexcept not not_eq
nullptr operator or or_eq private protected public register reinterpret_cast
return short signed sizeof static static_assert static_cast struct switch
template this thread_local throw true try typedef typeid typename union
unsigned using virtual void volatile wchar_t while xor xor_eq
__attribute__ __restrict __inline__ __asm__ __volatile__ far near cdecl
'''.split())

STDLIB_NAMES = set('''
printf fprintf sprintf snprintf vsprintf scanf sscanf sscanf vfprintf puts
getchar putchar fgetc fputc fgets fread fwrite fseek ftell fclose fopen
filelength fileno fflush feof ferror remove rename malloc calloc realloc free
memcpy memmove memset memcmp sizeof strlen strcpy strncpy strcat strncat
strcmp strncmp strchr strrchr strstr strupr strlwr atoi atol atof abs labs
rand srand qsort exit abort atexit signal time clock difftime getenv system
max min toupper tolower isalpha isdigit isspace isupper islower isalnum
'''.split())

# Verified 2.06 globals (see research/export_chain.md and agsrc/ac.cpp).
KNOWN_GLOBALS = {
    0xb67d0: ('game', 'struct GameStruct'),
    0xb67ee: ('game.options', 'char array (options[])'),
    0xb67b4: ('thisroom.num_bscenes', 'int'),
    0xb8e08: ('game.numcharacters', 'int'),
    0xb8e0c: ('game.chars', 'CharacterInfo* (pointer field)'),
    0xb69d0: ('interface', 'InterfaceElement* (script export: &game.iface[0]-1)'),
    0xc8f08: ('mouse', 'struct ScriptMouse { int x; int y; }'),
    0xc8f10: ('system', 'struct ScriptSystem { int width; int height; int coldepth; int os; }'),
    0xc8f04: ('playerchar', 'CharacterInfo* (script export "player" reads this)'),
}
PLAY_BASE = 0xc24e8
PLAY_SIZE = 0x364
# (offset, field name, C type, array length or 0)
PLAY_FIELDS = [
    (0x000, 'score', 'int', 0),
    (0x004, 'usedmode', 'int', 0),
    (0x008, 'disabled_user_interface', 'int', 0),
    (0x00c, 'gscript_timer', 'int', 0),
    (0x010, 'debug_mode', 'int', 0),
    (0x014, 'globalvars', 'int', 50),
    (0x0dc, 'messagetime', 'int', 0),
    (0x0e0, 'usedinv', 'int', 0),
    (0x0e4, 'inv_top', 'int', 0),
    (0x0e8, 'inv_numdisp', 'int', 0),
    (0x0ec, 'inv_numorder', 'int', 0),
    (0x0f0, 'inv_numinline', 'int', 0),
    (0x0f4, 'text_speed', 'int', 0),
    (0x0f8, 'bg_frame', 'int', 0),
    (0x0fc, 'bg_anim_delay', 'int', 0),
    (0x100, 'wait_counter', 'int', 0),
    (0x104, 'no_fade', 'int', 0),
    (0x108, 'bg_frame_locked', 'int', 0),
    (0x10c, 'globalscriptvars', 'int', 100),
    (0x29c, 'inv_order', 'short', 100),
]

VERSION_IDIOMS = """\
VERSION IDIOM LIST (C++98, DJGPP GCC 2.8.1, -O2, cdecl, 32-bit x86):
- Target C++98 only: no nullptr, no auto, no range-for, no std::string, no long long, no // comments if avoidable.
- Combined conditions in the original AGS source often use BITWISE OR | between comparisons (e.g. if ((i<0) | (i>=N))). Reproduce the operator the assembly implies; a setcc/setcc/or pair is |, not ||.
- cdecl: arguments are pushed right to left; parameters are at [ebp+8], [ebp+0xc], ...
- Call to 0xd4ac quits the game: quit("string"). Use the string literal VERBATIM.
- Write plain signed division; let the compiler emit the sign-fixup sequence.
- 2.05/2.06 naming style: snake_case, terse, 2-space indent, braces on the same line as the statement.
- Reproduce the exact control flow, comparison operators, and memory accesses implied by the assembly. Do not simplify or "improve" the logic.
- Do not invent helper functions, types, globals, macros or identifiers that are not in the context below.
- If a symbol is unknown, keep the address and add a TODO comment; do not guess a name.
"""

DATA_EXTENT = (0xb2e00, 0x1cdc00)  # .data + .bss in 2.06 ac.coff


# ---------------------------------------------------------------------------
# small helpers
# ---------------------------------------------------------------------------
def now_iso():
    return datetime.now(timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ')


def match_pair(text, i, open_ch, close_ch):
    """Match a balanced pair starting at text[i] == open_ch; strings/comments skipped."""
    depth = 0
    quote = None
    k = i
    n = len(text)
    while k < n:
        c = text[k]
        if quote:
            if c == '\\':
                k += 2
                continue
            if c == quote:
                quote = None
        else:
            if c in ('"', "'"):
                quote = c
            elif c == '/' and k + 1 < n and text[k + 1] == '/':
                nl = text.find('\n', k)
                if nl < 0:
                    return -1
                k = nl
                continue
            elif c == '/' and k + 1 < n and text[k + 1] == '*':
                e = text.find('*/', k + 2)
                if e < 0:
                    return -1
                k = e + 1
                continue
            elif c == open_ch:
                depth += 1
            elif c == close_ch:
                depth -= 1
                if depth == 0:
                    return k
        k += 1
    return -1


def sections(coff):
    out = subprocess.run(['objdump', '-h', coff],
                         capture_output=True, text=True).stdout
    secs = {}
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 7 and p[0].isdigit():
            try:
                secs[p[1]] = (int(p[2], 16), int(p[3], 16), int(p[5], 16))
            except ValueError:
                pass
    return secs


def load_image(coff):
    data = open(coff, 'rb').read()
    secs = sections(coff)
    return data, secs


def cstr_at(data, secs, vma, max_len=200):
    for _n, (size, svma, off) in secs.items():
        if svma <= vma < svma + size:
            i = off + (vma - svma)
            if i < 0 or i >= len(data):
                return None
            j = data.find(b'\x00', i)
            if j < 0 or j - i > max_len:
                return None
            raw = data[i:j]
            if len(raw) >= 2 and all(32 <= c < 127 for c in raw):
                return raw.decode('latin-1')
    return None


def disassemble_all(coff):
    """Return sorted list of (addr, instruction_text) over the image."""
    out = subprocess.run(
        ['objdump', '-d', '--no-show-raw-insn',
         '--disassembler-options=intel', coff],
        capture_output=True, text=True).stdout
    insns = []
    rx = re.compile(r'^\s*([0-9a-f]+):\s+(.*)$')
    for line in out.splitlines():
        m = rx.match(line)
        if m:
            insns.append((int(m.group(1), 16), m.group(2).strip()))
    insns.sort()
    return insns


# ---------------------------------------------------------------------------
# symbol lists, resolver report, source index
# ---------------------------------------------------------------------------
def load_targets(path):
    """Return list of dicts {name, start, end}."""
    out = []
    if path.endswith('.json'):
        raw = json.load(open(path))
        for item in raw:
            name, s, e = item[0], item[1], item[2]
            out.append({'name': name,
                        'start': int(s, 16) if isinstance(s, str) else int(s),
                        'end': int(e, 16) if isinstance(e, str) else int(e)})
    else:
        for line in open(path):
            p = line.strip().split(';')
            if len(p) != 3:
                continue
            try:
                s, e = int(p[1]), int(p[2])
            except ValueError:
                continue
            if e > s:
                out.append({'name': p[0], 'start': s, 'end': e})
    return out


class RangeIndex:
    def __init__(self, targets):
        rows = sorted(((t['start'], t['end'], t['name']) for t in targets),
                      key=lambda x: x[0])
        self.starts = [r[0] for r in rows]
        self.rows = rows

    def names_at(self, addr):
        i = bisect_right(self.starts, addr) - 1
        names = []
        while i >= 0:
            s, e, n = self.rows[i]
            if s <= addr < e:
                names.append(n)
            if e <= addr or i == 0:
                if s <= addr < e and e <= addr:
                    pass
            if addr - s > 0x2000:
                break
            i -= 1
        return names

    def lookup(self, addr):
        i = bisect_right(self.starts, addr) - 1
        while i >= 0:
            s, e, n = self.rows[i]
            if s <= addr < e:
                return n
            if addr - s > 0x4000:
                break
            i -= 1
        return None


class Resolver:
    def __init__(self, report_path, ranges):
        self.targets = {}
        self.sites = {}
        self.resolved_names = set()
        if report_path and os.path.exists(report_path):
            rep = json.load(open(report_path))
            for t in rep.get('targets', []):
                self.targets[t.get('target')] = t
                if t.get('resolved_name'):
                    self.resolved_names.add(t['resolved_name'])
            for c in rep.get('call_sites', []):
                self.sites[c.get('call_site')] = c
                if c.get('resolved_name'):
                    self.resolved_names.add(c['resolved_name'])
        self.ranges = ranges

    def resolve(self, site_addr, target_addr):
        """Return (name, confidence, status, target_addr)."""
        cs = self.sites.get(site_addr)
        if cs:
            t = cs.get('target', target_addr)
            if cs.get('resolved_name'):
                return (cs['resolved_name'], cs.get('confidence'),
                        cs.get('status', 'resolved'), t)
            if target_addr is None:
                target_addr = t
        if target_addr is not None and target_addr in self.targets:
            t = self.targets[target_addr]
            if t.get('resolved_name'):
                return (t['resolved_name'], t.get('confidence'),
                        t.get('status', 'resolved'), target_addr)
        if target_addr is not None:
            n = self.ranges.lookup(target_addr)
            if n:
                return (n, 1.0, 'symbol-list', target_addr)
        return (None, None, 'unresolved', target_addr)


class SourceIndex:
    def __init__(self, dirs):
        self.files = []  # (version, path, text)
        for version, d in dirs:
            if not d or not os.path.isdir(d):
                continue
            for fn in sorted(os.listdir(d)):
                if not fn.lower().endswith(('.cpp', '.c', '.h', '.hpp')):
                    continue
                p = os.path.join(d, fn)
                try:
                    txt = open(p, encoding='utf-8', errors='replace').read()
                except OSError:
                    continue
                self.files.append((version, p, txt))
        self.cache = {}
        self.vocab = set()
        for _v, _p, txt in self.files:
            self.vocab.update(re.findall(r'[A-Za-z_][A-Za-z0-9_]*', txt))
        self.defined_funcs = set()

    def find(self, name):
        if name in self.cache:
            return self.cache[name]
        pat = re.compile(r'(?<![A-Za-z0-9_])' + re.escape(name) + r'\s*\(')
        for version, path, text in self.files:
            for m in pat.finditer(text):
                ls = text.rfind('\n', 0, m.start()) + 1
                prefix = text[ls:m.start()]
                stripped = prefix.lstrip()
                if stripped.startswith(('#', '//', '/*', '*')):
                    continue
                op = text.find('(', m.start())
                cp = match_pair(text, op, '(', ')')
                if cp < 0:
                    continue
                k = cp + 1
                # skip whitespace and C++ qualifiers
                while True:
                    while k < len(text) and text[k] in ' \t\r\n':
                        k += 1
                    if text.startswith('const', k):
                        k += 5
                        continue
                    if text.startswith('volatile', k):
                        k += 8
                        continue
                    if text.startswith('throw', k):
                        k += 5
                        while k < len(text) and text[k] in ' \t\r\n':
                            k += 1
                        if k < len(text) and text[k] == '(':
                            e = match_pair(text, k, '(', ')')
                            if e < 0:
                                break
                            k = e + 1
                        continue
                    break
                if k >= len(text) or text[k] != '{':
                    continue
                end = match_pair(text, k, '{', '}')
                if end < 0:
                    continue
                start = ls
                # if the signature's return type is on a previous line, pull it in
                pre = text[start:m.start()]
                if not re.search(r'\b(void|int|char|short|long|unsigned|signed|float|double|bool|BOOL|static|inline|struct|class)\b', pre) and '*' not in pre:
                    prev = text.rfind('\n', 0, start - 1) if start > 0 else -1
                    if prev >= 0:
                        cand = prev + 1
                        ptxt = text[cand:start]
                        if not ptxt.lstrip().startswith(('#', '//', '/*')):
                            start = cand
                snippet = text[start:end + 1].strip()
                lines = snippet.splitlines()
                truncated = False
                if len(snippet) > 5000 or len(lines) > 120:
                    snippet = '\n'.join(lines[:120])[:5000]
                    truncated = True
                res = {'version': version, 'file': path,
                       'line': text.count('\n', 0, start) + 1,
                       'code': snippet, 'truncated': truncated}
                self.cache[name] = res
                self.defined_funcs.add(name)
                return res
        self.cache[name] = None
        return None


# ---------------------------------------------------------------------------
# prompt construction
# ---------------------------------------------------------------------------
def describe_play(off):
    if off < 0 or off >= PLAY_SIZE:
        return None
    field = None
    for i, (foff, fname, ftype, arr) in enumerate(PLAY_FIELDS):
        nxt = PLAY_FIELDS[i + 1][0] if i + 1 < len(PLAY_FIELDS) else PLAY_SIZE
        if foff <= off < nxt:
            field = (foff, fname, ftype, arr, nxt)
            break
    if not field:
        return 'play + 0x%x (unknown field)' % off
    foff, fname, ftype, arr, nxt = field
    if off == foff:
        if arr:
            return 'play.%s[0] (%s[%d])' % (fname, ftype, arr)
        return 'play.%s (%s)' % (fname, ftype)
    if arr:
        esize = 4 if ftype in ('int', 'long', 'float') else (2 if ftype == 'short' else 1)
        delta = off - foff
        if delta % esize == 0:
            idx = delta // esize
            if idx < arr:
                return 'play.%s[%d] (%s[%d])' % (fname, idx, ftype, arr)
        return 'play.%s + 0x%x (inside %s[%d])' % (fname, delta, fname, arr)
    return 'play + 0x%x (inside play.%s?)' % (off, fname)


def data_symbol_lines(addresses, data, secs):
    strings = {}
    unknown = []
    lines = []
    for a in sorted(addresses):
        if a in KNOWN_GLOBALS:
            n, t = KNOWN_GLOBALS[a]
            lines.append('  0x%x -> %s  (%s)' % (a, n, t))
            continue
        if PLAY_BASE <= a < PLAY_BASE + PLAY_SIZE:
            desc = describe_play(a - PLAY_BASE)
            extra = ''
            if a == PLAY_BASE:
                extra = '  [base of struct GameState; script export "game" points here; size 0x364]'
            elif a == 0xc24fc:
                extra = '  [alias: gs_globals (script export), play.globalvars]'
            lines.append('  0x%x -> %s%s' % (a, desc, extra))
            continue
        s = cstr_at(data, secs, a)
        if s is not None:
            strings[a] = s
            continue
        unknown.append(a)
        lines.append('  0x%x -> UNKNOWN GLOBAL 0x%x  (no symbol in the data map; keep the literal address and add a TODO comment; do NOT invent a name)' % (a, a))
    return lines, strings, unknown


def _body_insns(insns, addrs, start, end, next_start=None):
    """Slice instructions for a function.  The transferred symbol ranges end
    at the address of the final 'ret' (exclusive), and 10 of the 243 manifest
    ranges are mid-function.  Include the trailing ret and, when the range is
    cut mid-function, extend to the first ret before the next symbol."""
    i0 = bisect_right(addrs, start - 1)
    i1 = bisect_right(addrs, end - 1)
    body = list(insns[i0:i1])
    if i1 < len(insns) and insns[i1][0] == end:
        if insns[i1][1].startswith('ret'):
            body.append(insns[i1])
            i1 += 1
        elif (i1 + 1 < len(insns) and insns[i1][1].startswith('leave')):
            body.append(insns[i1])
            i1 += 1
            if i1 < len(insns) and insns[i1][1].startswith('ret'):
                body.append(insns[i1])
                i1 += 1
        else:
            limit = next_start if next_start else end + 250
            j = i1
            while j < len(insns) and insns[j][0] < limit and insns[j][0] < end + 250:
                body.append(insns[j])
                txt = insns[j][1]
                j += 1
                if txt.startswith('ret'):
                    i1 = j
                    break
    if body and not (body[-1][1].startswith('ret') or body[-1][1].startswith('jmp')):
        # maybe the ret is just after the end
        if i1 < len(insns) and insns[i1][1].startswith('ret'):
            body.append(insns[i1])
        elif i1 < len(insns) and insns[i1][1].startswith('leave'):
            body.append(insns[i1])
            if i1 + 1 < len(insns) and insns[i1 + 1][1].startswith('ret'):
                body.append(insns[i1 + 1])
    return body


def build_prompt(coff, insns, target, resolver, src_index, data, secs, report_name):
    name = target['name']
    start, end = target['start'], target['end']
    addrs = [a for a, _ in insns]
    # next symbol start (upper bound for extending a cut range)
    nxt = resolver.ranges.starts[bisect_right(resolver.ranges.starts, start)] if bisect_right(resolver.ranges.starts, start) < len(resolver.ranges.starts) else None
    body = _body_insns(insns, addrs, start, end, nxt)
    asm_lines = ['    %x:\t%s' % (a, t) for a, t in body]
    asm = '\n'.join(asm_lines)

    # call targets
    call_lines = []
    seen_calls = set()
    data_addrs = set()
    for addr, txt in body:
        for hm in re.finditer(r'\b0x([0-9a-fA-F]{4,})\b', txt):
            v = int(hm.group(1), 16)
            if DATA_EXTENT[0] <= v < DATA_EXTENT[1]:
                data_addrs.add(v)
        if re.search(r'\bcall\b', txt) or re.search(r'\bjmp\b', txt):
            is_call = bool(re.search(r'\bcall\b', txt))
            m = re.search(r'\b(?:call|jmp)\s+0x([0-9a-fA-F]+)', txt)
            target_addr = int(m.group(1), 16) if m else None
            if not is_call and target_addr is not None and start <= target_addr < end:
                continue  # internal jump
            if not is_call and target_addr is None:
                continue
            nm, conf, status, tgt = resolver.resolve(addr, target_addr)
            key = (addr, tgt)
            if key in seen_calls:
                continue
            seen_calls.add(key)
            kind = 'call' if is_call else 'tail-jmp'
            if nm:
                call_lines.append('  0x%x (%s) -> 0x%x %s  [%s, confidence %s]'
                                  % (addr, kind, tgt if tgt is not None else 0, nm,
                                     status, ('%.2f' % conf) if isinstance(conf, (int, float)) else str(conf)))
            else:
                call_lines.append('  0x%x (%s) -> %s  [UNRESOLVED TARGET - do NOT invent a name; keep the address / TODO]'
                                  % (addr, kind,
                                     ('0x%x' % tgt) if tgt is not None else 'indirect/unknown'))

    data_lines, strings, unknown = data_symbol_lines(data_addrs, data, secs)
    # string literals referenced by push
    pushed_strings = {}
    for addr, txt in body:
        m = re.search(r'push\s+0x([0-9a-fA-F]+)', txt)
        if m:
            v = int(m.group(1), 16)
            if v not in strings:
                s = cstr_at(data, secs, v)
                if s is not None:
                    pushed_strings[v] = s
    if pushed_strings:
        for v, s in pushed_strings.items():
            strings[v] = s
        # remove string addresses from unknown data lines if any (should not be there)
    strings.update(pushed_strings)

    src = src_index.find(name)
    src_block = ''
    if src:
        ver = src['version']
        label = 'NEIGHBOURING VERSION SOURCE (%s, %s:%d; idiom/signature reference; it may differ from this 2.06 binary - adapt to the disassembly):' % (
            ver, os.path.basename(src['file']), src['line'])
        src_block = '\n' + label + '\n' + src['code']
        if src.get('truncated'):
            src_block += '\n// [source snippet truncated]'
        src_block += '\n'
    else:
        src_block = '\nNEIGHBOURING VERSION SOURCE: not found for this symbol in ags205/src or ags206/src.\n'

    prompt = []
    prompt.append('Target: AGS (Adventure Game Studio) 2.06 DOS engine, compiled with DJGPP GCC 2.8.1 (-O2, cdecl, 32-bit).')
    prompt.append('This is a MATCHING decompilation: the C you write must compile to the SAME instructions.')
    prompt.append('')
    prompt.append('Function: %s' % name)
    prompt.append('Address range: 0x%x - 0x%x (%d bytes)' % (start, end, end - start))
    prompt.append('')
    prompt.append(VERSION_IDIOMS.strip())
    prompt.append('')
    prompt.append('CALL TARGETS (resolved deterministically from the resolver report / symbol ranges):')
    if call_lines:
        prompt.extend(call_lines)
    else:
        prompt.append('  (no calls in this function)')
    prompt.append('')
    prompt.append('STRING LITERALS (use verbatim):')
    if strings:
        for v in sorted(strings):
            prompt.append('  0x%x -> %r' % (v, strings[v]))
    else:
        prompt.append('  (none)')
    prompt.append('')
    prompt.append('DATA SYMBOL MAP (every .data/.bss global address referenced by the disassembly):')
    if data_lines:
        prompt.extend(data_lines)
    else:
        prompt.append('  (none)')
    prompt.append('')
    prompt.append(src_block.strip())
    prompt.append('')
    prompt.append('DISASSEMBLY (Intel syntax):')
    prompt.append(asm if asm else '  (empty range)')
    prompt.append('')
    prompt.append('OUTPUT CONTRACT:')
    prompt.append('- C++98, output exactly one fenced ```c block containing the complete function, never invent an identifier — if a symbol is unknown, keep the address and add a TODO comment.')
    prompt.append('- Output ONLY the fenced c block; no prose before or after it.')
    prompt.append('- Keep the exact function name and reproduce the exact control flow and operators.')
    prompt.append('- For every UNKNOWN GLOBAL in the data map, use the literal address and put a /* TODO: unknown global 0x... */ comment on that line.')
    prompt.append('- For an UNRESOLVED call target, do NOT invent a function name (never emit names like _ZN..._ or unresolved_function_...): keep the literal target address in a TODO comment and, if a call must be written, call through the address cast, e.g. ((int (*)())0xADDR)(args);')
    prompt_text = '\n'.join(prompt) + '\n'
    meta = {
        'prompt_hash': hashlib.sha256(prompt_text.encode('utf-8')).hexdigest(),
        'prompt_bytes': len(prompt_text.encode('utf-8')),
        'call_targets': len(call_lines),
        'data_addresses': len(data_addrs),
        'unknown_globals': len(unknown),
        'strings': len(strings),
        'source_found': bool(src),
        'source_version': src['version'] if src else None,
        'n_insns': len(body),
    }
    return prompt_text, meta


# ---------------------------------------------------------------------------
# parsing ladder
# ---------------------------------------------------------------------------
def _strip_fence_tag(body):
    # some models emit ```c int f() { ... }``` on one line
    s = body.strip()
    m = re.match(r'^(?:c|cpp|C|C\+\+)[ \t\r\n]+', s)
    if m:
        return s[m.end():].strip()
    return s


def _extract_named_function(text, name):
    pat = re.compile(r'(?<![A-Za-z0-9_])' + re.escape(name) + r'\s*\(')
    for m in pat.finditer(text):
        # find closing paren of the signature
        op = text.find('(', m.start())
        cp = match_pair(text, op, '(', ')')
        if cp < 0:
            continue
        k = cp + 1
        while k < len(text) and text[k] in ' \t\r\n':
            k += 1
        # skip optional const/throw
        if text.startswith('const', k):
            k += 5
            while k < len(text) and text[k] in ' \t\r\n':
                k += 1
        if k >= len(text) or text[k] != '{':
            continue
        end = match_pair(text, k, '{', '}')
        if end < 0:
            continue
        ls = text.rfind('\n', 0, m.start()) + 1
        prefix = text[ls:m.start()]
        if not re.search(r'\b(void|int|char|short|long|unsigned|signed|float|double|bool|BOOL|static|inline)\b', prefix) and '*' not in prefix:
            prev = text.rfind('\n', 0, ls - 1) if ls > 0 else -1
            if prev >= 0:
                cand = prev + 1
                if not text[cand:ls].lstrip().startswith(('#', '//', '/*')):
                    ls = cand
        return text[ls:end + 1].strip()
    return None


def extract_code(text, name):
    """Parsing ladder: 1 fenced block, 2 bare function, 3 reject.
    Returns (code_or_None, parse_status, rung)."""
    if not text or not text.strip():
        return None, 'rejected', 0
    # rung 1: fenced block with newline after optional language tag
    blocks = re.findall(r'\x60\x60\x60([^\r\n\x60]*)\r?\n(.*?)\x60\x60\x60', text, re.S)
    if not blocks:
        # inline fence: ```c int f(){...}```
        blocks = [( '', b ) for b in re.findall(r'\x60\x60\x60(.*?)\x60\x60\x60', text, re.S)]
    cand = None
    for tag, body in blocks:
        b = body.strip()
        if not b:
            continue
        if tag.strip() and tag.strip().lower() not in ('c', 'cpp', 'c++', 'cxx'):
            b = _strip_fence_tag(b)
        if name in b and '{' in b:
            cand = b
            break
        if cand is None:
            cand = b
    if cand:
        if cand.count('{') and cand.count('{') == cand.count('}'):
            return cand, 'fenced', 1
        # fenced but unbalanced: still try to extract the function
        fn = _extract_named_function(cand, name)
        if fn:
            return fn, 'fenced', 1
        return None, 'rejected', 1
    # rung 2: bare function
    fn = _extract_named_function(text, name)
    if fn:
        if fn.count('{') == fn.count('}'):
            return fn, 'bare', 2
        # try to cut to balanced prefix
        return None, 'rejected', 2
    return None, 'rejected', 0


# ---------------------------------------------------------------------------
# providers and pool
# ---------------------------------------------------------------------------
class Provider:
    def __init__(self, pid, kind, url, model, key_envs, rpm, burst, conc):
        self.id = pid
        self.kind = kind
        self.url = url.rstrip('/')
        self.model = model
        self.key = ''
        if key_envs:
            for e in key_envs:
                v = os.environ.get(e, '')
                if v:
                    self.key = v
                    break
            self.key_env = key_envs[0]
        else:
            self.key_env = None
        # env overrides for rate (useful in CI / measurement)
        env_rpm = os.environ.get('PARASITE_RPM_' + pid.upper().replace('-', '_'), '')
        env_burst = os.environ.get('PARASITE_BURST_' + pid.upper().replace('-', '_'), '')
        try:
            self.rpm = float(env_rpm) if env_rpm else float(rpm)
        except ValueError:
            self.rpm = float(rpm)
        try:
            self.burst = int(env_burst) if env_burst else int(burst)
        except ValueError:
            self.burst = int(burst)
        self.rate = self.rpm / 60.0 if self.rpm > 0 else 0.0
        self.capacity = max(1, self.burst)
        self.tokens = float(self.capacity)
        self.updated = time.monotonic()
        self.lock = threading.Lock()
        self.sem = threading.Semaphore(max(1, conc))
        self.cooldown_until = 0.0
        self.consecutive_failures = 0
        self.disabled_reason = None
        self.stats = {'requests': 0, 'ok': 0, 'http_errors': 0,
                      'parse_rejects': 0, 'rate_limits': 0}
        self.probe = None
        self.last_error = None

    def key_present(self):
        return self.key_env is None or bool(self.key)

    def try_acquire(self):
        with self.lock:
            if self.disabled_reason is not None:
                return False
            now = time.monotonic()
            if now < self.cooldown_until:
                return False
            if self.rate > 0:
                elapsed = max(0.0, now - self.updated)
                self.tokens = min(float(self.capacity), self.tokens + elapsed * self.rate)
                self.updated = now
                if self.tokens < 1.0:
                    return False
                self.tokens -= 1.0
            self.stats['requests'] += 1
            return True

    def next_ready(self):
        with self.lock:
            if self.disabled_reason is not None:
                return float('inf')
            now = time.monotonic()
            wait = max(0.0, self.cooldown_until - now)
            if self.rate > 0:
                elapsed = max(0.0, now - self.updated)
                tok = min(float(self.capacity), self.tokens + elapsed * self.rate)
                if tok < 1.0:
                    wait = max(wait, (1.0 - tok) / self.rate)
            return wait

    def note_success(self):
        with self.lock:
            self.consecutive_failures = 0
            self.stats['ok'] += 1

    def note_failure(self, reason, retry_after=None, is_rate_limit=False,
                     count_failure=True):
        with self.lock:
            self.last_error = reason[:200]
            if is_rate_limit:
                self.stats['rate_limits'] += 1
            else:
                self.stats['http_errors'] += 1
            now = time.monotonic()
            if retry_after:
                self.cooldown_until = max(self.cooldown_until, now + float(retry_after))
                if float(retry_after) > 180:
                    self.consecutive_failures += 1
                    self.disabled_reason = 'rate-limited for %ss' % int(retry_after)
                    return
                # A short, server-specified Retry-After is a cooldown, not a
                # dead provider: honor it and keep the id in the pool.
                if count_failure:
                    self.consecutive_failures += 1
            elif count_failure:
                self.consecutive_failures += 1
            if self.consecutive_failures >= 2:
                self.disabled_reason = reason[:120]

    def note_parse_reject(self):
        with self.lock:
            self.stats['parse_rejects'] += 1
            # a provider returning no code twice in a row is not usable
            self.consecutive_failures += 1
            if self.consecutive_failures >= 2:
                self.disabled_reason = '2 consecutive unparseable outputs'


def call_provider(prov, prompt, timeout=120):
    """Return dict {ok, status, text, error, retry_after}."""
    headers = {
        'Content-Type': 'application/json',
        # STRATEGY.md sec 6: groq rejects urllib's default UA (Cloudflare 403 / 1010).
        'User-Agent': 'Mozilla/5.0 (compatible; ags2-decomp/1.0)',
    }
    if prov.kind == 'gemini':
        url = '%s/%s:generateContent' % (prov.url, prov.model)
        headers['x-goog-api-key'] = prov.key
        payload = {
            'contents': [{'parts': [{'text': prompt}]}],
            'generationConfig': {'temperature': 0.1, 'maxOutputTokens': 4096},
        }
    else:
        max_tokens = 2048 if prov.id == 'groq' else 4096  # TRAPS 57: groq 8000 TPM cap
        payload = {
            'model': prov.model,
            'messages': [{'role': 'user', 'content': prompt}],
            'temperature': 0.1,
            'max_tokens': max_tokens,
        }
        # TRAPS 57: cerebras/nvidia burn the whole budget on reasoning unless disabled.
        if prov.id in ('cerebras', 'nvidia'):
            payload['reasoning_effort'] = 'none'
        url = prov.url
        if prov.key:
            headers['Authorization'] = 'Bearer ' + prov.key
    req = urllib.request.Request(url, data=json.dumps(payload).encode('utf-8'),
                                 headers=headers)
    t0 = time.time()
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            status = r.status
            raw = r.read().decode('utf-8', 'replace')
            hdrs = r.headers
        if status != 200:
            return {'ok': False, 'status': status, 'text': raw,
                    'error': 'HTTP %s' % status, 'retry_after': parse_retry_after(raw, hdrs),
                    'latency': time.time() - t0}
        if prov.kind == 'gemini':
            body = json.loads(raw)
            cands = body.get('candidates') or []
            if not cands:
                fb = body.get('promptFeedback') or {}
                return {'ok': False, 'status': 200, 'text': raw,
                        'error': 'no candidates (%s)' % (fb.get('blockReason') or 'empty'),
                        'retry_after': None, 'latency': time.time() - t0}
            parts = cands[0].get('content', {}).get('parts') or []
            text = ''.join(p.get('text', '') for p in parts)
        else:
            body = json.loads(raw)
            choices = body.get('choices') or []
            if not choices:
                return {'ok': False, 'status': 200, 'text': raw,
                        'error': 'no choices', 'retry_after': None,
                        'latency': time.time() - t0}
            msg = choices[0].get('message') or {}
            text = msg.get('content') or ''
            if isinstance(text, list):
                text = ''.join(str(x.get('text', x)) if isinstance(x, dict) else str(x) for x in text)
        if not text.strip():
            return {'ok': False, 'status': 200, 'text': raw,
                    'error': 'empty content', 'retry_after': None,
                    'latency': time.time() - t0}
        return {'ok': True, 'status': 200, 'text': text, 'error': None,
                'retry_after': None, 'latency': time.time() - t0}
    except urllib.error.HTTPError as e:
        raw = ''
        try:
            raw = e.read().decode('utf-8', 'replace')
        except Exception:
            pass
        hdrs = e.headers
        ra = parse_retry_after(raw, hdrs)
        return {'ok': False, 'status': e.code, 'text': raw,
                'error': 'HTTP %s: %s' % (e.code, raw[:180].replace('\n', ' ')),
                'retry_after': ra, 'latency': time.time() - t0}
    except Exception as e:
        return {'ok': False, 'status': -1, 'text': '',
                'error': '%s: %s' % (type(e).__name__, str(e)[:180]),
                'retry_after': None, 'latency': time.time() - t0}


def parse_retry_after(raw, hdrs):
    """Extract Retry-After header or Gemini retryDelay / Pollinations 'Retry after Ns'."""
    if hdrs is not None:
        try:
            v = hdrs.get('Retry-After')
            if v:
                try:
                    return float(v)
                except ValueError:
                    pass
        except Exception:
            pass
    if raw:
        try:
            j = json.loads(raw)
            err = j.get('error') if isinstance(j, dict) else None
            if isinstance(err, dict):
                for d in err.get('details', []) or []:
                    if isinstance(d, dict) and d.get('retryDelay'):
                        m = re.search(r'([0-9.]+)\s*s', str(d['retryDelay']))
                        if m:
                            return float(m.group(1))
                m = re.search(r'retry[^0-9]{0,12}([0-9.]+)\s*s', str(err.get('message', '')), re.I)
                if m:
                    return float(m.group(1))
        except Exception:
            pass
        m = re.search(r'retry\s*after\s*([0-9.]+)\s*s', raw, re.I)
        if m:
            return float(m.group(1))
        m = re.search(r'([0-9.]+)\s*s', raw[:400])
        if m and ('429' in raw[:400] or 'FREE_LIMIT' in raw[:400] or 'quota' in raw[:400].lower()):
            return float(m.group(1))
    return None


class ProviderPool:
    def __init__(self, providers):
        self.providers = providers
        self.lock = threading.Lock()
        self.rr = 0

    def acquire(self, stop_event, deadline):
        while not stop_event.is_set():
            if deadline and time.time() >= deadline:
                return None
            n = len(self.providers)
            if n == 0:
                return None
            with self.lock:
                start = self.rr
                self.rr = (self.rr + 1) % n
            for i in range(n):
                p = self.providers[(start + i) % n]
                if p.try_acquire():
                    return p
            waits = []
            for p in self.providers:
                if p.disabled_reason is None:
                    w = p.next_ready()
                    if w != float('inf'):
                        waits.append(w)
            if not waits:
                return None
            w = min(waits)
            if deadline:
                remain = deadline - time.time()
                if remain <= 0:
                    return None
                w = min(w, remain)
            time.sleep(min(max(w, 0.05), 0.5))
        return None

    def any_available(self):
        return any(p.disabled_reason is None for p in self.providers)


def probe_providers(providers, args):
    """Re-measure every provider with a tiny prompt before relying on it."""
    results = []
    for p in providers:
        if not p.key_present():
            p.disabled_reason = 'missing key %s' % p.key_env
            p.probe = {'status': 'skipped', 'reason': 'missing key'}
            results.append({'id': p.id, 'status': 'skipped', 'reason': 'missing key ' + str(p.key_env)})
            continue
        # use a temporary tiny call without consuming the bucket permanently
        prompt = 'Reply with exactly: OK'
        res = call_provider(p, prompt, timeout=30)
        if not res['ok'] and res['status'] in (400, 500, 502, 503):
            time.sleep(1.0)
            res = call_provider(p, prompt, timeout=30)
        ok = res['ok'] and 'ok' in res['text'].lower()
        p.probe = {'ok': ok, 'status': res['status'], 'latency': round(res['latency'], 2),
                   'error': res['error'], 'retry_after': res['retry_after']}
        if not ok:
            if res.get('retry_after'):
                p.cooldown_until = time.monotonic() + min(float(res['retry_after']), 120.0)
                p.consecutive_failures = 0  # one rate-limit probe is not two failures
                if float(res['retry_after']) > 180:
                    p.disabled_reason = 'probe rate-limited %ss' % int(res['retry_after'])
            else:
                p.disabled_reason = 'probe failed: %s' % (res['error'] or 'bad reply')[:100]
        else:
            # keep the probe from being counted in the batch statistics
            with p.lock:
                p.stats['requests'] = 0
                p.stats['ok'] = 0
                p.tokens = float(p.capacity)
                p.updated = time.monotonic()
        results.append({'id': p.id, 'status': 'ok' if ok else 'failed',
                        'http': res['status'], 'latency_s': round(res['latency'], 2),
                        'error': (res['error'] or '')[:120],
                        'retry_after': res['retry_after'],
                        'model': p.model, 'key_env': p.key_env})
        time.sleep(0.2)
    return results


# ---------------------------------------------------------------------------
# drafting one function
# ---------------------------------------------------------------------------
def draft_one(target, prompt_text, pool, args, stop_event, deadline):
    name = target['name']
    attempts = 0
    attempt_log = []
    saw_http_200 = False
    saw_parse_reject = False
    while attempts < args.max_attempts and not stop_event.is_set():
        if deadline and time.time() >= deadline:
            break
        p = pool.acquire(stop_event, deadline)
        if p is None:
            break
        attempts += 1
        t0 = time.time()
        res = call_provider(p, prompt_text, timeout=args.timeout)
        dt = time.time() - t0
        entry = {'provider': p.id, 'model': p.model, 'http': res['status'],
                 'latency_s': round(dt, 2), 'ok': False, 'error': None}
        if res['ok']:
            saw_http_200 = True
            code, pstatus, rung = extract_code(res['text'], name)
            if code:
                p.note_success()
                entry['ok'] = True
                entry['parse_status'] = pstatus
                entry['rung'] = rung
                attempt_log.append(entry)
                return {'ok': True, 'code': code, 'parse_status': pstatus,
                        'rung': rung, 'provider': p.id, 'model': p.model,
                        'attempts': attempts, 'attempt_log': attempt_log,
                        'error': None}
            else:
                p.note_parse_reject()
                saw_parse_reject = True
                entry['error'] = 'parse rejected (no fenced/bare function)'
                entry['parse_status'] = 'rejected'
                attempt_log.append(entry)
        else:
            is_rl = res['status'] in (402, 429) or bool(res.get('retry_after'))
            short_rl = is_rl and res.get('retry_after') and float(res['retry_after']) <= 180
            p.note_failure(res['error'] or ('HTTP %s' % res['status']),
                           retry_after=res.get('retry_after'), is_rate_limit=is_rl,
                           count_failure=not bool(short_rl))
            entry['error'] = (res['error'] or '')[:240]
            entry['retry_after'] = res.get('retry_after')
            attempt_log.append(entry)
        # tiny pause only when a non-rate-limit transport error happened
        if not res['ok'] and not res.get('retry_after'):
            time.sleep(0.2)
    return {'ok': False, 'code': None,
            'parse_status': 'rejected' if saw_parse_reject else None,
            'rung': 0, 'provider': attempt_log[-1]['provider'] if attempt_log else None,
            'model': attempt_log[-1]['model'] if attempt_log else None,
            'attempts': attempts, 'attempt_log': attempt_log,
            'error': attempt_log[-1]['error'] if attempt_log else 'no provider available',
            'saw_http_200': saw_http_200}


# ---------------------------------------------------------------------------
# quality measurement (deterministic)
# ---------------------------------------------------------------------------
def strip_comments_and_strings(code):
    code = re.sub(r'/\*.*?\*/', ' ', code, flags=re.S)
    code = re.sub(r'//[^\n]*', ' ', code)
    code = re.sub(r'"(?:\\.|[^"\\])*"', '""', code)
    code = re.sub(r"'(?:\\.|[^'\\])*'", "''", code)
    return code


def collect_draft_declarations(code, name):
    declared = set()
    # function signature parameters
    m = re.search(r'(?<![A-Za-z0-9_])' + re.escape(name) + r'\s*\(([^)]*)\)', code)
    if m:
        for tok in re.findall(r'[A-Za-z_][A-Za-z0-9_]*', m.group(1)):
            if tok not in C_KEYWORDS:
                declared.add(tok)
    # local declarations: type followed by declarators up to ;
    for dm in re.finditer(r'(?:\b(?:int|char|short|long|unsigned|signed|float|double|void|bool|BOOL|block|color|size_t|DWORD|WORD|BYTE|struct\s+\w+|[A-Za-z_]\w*)\b[ \t\*]+)([^;{}()\n]{1,300});', code):
        part = dm.group(1)
        for tok in re.findall(r'[A-Za-z_][A-Za-z0-9_]*', part):
            if tok not in C_KEYWORDS:
                declared.add(tok)
    return declared


def analyze_draft(code, name, src_vocab, known_names, global_names):
    stripped = strip_comments_and_strings(code)
    hexes = re.findall(r'\b0x[0-9a-fA-F]{4,}\b', stripped)
    raw_addrs = sorted(set(h for h in hexes if int(h, 16) >= 0x10000))
    # known-global raw addresses (addresses we actually mapped to a name)
    known_raw = sorted(h for h in raw_addrs
                       if (lambda v: (v in KNOWN_GLOBALS) or (PLAY_BASE <= v < PLAY_BASE + PLAY_SIZE))(int(h, 16)))
    var_xx = sorted(set(re.findall(r'\bvar_[0-9a-fA-F]+\b', stripped)))
    declared = collect_draft_declarations(stripped, name)
    allowed = set(C_KEYWORDS) | STDLIB_NAMES | src_vocab | known_names | global_names | declared
    allowed.add(name)
    idents = set(re.findall(r'\b[A-Za-z_][A-Za-z0-9_]*\b', stripped))
    unknown_idents = sorted(i for i in idents if i not in allowed)
    # calls to identifiers not present in source vocabulary / known names / stdlib
    calls = set()
    for cm in re.finditer(r'\b([A-Za-z_][A-Za-z0-9_]*)\s*\(', stripped):
        c = cm.group(1)
        if c in C_KEYWORDS:
            continue
        if c == name:
            continue
        calls.add(c)
    unknown_calls = sorted(c for c in calls if c not in allowed and c not in STDLIB_NAMES)
    return {
        'raw_data_addresses': raw_addrs,
        'has_raw_data_address': bool(raw_addrs),
        'raw_addresses_of_known_globals': known_raw,
        'has_raw_address_of_known_global': bool(known_raw),
        'var_xx_locals': var_xx,
        'has_var_xx': bool(var_xx),
        'invented_identifiers': unknown_idents,
        'has_invented_identifier': bool(unknown_idents),
        'invented_calls': unknown_calls,
        'has_invented_call': bool(unknown_calls),
    }


# ---------------------------------------------------------------------------
# main
# ---------------------------------------------------------------------------
def main(argv=None):
    ap = argparse.ArgumentParser(description='Bulk parasite drafter for AGS 2.06')
    ap.add_argument('--repo', default='/workspace/ags2_decomp',
                    help='path to the ags2_decomp checkout')
    ap.add_argument('--version', default='2.06')
    ap.add_argument('--coff', default=None)
    ap.add_argument('--symbols', default=None,
                    help='target list: manifest json or name;start;end txt')
    ap.add_argument('--ranges', default=None,
                    help='symbol range list (name;start;end) for call target lookup')
    ap.add_argument('--report', default=None, help='resolver report json')
    ap.add_argument('--out', default=None,
                    help='output dir (default /workspace/work/parasite/<version>)')
    ap.add_argument('--limit', type=int, default=0)
    ap.add_argument('--shard-index', type=int, default=0)
    ap.add_argument('--shards', type=int, default=1)
    ap.add_argument('--workers', type=int, default=4)
    ap.add_argument('--budget', type=float, default=0.0,
                    help='wall-clock budget in seconds (0 = no limit)')
    ap.add_argument('--max-attempts', type=int, default=4)
    ap.add_argument('--timeout', type=float, default=120.0)
    ap.add_argument('--providers', default='',
                    help='comma separated provider ids to use (default: all with keys/keyless)')
    ap.add_argument('--probe', action='store_true', default=True,
                    help='re-measure providers before relying on them (default on)')
    ap.add_argument('--no-probe', dest='probe', action='store_false')
    ap.add_argument('--show-prompt', default=None,
                    help='print the prompt for this symbol and exit (debug)')
    ap.add_argument('--analyze-only', action='store_true',
                    help='only analyze existing drafts in --out')
    args = ap.parse_args(argv)

    repo = args.repo
    coff = args.coff or os.path.join(repo, 'ags206/orig/ac.coff')
    symbols_path = args.symbols or os.path.join(repo, 'ags206/parasite_manifest.json')
    ranges_path = args.ranges or os.path.join(repo, 'ags206/orig/ac_symbols_resolved.txt')
    report_path = args.report or os.path.join(repo, 'ags206/orig/externals_report.json')
    outdir = args.out or os.path.join('/workspace/work/parasite', args.version)
    src_dirs = [('2.06', os.path.join(repo, 'ags206/src')),
                ('2.05', os.path.join(repo, 'ags205/src'))]

    os.makedirs(outdir, exist_ok=True)

    targets = load_targets(symbols_path)
    # range index from the resolved list plus manifest (for known function names)
    range_targets = load_targets(ranges_path) if os.path.exists(ranges_path) else []
    # also include manifest targets so names resolve even without the 614 file
    seen_rng = set((t['name'], t['start'], t['end']) for t in range_targets)
    for t in targets:
        key = (t['name'], t['start'], t['end'])
        if key not in seen_rng:
            range_targets.append(t)
    ranges = RangeIndex(range_targets)
    resolver = Resolver(report_path, ranges)
    src_index = SourceIndex(src_dirs)
    data, secs = load_image(coff)
    insns_all = disassemble_all(coff)

    if args.show_prompt:
        for t in targets:
            if t['name'] == args.show_prompt:
                prompt, meta = build_prompt(coff, insns_all, t, resolver,
                                             src_index, data, secs, None)
                print(prompt)
                if meta:
                    print('\n--- META ---\n' + json.dumps(meta, indent=1))
                return 0
        print('symbol not found: ' + args.show_prompt, file=sys.stderr)
        return 2

    # sharding: deterministic interleave so every shard gets a spread of sizes
    if args.shards > 1:
        targets = [t for i, t in enumerate(targets) if i % args.shards == args.shard_index]
    if args.limit:
        targets = targets[:args.limit]

    # build provider objects
    wanted = [x.strip() for x in args.providers.split(',') if x.strip()]
    providers = []
    for row in PROVIDER_ROWS:
        pid, kind, url, model, key_envs, rpm, burst, conc = row
        if wanted and pid not in wanted:
            continue
        p = Provider(pid, kind, url, model, key_envs, rpm, burst, conc)
        if not wanted and not p.key_present():
            # outside an explicit --providers list, a missing key means skip
            continue
        providers.append(p)

    started = now_iso()
    t_start = time.time()
    deadline = (t_start + args.budget) if args.budget and args.budget > 0 else None

    probe_results = []
    if args.probe and providers and not args.analyze_only:
        probe_results = probe_providers(providers, args)
        providers = [p for p in providers if p.disabled_reason is None or p.key_present()]

    # queue state
    used_names = {}
    records = []
    qlock = threading.Lock()
    queue_path = os.path.join(outdir, 'queue.json')

    def write_queue(final=False):
        with qlock:
            doc = {
                'version': args.version,
                'coff': coff,
                'symbols': symbols_path,
                'resolver_report': report_path,
                'ranges': ranges_path,
                'out_dir': outdir,
                'started': started,
                'updated': now_iso(),
                'finished': now_iso() if final else None,
                'elapsed_s': round(time.time() - t_start, 2),
                'providers': [
                    {'id': p.id, 'model': p.model, 'kind': p.kind,
                     'key_env': p.key_env, 'rpm': p.rpm, 'burst': p.burst,
                     'probe': p.probe, 'stats': dict(p.stats),
                     'disabled_reason': p.disabled_reason,
                     'last_error': p.last_error}
                    for p in providers
                ],
                'probe_results': probe_results,
                'total_targets': len(targets),
                'queue': records,
            }
            tmp = queue_path + '.tmp'
            with open(tmp, 'w') as fh:
                json.dump(doc, fh, indent=1)
            os.replace(tmp, queue_path)

    if args.analyze_only:
        # analyze existing queue/drafts
        pass
    else:
        # per-function prompt build + drafting, parallel workers
        state = {'i': 0, 'done': 0, 'failed': 0}
        stop_event = threading.Event()
        lock = threading.Lock()
        # precompute collision-safe output names
        out_names = {}
        for t in targets:
            nm = t['name']
            n = used_names.get(nm, 0)
            used_names[nm] = n + 1
            if n == 0:
                out_names[(nm, t['start'], t['end'])] = nm + '.c'
            else:
                out_names[(nm, t['start'], t['end'])] = '%s_%x.c' % (nm, t['start'])

        pool = ProviderPool(providers)

        def worker():
            while not stop_event.is_set():
                with lock:
                    if state['i'] >= len(targets):
                        return
                    t = targets[state['i']]
                    state['i'] += 1
                name = t['name']
                if deadline and time.time() >= deadline:
                    with lock:
                        records.append({
                            'symbol': name, 'start': '0x%x' % t['start'],
                            'end': '0x%x' % t['end'],
                            'out_file': out_names[(name, t['start'], t['end'])],
                            'provider': None, 'model': None, 'attempts': 0,
                            'parse_status': None, 'rung': None,
                            'prompt_hash': None, 'status': 'not_attempted',
                            'error': 'budget exhausted', 'attempt_log': []})
                    stop_event.set()
                    return
                prompt_text, meta = build_prompt(coff, insns_all, t, resolver,
                                                 src_index, data, secs, None)
                res = draft_one(t, prompt_text, pool, args, stop_event, deadline)
                out_file = out_names[(name, t['start'], t['end'])]
                rec = {
                    'symbol': name,
                    'start': '0x%x' % t['start'],
                    'end': '0x%x' % t['end'],
                    'out_file': out_file,
                    'provider': res['provider'],
                    'model': res['model'],
                    'attempts': res['attempts'],
                    'parse_status': res['parse_status'],
                    'rung': res['rung'],
                    'prompt_hash': meta['prompt_hash'],
                    'status': 'drafted' if res['ok'] else 'failed',
                    'error': res['error'],
                    'attempt_log': res['attempt_log'],
                    'prompt_bytes': meta['prompt_bytes'],
                    'call_targets': meta['call_targets'],
                    'data_addresses': meta['data_addresses'],
                    'unknown_globals': meta['unknown_globals'],
                    'source_found': meta['source_found'],
                    'source_version': meta['source_version'],
                }
                if res['ok']:
                    with open(os.path.join(outdir, out_file), 'w') as fh:
                        fh.write(res['code'].rstrip() + '\n')
                with lock:
                    records.append(rec)
                    if res['ok']:
                        state['done'] += 1
                    else:
                        state['failed'] += 1
                    el = time.time() - t_start
                    print('[%3d/%d] %-28s %-16s %s attempts=%d %.1fs'
                          % (state['i'], len(targets), name,
                             res['provider'] or '-',
                             res['parse_status'] if res['ok'] else 'FAIL',
                             res['attempts'], el), flush=True)
                    if state['i'] % 5 == 0 or state['i'] == len(targets):
                        write_queue(final=(state['i'] >= len(targets)))

        import concurrent.futures as cf
        with cf.ThreadPoolExecutor(max_workers=args.workers) as ex:
            futs = [ex.submit(worker) for _ in range(args.workers)]
            for f in futs:
                f.result()
        write_queue(final=True)

    # quality analysis over the drafted files
    quality = {'drafts_analyzed': 0, 'raw_data_address_drafts': 0,
               'raw_address_of_known_global_drafts': 0,
               'var_xx_drafts': 0, 'invented_identifier_drafts': 0,
               'invented_call_drafts': 0, 'details': []}
    # refresh records from disk if analyze-only
    if args.analyze_only and os.path.exists(queue_path):
        doc = json.load(open(queue_path))
        records = doc.get('queue', [])
    known_names = set()
    for t in range_targets:
        known_names.add(t['name'])
    known_names.update(resolver.resolved_names)
    global_names = set()
    for n, _t in KNOWN_GLOBALS.values():
        global_names.add(n.split('.')[0])
        global_names.add(n.split('.')[-1])
    global_names.update(['play', 'game', 'thisroom', 'gs_globals', 'mouse', 'system',
                         'interface', 'playerchar', 'character', 'player'])
    src_vocab = src_index.vocab
    for rec in records:
        if rec.get('status') != 'drafted':
            continue
        fp = os.path.join(outdir, rec.get('out_file', ''))
        if not os.path.exists(fp):
            continue
        code = open(fp).read()
        q = analyze_draft(code, rec['symbol'], src_vocab, known_names, global_names)
        quality['drafts_analyzed'] += 1
        quality['raw_data_address_drafts'] += int(q['has_raw_data_address'])
        quality['raw_address_of_known_global_drafts'] += int(q['has_raw_address_of_known_global'])
        quality['var_xx_drafts'] += int(q['has_var_xx'])
        quality['invented_identifier_drafts'] += int(q['has_invented_identifier'])
        quality['invented_call_drafts'] += int(q['has_invented_call'])
        quality['details'].append({
            'symbol': rec['symbol'],
            'raw_data_addresses': q['raw_data_addresses'],
            'raw_addresses_of_known_globals': q['raw_addresses_of_known_globals'],
            'var_xx_locals': q['var_xx_locals'],
            'invented_identifiers': q['invented_identifiers'][:12],
            'invented_calls': q['invented_calls'],
        })

    # attach quality + summary to queue.json
    if os.path.exists(queue_path):
        doc = json.load(open(queue_path))
    else:
        doc = {'queue': records}
    doc['quality'] = quality
    doc['finished'] = now_iso()
    doc['elapsed_s'] = round(time.time() - t_start, 2)
    by_status = {}
    parsed_fenced = parsed_bare = 0
    attempted = 0
    for rec in records:
        by_status[rec.get('status')] = by_status.get(rec.get('status'), 0) + 1
        if rec.get('attempts', 0) > 0:
            attempted += 1
        if rec.get('parse_status') == 'fenced':
            parsed_fenced += 1
        elif rec.get('parse_status') == 'bare':
            parsed_bare += 1
    doc['summary'] = {
        'targets': len(targets),
        'attempted': attempted,
        'drafted': by_status.get('drafted', 0),
        'failed': by_status.get('failed', 0),
        'not_attempted': by_status.get('not_attempted', 0),
        'parsed_fenced': parsed_fenced,
        'parsed_bare': parsed_bare,
        'parse_rejected': sum(1 for r in records
                              if r.get('parse_status') == 'rejected'),
        'providers': [{'id': p.id, 'model': p.model, 'stats': p.stats,
                       'disabled_reason': p.disabled_reason,
                       'probe': p.probe} for p in providers],
    }
    tmp = queue_path + '.tmp'
    with open(tmp, 'w') as fh:
        json.dump(doc, fh, indent=1)
    os.replace(tmp, queue_path)
    print('SUMMARY ' + json.dumps(doc['summary'], indent=1))
    print('QUALITY ' + json.dumps({k: v for k, v in quality.items() if k != 'details'}, indent=1))
    return 0


if __name__ == '__main__':
    sys.exit(main())
