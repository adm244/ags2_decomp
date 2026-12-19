#!/usr/bin/env python3
"""parasite_throughput.py - MEASURE the free tier against the REAL binary.

This is the measurement harness of the parasite: it takes the functions of a
stripped DJGPP COFF engine image (ags205/orig/ac.coff + ac_symbols.txt), hands
the disassembly of each one to a free LLM and reports WHAT THE FREE TIER IS
WORTH: the HTTP status, the latency, the parse rate, the prompt tokens and the
bodies/min serial. The answer of the peer session ("the LLM is a drafter, the
compiler is the judge") is only worth believing with these numbers on the table.

It does NOT decide anything: it does not compare the transcription with the
original instructions (that is tools/parasite.py + the compile+diff oracle of
the other session).

  python3 tools/parasite_throughput.py
  python3 tools/parasite_throughput.py --model gemini-3.5-flash-lite \
      --functions getshort,wgetmode --json /tmp/throughput.json

The key is read from the environment (GEMINI_API_KEY or the id of a provider).
It is NEVER printed and never written to a file.
"""
import argparse
import json
import os
import re
import subprocess
import sys
import time
import urllib.error
import urllib.request

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_IMAGE = os.path.join(REPO, 'ags205', 'orig', 'ac.coff')
DEFAULT_SYMBOLS = os.path.join(REPO, 'ags205', 'orig', 'ac_symbols.txt')

RULES = (
    "You are a decompiler for AGS 2.x (DJGPP DOS, GCC 2.8.1, Allegro 3.1).\n"
    "Given the Intel-syntax disassembly of ONE function, reconstruct its C source.\n"
    "The ';; ->' comments name the called function; an 'ext@' comment is a libc/Allegro call.\n"
    "Hard rules:\n"
    "1. Reply with EXACTLY one fenced code block tagged c containing the whole function.\n"
    "2. No prose before or after the block.\n"
    "3. Target C++98 as accepted by GCC 2.8.1: no nullptr, no auto, no range-for, "
    "no std::string, no long long, no >> in template args. Use int/char/unsigned short.\n"
    "4. Keep the symbol name; do not invent names for locals (use a, b, tmp, res).\n"
    "5. Reproduce every literal byte for byte.\n"
    "6. No comments."
)

PROVIDERS = {
    'gemini': ('https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent',
               {'x-goog-api-key': '{key}'}),
    'openrouter': ('https://openrouter.ai/api/v1/chat/completions',
                   {'Authorization': 'Bearer {key}',
                    'HTTP-Referer': 'https://github.com/boolforge/ags2_decomp'}),
}


def load_symbols(path):
    syms = {}
    with open(path) as fh:
        for line in fh:
            parts = line.strip().split(';')
            if len(parts) == 3:
                try:
                    syms[parts[0]] = (int(parts[1]), int(parts[2]))
                except ValueError:
                    pass
    return syms


def owner_of(ranges, addr):
    for start, end, name in ranges:
        if start <= addr <= end:
            return name
    return None


def disassemble(image, syms, ranges, name):
    start, end = syms[name]
    out = subprocess.run(
        ['objdump', '--show-raw-insn', '--disassembler-options=intel',
         '--section=.text', '--start-address=%d' % start,
         '--stop-address=%d' % (end + 1), '-d', image],
        capture_output=True, text=True).stdout
    rows = []
    for line in out.splitlines():
        m = re.match(r'^\s*([0-9a-f]+):\s*([0-9a-f ]+)\s+(\S+)\s*(.*)$', line)
        if not m:
            continue
        addr = int(m.group(1), 16)
        raw = bytes.fromhex(m.group(2).replace(' ', ''))
        mnem = m.group(3)
        ops = m.group(4).strip()
        note = ''
        if mnem.startswith('call') and len(raw) >= 5:
            rel = int.from_bytes(raw[-4:], 'little', signed=True)
            target = addr + len(raw) + rel
            note = '  ;; -> ' + (owner_of(ranges, target) or ('ext@%x' % target))
        rows.append('%-24s %-7s %-32s%s' % (m.group(2).strip(), mnem, ops, note))
    return start, end, '\n'.join(rows)


def post(url, payload, headers, timeout):
    data = json.dumps(payload).encode()
    req = urllib.request.Request(url, data=data, headers=headers)
    started = time.time()
    try:
        with urllib.request.urlopen(req, timeout=timeout) as resp:
            return resp.read().decode('utf-8', 'replace'), time.time() - started, resp.status
    except urllib.error.HTTPError as exc:
        return exc.read().decode('utf-8', 'replace'), time.time() - started, exc.code
    except Exception as exc:
        return 'ERR ' + repr(exc), time.time() - started, 0


