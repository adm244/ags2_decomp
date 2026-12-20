#!/usr/bin/env python3
"""Probe the KEYLESS provider rows with the CORRECTED catalog ids.

The other session found my earlier OVH probe used a model id that is not theirs
(gpt-4o-mini -> 404) and that Pollinations' working alias is openai-fast, not
openai. This re-measures with the catalog ids.

No key is used or printed: these rows are 'none' / 'keyless' auth.
"""
import json
import time
import urllib.request

CASES = [
    ('ovhcloud-free', 'https://oai.endpoints.kepler.ai.cloud.ovh.net/v1/chat/completions',
     'qwen3.6-35b-a3b'),
    ('ovhcloud-gpt-oss-120b', 'https://oai.endpoints.kepler.ai.cloud.ovh.net/v1/chat/completions',
     'gpt-oss-120b'),
    ('pollinations-free', 'https://text.pollinations.ai/openai', 'openai'),  # TRAPS 57
    ('pollinations-gen', 'https://gen.pollinations.ai/v1/chat/completions',
     'community/scriptsnsenses-sys/gpt-6-luna:free'),
]

PROMPT = 'Reply with exactly: OK'


def call(url, model):
    payload = {'model': model,
               'messages': [{'role': 'user', 'content': PROMPT}],
               'max_tokens': 8}
    req = urllib.request.Request(
        url, data=json.dumps(payload).encode(),
        headers={'Content-Type': 'application/json'})
    t0 = time.time()
    try:
        with urllib.request.urlopen(req, timeout=60) as r:
            body = r.read().decode('utf-8', 'replace')
        return r.status, body, time.time() - t0
    except Exception as e:
        detail = ''
        if hasattr(e, 'read'):
            try:
                detail = e.read().decode('utf-8', 'replace')
            except Exception:
                pass
        return getattr(e, 'code', -1), detail or str(e), time.time() - t0


for name, url, model in CASES:
    code, body, dt = call(url, model)
    head = body[:180].replace('\n', ' ')
    print('%-24s http=%-4s t=%.2fs  %s' % (name, code, dt, head))
    time.sleep(1)
