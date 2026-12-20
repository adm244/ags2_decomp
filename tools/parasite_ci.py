#!/usr/bin/env python3
"""Multi-provider parasite: draft C bodies for AGS functions using every free
LLM tier whose key is present in the environment.

The LLM is a DRAFTER. Nothing produced here is trusted: each draft must still
survive a DJGPP GCC 2.8.1 build and a normalized-instruction diff against the
original image. This tool only produces candidates.

Usage:
  parasite_ci.py --coff <image> --manifest <json> --out <dir> [--budget 1500]
                 [--workers 4] [--limit N]

Manifest format: [[name, start_hex, end_hex], ...]
"""
import argparse
import json
import os
import re
import subprocess
import sys
import threading
import time
import urllib.request

# ---------------------------------------------------------------- providers
# (id, kind, base_url, model, key_env, extra)
PROVIDERS = [
    ('gemini', 'gemini',
     'https://generativelanguage.googleapis.com/v1beta/models',
     'gemini-3.5-flash-lite', 'MEGADAEMON_LLM_GEMINI', None),
    ('pollinations-fast', 'openai', 'https://text.pollinations.ai/openai',
     'openai', None, None),  # TRAPS 57: openai-fast returns HTTP 400
    ('pollinations-gen', 'openai', 'https://gen.pollinations.ai/v1',
     'community/scriptsnsenses-sys/gpt-6-luna:free', None, None),
    ('openrouter', 'openai', 'https://openrouter.ai/api/v1',
     'z-ai/glm-5.3:free', 'OPENROUTER_API_KEY', None),
    ('groq', 'openai', 'https://api.groq.com/openai/v1',
     'openai/gpt-oss-120b', 'MEGADAEMON_LLM_GROQ', None),
    ('sambanova', 'openai', 'https://api.sambanova.ai/v1',
     'gpt-oss-120b', 'MEGADAEMON_LLM_SAMBANOVA', None),
    ('nvidia', 'openai', 'https://integrate.api.nvidia.com/v1',
     'nvidia/nemotron-3.5-lightning-30b-a3b', 'MEGADAEMON_LLM_NVIDIA', None),
    ('mistral', 'openai', 'https://api.mistral.ai/v1',
     'mistral-small-latest', 'MEGADAEMON_LLM_MISTRAL', None),
    ('zai', 'openai', 'https://api.z.ai/api/paas/v4',
     'glm-4.7-flash', 'MEGADAEMON_LLM_ZAI', None),
    ('chutes', 'openai', 'https://llm.chutes.ai/v1',
     'Qwen/Qwen3.8-27B-TEE', 'MEGADAEMON_LLM_CHUTES', None),
    ('deepinfra', 'openai', 'https://api.deepinfra.com/v1/openai',
     'deepseek-ai/DeepSeek-V4.1-Flash-1214', 'MEGADAEMON_LLM_DEEPINFRA', None),
    ('novita', 'openai', 'https://api.novita.ai/v3/openai',
     'zai-org/glm-5.3-flash', 'MEGADAEMON_LLM_NOVITA', None),
    ('modelscope', 'openai', 'https://api-inference.modelscope.cn/v1',
     'deepseek-ai/DeepSeek-V4.1-Flash-1214', 'MEGADAEMON_LLM_MODELSCOPE', None),
    ('huggingface', 'openai', 'https://router.huggingface.co/v1',
     'Qwen/Qwen3.8-27B', 'MEGADAEMON_LLM_HUGGINGFACE', None),
    ('siliconflow', 'openai', 'https://api.siliconflow.cn/v1',
     'Qwen/Qwen2.5-Coder-32B-Instruct', 'MEGADAEMON_LLM_SILICONFLOW', None),
    ('hyperbolic', 'openai', 'https://api.hyperbolic.xyz/v1',
     'meta-llama/Llama-3.3-70B-Instruct', 'MEGADAEMON_LLM_HYPERBOLIC', None),
    ('qwencloud', 'openai',
     'https://dashscope.aliyuncs.com/compatible-mode/v1',
     'qwen3-coder-plus', 'MEGADAEMON_LLM_QWENCLOUD', None),
    ('stepfun', 'openai', 'https://api.stepfun.com/v1',
     'step-3.5-flash', 'MEGADAEMON_LLM_STEPFUN', None),
    ('perplexity', 'openai', 'https://api.perplexity.ai',
     'sonar', 'MEGADAEMON_LLM_PERPLEXITY', None),
    ('cerebras', 'openai', 'https://api.cerebras.ai/v1',
     'llama-3.3-70b', 'MEGADAEMON_LLM_CEREBRAS', None),
    ('minimax', 'openai', 'https://api.minimax.io/v1',
     'MiniMax-M3.1-Flash', 'MEGADAEMON_LLM_MINIMAX', None),
]