def ask(provider, model, prompt, key, timeout):
    template, header_tpl = PROVIDERS[provider]
    url = template.format(model=model)
    headers = {'Content-Type': 'application/json'}
    for k, v in header_tpl.items():
        headers[k] = v.format(key=key)
    if provider == 'gemini':
        payload = {'contents': [{'parts': [{'text': prompt}]}],
                   'generationConfig': {'temperature': 0.2, 'maxOutputTokens': 1200}}
    else:
        payload = {'model': model,
                   'messages': [{'role': 'user', 'content': prompt}],
                   'max_tokens': 1200}
    body, dt, code = post(url, payload, headers, timeout)
    text, usage = '', {}
    try:
        data = json.loads(body)
        if provider == 'gemini':
            text = data['candidates'][0]['content']['parts'][0]['text']
            usage = data.get('usageMetadata', {})
        else:
            text = data['choices'][0]['message']['content']
            usage = data.get('usage', {})
    except Exception:
        text = body[:200]
    return text, dt, code, usage


def fenced(text):
    m = re.search(r'```(?:c|cpp)?\n(.*?)```', text, re.S)
    return (m.group(1).strip(), 'fence') if m else ('', 'nofence')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--image', default=DEFAULT_IMAGE)
    ap.add_argument('--symbols', default=DEFAULT_SYMBOLS)
    ap.add_argument('--provider', default='gemini', choices=sorted(PROVIDERS))
    ap.add_argument('--model', default='gemini-3.5-flash-lite')
    ap.add_argument('--key-env', default='GEMINI_API_KEY')
    ap.add_argument('--functions', default='getshort,wgetmode,wtextcolor,wsetscreen,wsetrgb,checkpassword')
    ap.add_argument('--timeout', type=int, default=60)
    ap.add_argument('--json', default='')
    a = ap.parse_args()

    key = os.environ.get(a.key_env, '')
    if not key:
        print('NO KEY in %s: nothing is measured (the value is never printed)'
              % a.key_env)
        return 2
    syms = load_symbols(a.symbols)
    ranges = sorted((s, e, n) for n, (s, e) in syms.items())
    wanted = [f for f in a.functions.split(',') if f in syms]
    missing = [f for f in a.functions.split(',') if f and f not in syms]
    if missing:
        print('not in the symbol map: ' + ', '.join(missing))
    if not wanted:
        print('no function to measure')
        return 2

    results = []
    latencies = []
    for name in wanted:
        start, end, dis = disassemble(a.image, syms, ranges, name)
        prompt = RULES + '\n\nSYMBOL: ' + name + '\nRANGE: ' + str(start) + '-' + str(end) + \
                 '\nDISASSEMBLY:\n' + dis
        text, dt, code, usage = ask(a.provider, a.model, prompt, key, a.timeout)
        body, how = fenced(text)
        latencies.append(dt)
        row = {'function': name, 'http': code, 'seconds': round(dt, 3),
               'parse': how, 'dis_bytes': len(dis),
               'prompt_tokens': usage.get('promptTokenCount') or usage.get('prompt_tokens'),
               'completion_tokens': usage.get('candidatesTokenCount') or usage.get('completion_tokens')}
        results.append(row)
        print('%-16s http=%-4s t=%6.2fs parse=%-7s ptok=%-5s ctok=%-5s dis=%dB'
              % (name, code, dt, how, row['prompt_tokens'], row['completion_tokens'], len(dis)))
        if body:
            print(body[:400])
        sys.stdout.flush()

    avg = sum(latencies) / len(latencies)
    parsed = sum(1 for r in results if r['parse'] == 'fence')
    summary = {'provider': a.provider, 'model': a.model, 'calls': len(results),
               'parsed': parsed, 'parse_rate': round(parsed / float(len(results)), 3),
               'avg_s': round(avg, 3), 'min_s': round(min(latencies), 3),
               'max_s': round(max(latencies), 3),
               'bodies_per_min_serial': round(60.0 / avg, 1),
               'results': results}
    print('\nSUMMARY %s/%s calls=%d parsed=%d avg=%.2fs min=%.2fs max=%.2fs -> %.1f bodies/min serial'
          % (a.provider, a.model, len(results), parsed, avg, min(latencies), max(latencies),
             60.0 / avg))
    if a.json:
        with open(a.json, 'w') as fh:
            json.dump(summary, fh, indent=2)
        print('written: ' + a.json)
    return 0


if __name__ == '__main__':
    sys.exit(main())