CONTEXT = """\
Target: AGS (Adventure Game Studio) 2.06 DOS engine, compiled with DJGPP GCC 2.8.1
(-O2, cdecl, 32-bit). This is a MATCHING decompilation: the C you write must
compile to the SAME instructions as the disassembly below.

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

CRITICAL AGS IDIOMS - these change the generated instructions:
1. Combined conditions use BITWISE OR, not logical OR:
     if ((index < 0) | (index >= MAXGSVALUES)) quit("...");
   The original source writes |, and GCC 2.8.1 turns that into
   setcc/setcc/or, which a || would NOT reproduce.
2. cdecl: arguments are pushed right to left.
3. "push <imm>; call 0xd4ac" is quit("<the string at that address>"). The
   strings are given below - use them VERBATIM, character for character.
4. Write plain signed division; let the compiler emit the sign fixup.

Rules:
- Output ONLY the C function, inside a single fenced block tagged c.
- 2.05/AGS naming style: snake_case, terse, 2-space indent.
- C++98 as GCC 2.8.1 accepts it: no nullptr, no auto, no long long.
- Reproduce the exact control flow and comparison operators the assembly
  implies. Do not simplify or improve the logic.
- Do not invent helpers the assembly does not call.
- No comments, no prose outside the block.
"""


# ---------------------------------------------------------------- helpers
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
    for _n, (size, svma, off) in secs.items():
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
    return '\n'.join(l for l in out.splitlines()
                      if re.match(r'^\s*[0-9a-f]+:', l))


def build_prompt(coff, name, start, end, data, secs):
    asm = disasm(coff, start, end)
    strs = {}
    for m in re.finditer(r'push\s+0x([0-9a-f]+)', asm):
        vma = int(m.group(1), 16)
        s = cstr_at(data, secs, vma)
        if s:
            strs[vma] = s
    block = ''
    if strs:
        block = '\nString literals referenced (use VERBATIM):\n'
        for vma in sorted(strs):
            block += '  0x%x -> %r\n' % (vma, strs[vma])
    return CONTEXT + '\nFunction name: ' + name + block + \
        '\nDisassembly (intel syntax):\n' + asm + '\n'


def extract_code(text):
    m = re.search(r'```(?:c|cpp)?\n(.*?)```', text, re.S)
    if m:
        return m.group(1).strip()
    return None


# ---------------------------------------------------------------- calling
def call_openai(base, model, key, prompt):
    base_clean = base.rstrip('/')
    # text.pollinations.ai/openai accepts chat completions directly without /chat/completions.
    if 'text.pollinations.ai/openai' in base_clean:
        url = base_clean
    else:
        url = base_clean + '/chat/completions'
    payload = {'model': model,
               'messages': [{'role': 'user', 'content': prompt}],
               'temperature': 0.1, 'max_tokens': 2048}
    # TRAPS 57: cerebras/nvidia burn the whole budget on reasoning unless disabled.
    if 'cerebras.ai' in base_clean or 'integrate.api.nvidia.com' in base_clean:
        payload['reasoning_effort'] = 'none'
    headers = {
        'Content-Type': 'application/json',
        # STRATEGY.md sec 6: groq rejects urllib's default UA (Cloudflare 403 / 1010).
        'User-Agent': 'Mozilla/5.0 (compatible; ags2-decomp/1.0)',
    }
    if key:
        headers['Authorization'] = 'Bearer ' + key
    req = urllib.request.Request(url, data=json.dumps(payload).encode(),
                                 headers=headers)
    with urllib.request.urlopen(req, timeout=120) as r:
        body = json.loads(r.read().decode('utf-8', 'replace'))
    choices = body.get('choices') or []
    if not choices:
        raise RuntimeError('no choices in response')
    msg = choices[0].get('message') or {}
    content = msg.get('content')
    if not content:
        raise RuntimeError('empty content in response (reasoning budget exhausted?)')
    return content


def call_gemini(base, model, key, prompt):
    url = '%s/%s:generateContent' % (base.rstrip('/'), model)
    payload = {'contents': [{'parts': [{'text': prompt}]}],
               'generationConfig': {'temperature': 0.1,
                                    'maxOutputTokens': 2048}}
    req = urllib.request.Request(
        url + '?key=' + key, data=json.dumps(payload).encode(),
        headers={'Content-Type': 'application/json'})
    with urllib.request.urlopen(req, timeout=120) as r:
        body = json.loads(r.read().decode('utf-8', 'replace'))
    parts = body['candidates'][0]['content']['parts']
    return ''.join(p.get('text', '') for p in parts)


class Breaker:
    """Skip a provider after 2 consecutive failures."""

    def __init__(self):
        self.fail = {}
        self.lock = threading.Lock()

    def ok(self, pid):
        with self.lock:
            return self.fail.get(pid, 0) < 2

    def note(self, pid, success):
        with self.lock:
            if success:
                self.fail[pid] = 0
            else:
                self.fail[pid] = self.fail.get(pid, 0) + 1


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--coff', required=True)
    ap.add_argument('--manifest', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--budget', type=float, default=1500)
    ap.add_argument('--workers', type=int, default=4)
    ap.add_argument('--limit', type=int, default=0)
    a = ap.parse_args()

    os.makedirs(a.out, exist_ok=True)
    data = open(a.coff, 'rb').read()
    secs = sections(a.coff)
    jobs = json.load(open(a.manifest))
    if a.limit:
        jobs = jobs[:a.limit]

    live = []
    for pid, kind, base, model, keyenv, _x in PROVIDERS:
        key = os.environ.get(keyenv, '') if keyenv else ''
        if keyenv and not key:
            continue
        live.append((pid, kind, base, model, key))
    print('providers with a key: %s' % ', '.join(p[0] for p in live))
    if not live:
        raise SystemExit('no provider key present - nothing to do')

    breaker = Breaker()
    state = {'i': 0, 'done': 0, 'fail': 0}
    lock = threading.Lock()
    t0 = time.time()
    report = []

    def worker():
        while time.time() - t0 < a.budget:
            with lock:
                if state['i'] >= len(jobs):
                    return
                name, s, e = jobs[state['i']]
                state['i'] += 1
            s, e = int(s, 16), int(e, 16)
            prompt = build_prompt(a.coff, name, s, e, data, secs)
            got = None
            used = None
            for pid, kind, base, model, key in live:
                if not breaker.ok(pid):
                    continue
                try:
                    txt = (call_gemini(base, model, key, prompt)
                           if kind == 'gemini'
                           else call_openai(base, model, key, prompt))
                    code = extract_code(txt)
                    if code:
                        got, used = code, pid
                        breaker.note(pid, True)
                        break
                    breaker.note(pid, False)
                except Exception as exc:
                    breaker.note(pid, False)
                    with lock:
                        print('  %-14s failed on %s: %s'
                              % (pid, name, str(exc)[:90]))
                    time.sleep(1.5)
            with lock:
                if got:
                    state['done'] += 1
                    open(os.path.join(a.out, name + '.c'), 'w').write(got + '\n')
                    report.append({'name': name, 'provider': used,
                                   'start': hex(s), 'end': hex(e)})
                else:
                    state['fail'] += 1
                    report.append({'name': name, 'provider': None,
                                   'start': hex(s), 'end': hex(e)})
                el = time.time() - t0
                print('[%4d/%d] %-28s %-14s elapsed=%.0fs'
                      % (state['i'], len(jobs), name, used or 'FAILED', el))

    import concurrent.futures as cf
    with cf.ThreadPoolExecutor(max_workers=a.workers) as ex:
        list(ex.map(lambda _: worker(), range(a.workers)))

    el = time.time() - t0
    json.dump({'drafted': state['done'], 'failed': state['fail'],
               'elapsed': el, 'providers': [p[0] for p in live],
               'items': report},
              open(os.path.join(a.out, 'report.json'), 'w'), indent=1)
    print('DONE drafted=%d failed=%d elapsed=%.0fs rate=%.1f/min'
          % (state['done'], state['fail'], el,
             state['done'] * 60.0 / max(el, 0.001)))


if __name__ == '__main__':
    main()
